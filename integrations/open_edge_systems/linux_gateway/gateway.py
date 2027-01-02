#!/usr/bin/env python3
"""Cross-platform ADS1299-Core serial / binary-capture / synthetic WebSocket gateway.

Preserves canonical 49-byte ADS1299-Core host packet semantics while exposing
the `websocket-json-v1` JSON stream consumed by browsers, mobile apps, XR
headsets, smart-home bridges, and edge analytics nodes.
"""

from __future__ import annotations

import argparse
import asyncio
import json
import math
from pathlib import Path
import sys
import time
from typing import Any

import websockets

ROOT = Path(__file__).resolve().parents[3]
PC_PYTHON = ROOT / "pc_tools" / "python"
if str(PC_PYTHON) not in sys.path:
    sys.path.insert(0, str(PC_PYTHON))

from packet import FULL_SCALE_COUNTS, PacketStreamDecoder, decode_status_word  # noqa: E402
from serial_reader import packets_from_serial  # noqa: E402

_EOF = object()


class Hub:
    def __init__(self, *, sample_rate_hz: float = 250.0, vref_volts: float = 4.5, pga_gain: float = 24.0) -> None:
        self.clients: set[Any] = set()
        self.frames = 0
        self.gaps = 0
        self.last_sequence: int | None = None
        self.sample_rate_hz = float(sample_rate_hz)
        self.vref_volts = float(vref_volts)
        self.pga_gain = float(pga_gain)
        self.lsb_uv = (self.vref_volts / (self.pga_gain * FULL_SCALE_COUNTS)) * 1e6

    async def register(self, websocket: Any) -> None:
        self.clients.add(websocket)
        hello = {
            "type": "hello",
            "project": "ADS1299-Core-SDK",
            "transport": "websocket-json-v1",
            "channels": 8,
            "sample_rate_hz": self.sample_rate_hz,
            "vref_volts": self.vref_volts,
            "pga_gain": self.pga_gain,
            "lsb_uv": round(self.lsb_uv, 6),
            "server_time_unix_ms": int(time.time() * 1000),
        }
        await websocket.send(json.dumps(hello, separators=(",", ":")))

    def unregister(self, websocket: Any) -> None:
        self.clients.discard(websocket)

    def observe_sequence(self, sequence: int) -> None:
        if self.last_sequence is not None:
            expected = (self.last_sequence + 1) & 0xFFFFFFFF
            if (sequence & 0xFFFFFFFF) != expected:
                self.gaps += 1
        self.last_sequence = sequence & 0xFFFFFFFF
        self.frames += 1

    async def broadcast(self, payload: dict[str, Any]) -> None:
        if not self.clients:
            return
        message = json.dumps(payload, separators=(",", ":"))
        dead: list[Any] = []
        for client in tuple(self.clients):
            try:
                await client.send(message)
            except Exception:
                dead.append(client)
        for client in dead:
            self.unregister(client)


async def websocket_handler(websocket: Any, hub: Hub) -> None:
    await hub.register(websocket)
    try:
        async for message in websocket:
            if message == "status":
                await websocket.send(
                    json.dumps(
                        {
                            "type": "status",
                            "frames": hub.frames,
                            "gaps": hub.gaps,
                            "clients": len(hub.clients),
                            "sample_rate_hz": hub.sample_rate_hz,
                        },
                        separators=(",", ":"),
                    )
                )
    finally:
        hub.unregister(websocket)


def frame_to_json(frame: Any, hub: Hub, *, source_tag: str = "serial") -> dict[str, Any]:
    hub.observe_sequence(frame.sequence)
    st = decode_status_word(frame.status)
    return {
        "type": "eeg",
        "protocol_version": frame.version,
        "flags": frame.flags,
        "sequence": frame.sequence,
        "timestamp_us": frame.timestamp_us,
        "status_hex": frame.status.hex().upper(),
        "loff_statp": st.loff_statp,
        "loff_statn": st.loff_statn,
        "gpio": st.gpio,
        "channels": list(frame.channels),
        "channels_uv": [round(c * hub.lsb_uv, 3) for c in frame.channels],
        "gateway": {
            "received_frames": hub.frames,
            "sequence_gaps": hub.gaps,
            "source": source_tag,
        },
    }


def _next_or_eof(iterator: Any) -> Any:
    try:
        return next(iterator)
    except StopIteration:
        return _EOF


async def serial_source(hub: Hub, port: str, baud: int, max_frames: int = 0) -> None:
    iterator = packets_from_serial(port, baud)
    while True:
        frame = await asyncio.to_thread(_next_or_eof, iterator)
        if frame is _EOF:
            break
        await hub.broadcast(frame_to_json(frame, hub, source_tag="serial"))
        if max_frames > 0 and hub.frames >= max_frames:
            break


