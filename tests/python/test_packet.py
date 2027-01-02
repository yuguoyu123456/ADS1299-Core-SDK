"""Golden-vector, protocol version, status-word, stream resynchronizer,
packet_replay EDF/BIDS, and synthetic dataset generator tests.
"""

from __future__ import annotations

import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "pc_tools" / "python"))

from packet import (  # noqa: E402
    Frame,
    PacketStreamDecoder,
    codes_to_uv,
    crc16_ccitt,
    decode_packet,
    decode_status_word,
    encode_packet,
    make_packet_flags,
    parse_packet_flags,
)

GOLDEN_PACKET = bytes.fromhex(
    "a55a000340e2010006120f00c000000000000001000000ffffffffffff7f"
    "00000080ff7b00000038feffff2a0000007790"
)

f = Frame(
    version=0,
    flags=3,
    sequence=123456,
    timestamp_us=987654,
    status=b"\xC0\x00\x00",
    channels=(0, 1, -1, 8388607, -8388608, 123, -456, 42),
)

# 1. CRC-16/IBM-3740 (CRC-16/CCITT-FALSE) canonical check value.
assert crc16_ccitt(b"123456789") == 0x29B1

# 2. Byte-exact match with C test golden vector.
p = encode_packet(f)
assert p == GOLDEN_PACKET
assert len(p) == 49
assert decode_packet(GOLDEN_PACKET) == f
assert decode_packet(p) == f

# 3. Sync, version, CRC, and length rejection.
bad_sync = bytearray(GOLDEN_PACKET)
bad_sync[0] ^= 0x01
try:
    decode_packet(bytes(bad_sync))
except ValueError as exc:
    assert "sync" in str(exc).lower()
else:
    raise AssertionError("bad sync was accepted")

bad_ver_frame = Frame(
    version=1,
    flags=f.flags,
    sequence=f.sequence,
    timestamp_us=f.timestamp_us,
    status=f.status,
    channels=f.channels,
)
bad_ver_pkt = encode_packet(bad_ver_frame)
try:
    decode_packet(bad_ver_pkt)
except ValueError as exc:
    assert "version" in str(exc).lower()
else:
    raise AssertionError("unsupported version was accepted")

bad_crc = bytearray(GOLDEN_PACKET)
bad_crc[20] ^= 0x01
try:
    decode_packet(bytes(bad_crc))
except ValueError as exc:
    assert "crc" in str(exc).lower()
else:
    raise AssertionError("bad CRC was accepted")

for malformed in (GOLDEN_PACKET[:-1], GOLDEN_PACKET + b"\x00"):
    try:
        decode_packet(malformed)
    except ValueError as exc:
        assert "49" in str(exc)
    else:
        raise AssertionError("bad packet length was accepted")

# 4. Status word bitfield decoding (1100 + LOFF_STATP[7:0] + LOFF_STATN[7:0] + GPIO[4:1]).
# Let LOFF_STATP = 0xA5, LOFF_STATN = 0x3C, GPIO = 0x09 -> 0xCA 0x53 0xC9
st = decode_status_word(bytes([0xCA, 0x53, 0xC9]))
assert st.header_valid and st.header_nibble == 0x0C
assert st.loff_statp == 0xA5
assert st.loff_statn == 0x3C
assert st.gpio == 0x09

# 5. Multi-device flags encoding/decoding + microvolt scaling.
fl = make_packet_flags(device_index=2, device_count=4, overflow=True, alert=False)
parsed = parse_packet_flags(fl)
assert parsed == {"device_index": 2, "device_count": 4, "overflow": True, "alert": False}
uvs = codes_to_uv((0, 1 << 23), vref_volts=4.5, gain=24.0)
assert abs(uvs[0]) < 1e-12 and abs(uvs[1] - 187500.0) < 1e-6

# 6. Stateful PacketStreamDecoder chunked resynchronization.
f2 = Frame(
    version=0,
    flags=0,
    sequence=123457,
    timestamp_us=991654,
    status=b"\xC0\x00\x00",
    channels=(10, 20, 30, 40, -10, -20, -30, -40),
)
p2 = encode_packet(f2)
corrupted = bytearray(p)
corrupted[10] ^= 0x55
stream = b"\x11\x22\xA5" + p + bytes(corrupted) + p2
decoder = PacketStreamDecoder()
out_frames = []
for i in range(0, len(stream), 7):
    out_frames.extend(decoder.feed(stream[i : i + 7]))
assert out_frames == [f, f2], out_frames
assert decoder.valid_packets == 2
assert decoder.crc_errors == 1
assert decoder.resync_bytes > 0

# 7. CLI integration: synthetic dataset (--bids + artifacts) & packet_replay (--edf + --bids-prefix + corruption exit code).
with tempfile.TemporaryDirectory() as tmp:
    tmp_dir = Path(tmp)
    prefix = tmp_dir / "test_sig"
    subprocess.run(
        [
            sys.executable,
            str(ROOT / "datasets" / "eeg" / "generate_synthetic_ads1299_dataset.py"),
            "--paradigm",
            "test_signal",
            "--seconds",
            "2.0",
            "--artifacts",
            "blink,emg,leadoff",
            "--bids",
            "--out-prefix",
            str(prefix),
        ],
        check=True,
        capture_output=True,
        text=True,
    )
    bin_file = prefix.with_suffix(".bin")
    assert bin_file.exists() and bin_file.stat().st_size == 500 * 49
    assert (tmp_dir / "test_sig_eeg.json").exists()
    assert (tmp_dir / "test_sig_channels.tsv").exists()

    edf_file = tmp_dir / "export.edf"
    bids_out = tmp_dir / "replayed"
    res_ok = subprocess.run(
        [
            sys.executable,
            str(ROOT / "pc_tools" / "python" / "packet_replay.py"),
            str(bin_file),
            "--edf",
            str(edf_file),
            "--bids-prefix",
            str(bids_out),
            "--summary",
        ],
        capture_output=True,
        text=True,
    )
    assert res_ok.returncode == 0, res_ok.stdout + res_ok.stderr
    edf_bytes = edf_file.read_bytes()
    # EDF header: 256 * (1 + 8) = 2304 bytes + 2 records * 8 ch * 250 samples * 2 bytes = 8000 bytes
    assert len(edf_bytes) == 2304 + 8000, len(edf_bytes)
    assert edf_bytes[:8] == b"0       "
    replayed_meta = json.loads((tmp_dir / "replayed_eeg.json").read_text(encoding="utf-8"))
    assert replayed_meta["EEGChannelCount"] == 8

    # Corrupted stream must return non-zero from packet_replay.py
    dirty_bin = tmp_dir / "dirty.bin"
    dirty_bin.write_bytes(b"\x99\x88" + bin_file.read_bytes())
    res_dirty = subprocess.run(
        [sys.executable, str(ROOT / "pc_tools" / "python" / "packet_replay.py"), str(dirty_bin)],
        capture_output=True,
        text=True,
    )
    assert res_dirty.returncode != 0

print("PC packet golden-vector, resynchronizer, EDF/BIDS, and dataset tests passed")
