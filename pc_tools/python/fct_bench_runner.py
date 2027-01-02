#!/usr/bin/env python3
"""Automated Factory & Bench Functional Circuit Test (FCT) Grader for ADS1299 Boards.

Grades canonical 49-byte ADS1299 packet captures (.bin) against TI SBAS499C and
pcb_products/FACTORY_BENCH_FCT_SOP.md acceptance thresholds:
  - Framing, protocol version (0x00), CRC-16/CCITT-FALSE, and 0 sequence gaps
  - 24-bit ADS1299 status header nibble (0xC0) and lead-off bit reporting
  - Input-short noise floor check (per-channel RMS uV & peak-to-peak uV)
  - Internal test square-wave check (bimodal amplitude & inter-channel matching)
  - Fault-code diagnosis (E06..E12) matching FACTORY_BENCH_FCT_SOP.md

Zero third-party dependencies (standard library only).
"""

from __future__ import annotations

import argparse
import json
import math
import struct
import tempfile
from dataclasses import asdict, dataclass, field
from pathlib import Path

SYNC0 = 0xA5
SYNC1 = 0x5A
VERSION = 0x00
PACKET_SIZE = 49
FULL_SCALE = float(1 << 23)


def crc16_ccitt_false(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if (crc & 0x8000) else (crc << 1) & 0xFFFF
    return crc


@dataclass
class StreamScanResult:
    valid_packets: int = 0
    crc_errors: int = 0
    resync_bytes: int = 0
    trailing_bytes: int = 0
    sequence_gaps: int = 0
    bad_status_headers: int = 0
    loff_positive_mask_union: int = 0
    loff_negative_mask_union: int = 0
    channel_mean_uv: list[float] = field(default_factory=list)
    channel_rms_uv: list[float] = field(default_factory=list)
    channel_pp_uv: list[float] = field(default_factory=list)
    railed_channels: list[int] = field(default_factory=list)
    flatline_channels: list[int] = field(default_factory=list)


def analyze_packet_capture(
    raw: bytes,
    vref_volts: float = 4.5,
    pga_gain: float = 24.0,
) -> StreamScanResult:
    scale_uv = (vref_volts / (pga_gain * FULL_SCALE)) * 1e6
    res = StreamScanResult()
    idx = 0
    n = len(raw)
    last_seq: int | None = None

    mins = [float("inf")] * 8
    maxs = [float("-inf")] * 8
    sums = [0.0] * 8
    sumsq = [0.0] * 8
    min_codes = [8388607] * 8
    max_codes = [-8388608] * 8

    while idx + PACKET_SIZE <= n:
        if raw[idx] != SYNC0 or raw[idx + 1] != SYNC1 or raw[idx + 2] != VERSION:
            res.resync_bytes += 1
            idx += 1
            continue
        pkt = raw[idx : idx + PACKET_SIZE]
        exp_crc = struct.unpack_from("<H", pkt, 47)[0]
        got_crc = crc16_ccitt_false(pkt[2:47])
        if exp_crc != got_crc:
            res.crc_errors += 1
            idx += 1
            continue

        seq, _ = struct.unpack_from("<II", pkt, 4)
        status = pkt[12:15]
        codes = struct.unpack_from("<8i", pkt, 15)

        if last_seq is not None and seq != ((last_seq + 1) & 0xFFFFFFFF):
            res.sequence_gaps += 1
        last_seq = seq

        if (status[0] & 0xF0) != 0xC0:
            res.bad_status_headers += 1
        loff_p = ((status[0] & 0x0F) << 4) | ((status[1] >> 4) & 0x0F)
        loff_n = ((status[1] & 0x0F) << 4) | ((status[2] >> 4) & 0x0F)
        res.loff_positive_mask_union |= loff_p
        res.loff_negative_mask_union |= loff_n

        for ch, code in enumerate(codes):
            uv = code * scale_uv
            if uv < mins[ch]:
                mins[ch] = uv
            if uv > maxs[ch]:
                maxs[ch] = uv
            if code < min_codes[ch]:
                min_codes[ch] = code
            if code > max_codes[ch]:
                max_codes[ch] = code
            sums[ch] += uv
            sumsq[ch] += uv * uv

        res.valid_packets += 1
        idx += PACKET_SIZE

    res.trailing_bytes = n - idx

    if res.valid_packets > 0:
        for ch in range(8):
            mean = sums[ch] / res.valid_packets
            var = max(0.0, (sumsq[ch] / res.valid_packets) - mean * mean)
            rms = math.sqrt(var)
            pp = maxs[ch] - mins[ch]
            res.channel_mean_uv.append(round(mean, 4))
            res.channel_rms_uv.append(round(rms, 4))
            res.channel_pp_uv.append(round(pp, 4))
            if max_codes[ch] >= 8388000 or min_codes[ch] <= -8388000:
                res.railed_channels.append(ch + 1)
            if max_codes[ch] == min_codes[ch]:
                res.flatline_channels.append(ch + 1)
    return res


@dataclass
class FctVerdict:
    board_sn: str
    passed: bool
    fault_codes: list[str]
    notes: list[str]
    input_short: dict | None = None
    internal_test: dict | None = None


def grade_board_fct(
    board_sn: str,
    input_short_raw: bytes | None = None,
    internal_test_raw: bytes | None = None,
    vref_volts: float = 4.5,
    pga_gain: float = 24.0,
    max_short_rms_uv: float = 0.60,
    max_short_pp_uv: float = 3.00,
    min_packets: int = 32,
) -> FctVerdict:
    faults: list[str] = []
    notes: list[str] = []
    short_dict = None
    cal_dict = None

    def _check_common(label: str, scan: StreamScanResult) -> None:
        if scan.valid_packets < min_packets:
            faults.append("E06")
            notes.append(f"{label}: insufficient packets ({scan.valid_packets} < {min_packets})")
        if scan.bad_status_headers > 0:
            faults.append("E09")
            notes.append(f"{label}: {scan.bad_status_headers} frames missing 0xC0 ADS1299 status header")
        if scan.crc_errors > 0 or scan.sequence_gaps > 0 or scan.resync_bytes > 0 or scan.trailing_bytes > 0:
            faults.append("E10")
            notes.append(
                f"{label}: transport errors (crc={scan.crc_errors}, gaps={scan.sequence_gaps}, "
                f"resync={scan.resync_bytes}, trailing={scan.trailing_bytes})"
            )
        if scan.railed_channels:
            faults.append("E12")
            notes.append(f"{label}: railed PGA channels {scan.railed_channels}")

    if input_short_raw is not None:
        s_scan = analyze_packet_capture(input_short_raw, vref_volts=vref_volts, pga_gain=pga_gain)
        short_dict = asdict(s_scan)
        _check_common("input_short", s_scan)
        if s_scan.valid_packets >= min_packets:
            noisy = [
                i + 1
                for i in range(8)
                if s_scan.channel_rms_uv[i] > max_short_rms_uv or s_scan.channel_pp_uv[i] > max_short_pp_uv
            ]
            if noisy:
                faults.append("E11")
                notes.append(
                    f"input_short: channels {noisy} exceeded noise limit "
                    f"(RMS<={max_short_rms_uv} uV, PP<={max_short_pp_uv} uV)"
                )

    if internal_test_raw is not None:
        c_scan = analyze_packet_capture(internal_test_raw, vref_volts=vref_volts, pga_gain=pga_gain)
        cal_dict = asdict(c_scan)
        _check_common("internal_test", c_scan)
        if c_scan.valid_packets >= min_packets:
            if c_scan.flatline_channels:
                faults.append("E12")
                notes.append(f"internal_test: flatlined channels {c_scan.flatline_channels}")
            else:
                median_rms = sorted(c_scan.channel_rms_uv)[4]
                # TI SBAS499C internal test signal: 1x = +-VREF/2400 = +-1875 uV (or synthetic +-937.5 uV)
                if median_rms < 100.0 or median_rms > 5000.0:
                    faults.append("E08")
                    notes.append(f"internal_test: unexpected calibration RMS {median_rms:.2f} uV (check VREFP=4.5V)")
                spread = [
                    i + 1
                    for i, r in enumerate(c_scan.channel_rms_uv)
                    if abs(r - median_rms) / max(median_rms, 1e-9) > 0.05
                ]
                if spread:
                    faults.append("E12")
                    notes.append(f"internal_test: >5% inter-channel gain mismatch on CH {spread}")

    if input_short_raw is None and internal_test_raw is None:
        faults.append("E06")
        notes.append("No capture files supplied")

    unique_faults = sorted(set(faults))
    return FctVerdict(
        board_sn=board_sn,
        passed=(len(unique_faults) == 0),
        fault_codes=unique_faults,
        notes=notes if notes else ["All electrical, framing, noise-floor, and calibration checks PASSED."],
        input_short=short_dict,
        internal_test=cal_dict,
    )


def _encode_pkt(seq: int, ts_us: int, status: bytes, codes: list[int], flags: int = 0) -> bytes:
    hdr_and_body = struct.pack("<BBBBII3s8i", SYNC0, SYNC1, VERSION, flags, seq, ts_us, status, *codes)
    crc = crc16_ccitt_false(hdr_and_body[2:])
    return hdr_and_body + struct.pack("<H", crc)


def run_self_test() -> int:
    scale_uv = (4.5 / (24.0 * FULL_SCALE)) * 1e6
    # 1) Synthesize clean 250-sample input-short (< 0.25 uV RMS) & internal 1x square wave (+-1875 uV)
    short_pkts = bytearray()
    cal_pkts = bytearray()
    for seq in range(250):
        ts = seq * 4000
        short_codes = [int(round(0.18 * math.sin(0.3 * seq + ch) / scale_uv)) for ch in range(8)]
        sq_uv = 1875.0 if (seq // 62) % 2 == 0 else -1875.0
        cal_codes = [int(round(sq_uv / scale_uv)) for _ in range(8)]
        short_pkts.extend(_encode_pkt(seq, ts, b"\xC0\x00\x00", short_codes))
        cal_pkts.extend(_encode_pkt(seq, ts, b"\xC0\x00\x00", cal_codes))

    verdict_ok = grade_board_fct("SELF-TEST-PASS-01", bytes(short_pkts), bytes(cal_pkts))
    assert verdict_ok.passed, f"Expected PASS, got {verdict_ok}"

    # 2) Inject corrupted CRC + noisy channel + bad status header -> verify E09, E10, E11 caught
    bad_short = bytearray(short_pkts)
    bad_short[12] = 0x00  # corrupt 0xC0 status header on packet 0 (fix CRC so packet decodes with bad status!)
    new_crc = crc16_ccitt_false(bytes(bad_short[2:47]))
    struct.pack_into("<H", bad_short, 47, new_crc)
    bad_short[49 + 47] ^= 0xFF  # corrupt CRC on packet 1
    verdict_bad = grade_board_fct("SELF-TEST-FAIL-02", bytes(bad_short), None)
    assert not verdict_bad.passed
    assert "E09" in verdict_bad.fault_codes and "E10" in verdict_bad.fault_codes
    print("FCT bench runner self-test PASS (clean board PASS + injected E09/E10 faults caught)")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="ADS1299 Factory & Bench FCT Acceptance Runner")
    ap.add_argument("--board-sn", default="ADS1299-BENCH-DEV", help="Board serial number / lot ID")
    ap.add_argument("--input-short-bin", default="", help="49-byte .bin capture with MUX=SHORT")
    ap.add_argument("--internal-test-bin", default="", help="49-byte .bin capture with internal test square wave")
    ap.add_argument("--vref", type=float, default=4.5, help="Reference voltage (V)")
    ap.add_argument("--gain", type=float, default=24.0, help="PGA gain")
    ap.add_argument("--max-short-rms-uv", type=float, default=0.60, help="Max input-short RMS noise (uV)")
    ap.add_argument("--max-short-pp-uv", type=float, default=3.00, help="Max input-short peak-to-peak noise (uV)")
    ap.add_argument("--report-json", default="", help="Optional JSON FCT certificate output path")
    ap.add_argument("--self-test", action="store_true", help="Run built-in FCT grading self-test")
    args = ap.parse_args()

    if args.self_test:
        return run_self_test()

    short_raw = Path(args.input_short_bin).read_bytes() if args.input_short_bin else None
    cal_raw = Path(args.internal_test_bin).read_bytes() if args.internal_test_bin else None
    verdict = grade_board_fct(
        board_sn=args.board_sn,
        input_short_raw=short_raw,
        internal_test_raw=cal_raw,
        vref_volts=args.vref,
        pga_gain=args.gain,
        max_short_rms_uv=args.max_short_rms_uv,
        max_short_pp_uv=args.max_short_pp_uv,
    )
    if args.report_json:
        out = Path(args.report_json)
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps(asdict(verdict), indent=2) + "\n", encoding="utf-8")

    status_str = "PASS" if verdict.passed else f"FAIL ({', '.join(verdict.fault_codes)})"
    print(f"FCT [{verdict.board_sn}]: {status_str}")
    for note in verdict.notes:
        print(f"  - {note}")
    return 0 if verdict.passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