async def bin_file_source(hub: Hub, bin_path: Path, rate_hz: float, *, loop: bool = False, max_frames: int = 0) -> None:
    raw = bin_path.read_bytes()
    decoder = PacketStreamDecoder()
    frames = decoder.feed(raw)
    if not frames:
        raise ValueError(f"No valid 49-byte ADS1299 packets found in {bin_path}")
    period = 1.0 / rate_hz
    while True:
        for frame in frames:
            await hub.broadcast(frame_to_json(frame, hub, source_tag="bin_replay"))
            if max_frames > 0 and hub.frames >= max_frames:
                return
            await asyncio.sleep(period)
        if not loop:
            return


async def simulated_source(hub: Hub, rate_hz: float, max_frames: int = 0) -> None:
    sequence = 0
    t0 = time.perf_counter()
    period = 1.0 / rate_hz
    while True:
        now = time.perf_counter() - t0
        channels = [
            int(50000 * math.sin(2.0 * math.pi * (8.0 + ch * 0.35) * now + ch * 0.2))
            for ch in range(8)
        ]
        hub.observe_sequence(sequence)
        payload = {
            "type": "eeg",
            "protocol_version": 0,
            "flags": 0,
            "sequence": sequence,
            "timestamp_us": int(now * 1_000_000) & 0xFFFFFFFF,
            "status_hex": "C00000",
            "loff_statp": 0,
            "loff_statn": 0,
            "gpio": 0,
            "channels": channels,
            "channels_uv": [round(c * hub.lsb_uv, 3) for c in channels],
            "gateway": {
                "received_frames": hub.frames,
                "sequence_gaps": hub.gaps,
                "simulated": True,
                "source": "simulated",
            },
        }
        await hub.broadcast(payload)
        if max_frames > 0 and hub.frames >= max_frames:
            return
        sequence = (sequence + 1) & 0xFFFFFFFF
        await asyncio.sleep(period)


async def run(args: argparse.Namespace) -> None:
    hub = Hub(sample_rate_hz=args.rate, vref_volts=args.vref, pga_gain=args.gain)

    async def handler(websocket: Any) -> None:
        await websocket_handler(websocket, hub)

    if args.simulate:
        source_coro = simulated_source(hub, args.rate, max_frames=args.max_frames)
        source_desc = f"simulated 8-channel stream at {args.rate:g} Hz"
    elif args.bin_file:
        source_coro = bin_file_source(
            hub, Path(args.bin_file), args.rate, loop=args.loop, max_frames=args.max_frames
        )
        source_desc = f"49-byte binary replay {args.bin_file} at {args.rate:g} Hz"
    else:
        source_coro = serial_source(hub, args.serial, args.baud, max_frames=args.max_frames)
        source_desc = f"{args.serial} @ {args.baud} baud"

    print(f"ADS1299-Core gateway listening on ws://{args.host}:{args.ws_port}")
    print(f"Source: {source_desc}")

    async with websockets.serve(handler, args.host, args.ws_port, max_queue=16):
        source = asyncio.create_task(source_coro)
        try:
            await source
        finally:
            source.cancel()


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="ADS1299-Core serial / binary-capture / synthetic WebSocket integration gateway"
    )
    parser.add_argument("--serial", help="serial device, e.g. COM5 or /dev/ttyACM0")
    parser.add_argument("--baud", type=int, default=921600)
    parser.add_argument("--bin-file", help="replay a canonical 49-byte ADS1299 .bin capture")
    parser.add_argument("--loop", action="store_true", help="loop --bin-file continuously")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--ws-port", type=int, default=8765)
    parser.add_argument("--simulate", action="store_true", help="run without hardware")
    parser.add_argument("--rate", type=float, default=250.0, help="nominal sample rate in Hz")
    parser.add_argument("--vref", type=float, default=4.5, help="ADS1299 reference voltage (V)")
    parser.add_argument("--gain", type=float, default=24.0, help="ADS1299 PGA gain")
    parser.add_argument("--max-frames", type=int, default=0, help="exit cleanly after N frames (0 = unlimited)")
    args = parser.parse_args()
    if not args.simulate and not args.bin_file and not args.serial:
        parser.error("Provide one of --serial, --bin-file, or --simulate")
    if args.rate <= 0 or args.vref <= 0 or args.gain <= 0:
        parser.error("--rate, --vref, and --gain must be positive")
    return args


def main() -> None:
    asyncio.run(run(parse_args()))


if __name__ == "__main__":
    main()
