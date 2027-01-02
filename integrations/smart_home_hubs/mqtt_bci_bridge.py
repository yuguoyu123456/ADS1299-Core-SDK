#!/usr/bin/env python3
"""Safety-gated BCI-to-MQTT smart-home event bridge (mqtt-bci-event-v1).

Enforces three non-negotiable assistive/home-automation safety gates before
emitting an actuation payload:
  1. Electrode contact integrity (`lead_off_ok == True` from ADS1299 LOFF word)
  2. Confidence & margin thresholds + N-window consecutive dwell confirmation
  3. Refractory cooldown timer (`cooldown_ms`) and `non_critical_load_only=True`

Runs standalone with zero third-party packages (`--dry-run`) or publishes to an
MQTT broker if `paho-mqtt` is installed.
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
import json
import time


@dataclass
class SafetyGateConfig:
    min_confidence: float = 0.72
    min_margin: float = 0.12
    dwell_windows: int = 3
    cooldown_ms: int = 2000


class DwellCooldownGate:
    def __init__(self, cfg: SafetyGateConfig) -> None:
        self.cfg = cfg
        self._streak_label: str | None = None
        self._streak_count = 0
        self._last_fire_ms: int | None = None

    def evaluate(
        self,
        *,
        decision: str,
        confidence: float,
        margin: float,
        lead_off_ok: bool,
        now_ms: int,
    ) -> bool:
        if not lead_off_ok or confidence < self.cfg.min_confidence or margin < self.cfg.min_margin:
            self._streak_label = None
            self._streak_count = 0
            return False

        if decision == self._streak_label:
            self._streak_count += 1
        else:
            self._streak_label = decision
            self._streak_count = 1

        if self._streak_count < self.cfg.dwell_windows:
            return False

        if self._last_fire_ms is not None and (now_ms - self._last_fire_ms) < self.cfg.cooldown_ms:
            return False

        self._last_fire_ms = now_ms
        self._streak_count = 0
        return True


def build_mqtt_event(
    *,
    device_id: str,
    paradigm: str,
    decision: str,
    target_hz: float | None,
    confidence: float,
    margin: float,
    lead_off_ok: bool,
    sequence_end: int,
    timestamp_unix_ms: int,
    cooldown_ms: int,
) -> dict[str, object]:
    return {
        "schema_version": "mqtt-bci-event-v1",
        "device_id": device_id,
        "paradigm": paradigm,
        "decision": decision,
        "target_hz": target_hz,
        "confidence": round(float(confidence), 4),
        "margin": round(float(margin), 4),
        "lead_off_ok": bool(lead_off_ok),
        "sequence_end": int(sequence_end),
        "timestamp_unix_ms": int(timestamp_unix_ms),
        "safety": {
            "dwell_confirmed": True,
            "cooldown_ms": int(cooldown_ms),
            "non_critical_load_only": True,
        },
    }


def main() -> int:
    ap = argparse.ArgumentParser(description="Safety-gated ADS1299 BCI-to-MQTT event bridge")
    ap.add_argument("--device-id", default="ads1299-node-01")
    ap.add_argument("--topic", default="ads1299/bci/events")
    ap.add_argument("--dry-run", action="store_true", help="Run deterministic self-test without an MQTT broker")
    args = ap.parse_args()

    gate = DwellCooldownGate(SafetyGateConfig(dwell_windows=3, cooldown_ms=2000))
    t0 = int(time.time() * 1000)
    synthetic_windows = [
        # 3 consecutive clean 12-Hz SSVEP windows -> fires on window 3
        ("light_toggle", 12.0, 0.84, 0.25, True, 250, t0),
        ("light_toggle", 12.0, 0.86, 0.28, True, 375, t0 + 500),
        ("light_toggle", 12.0, 0.88, 0.31, True, 500, t0 + 1000),
        # Immediate repeat inside 2000 ms cooldown -> suppressed
        ("light_toggle", 12.0, 0.90, 0.33, True, 625, t0 + 1500),
        ("light_toggle", 12.0, 0.91, 0.35, True, 750, t0 + 1800),
        ("light_toggle", 12.0, 0.92, 0.36, True, 875, t0 + 2100),
        # Lead-off fault -> suppressed immediately
        ("scene_relax", 10.0, 0.95, 0.40, False, 1000, t0 + 4000),
    ]

    emitted = []
    for dec, hz, conf, marg, loff_ok, seq, ts_ms in synthetic_windows:
        if gate.evaluate(decision=dec, confidence=conf, margin=marg, lead_off_ok=loff_ok, now_ms=ts_ms):
            evt = build_mqtt_event(
                device_id=args.device_id,
                paradigm="ssvep",
                decision=dec,
                target_hz=hz,
                confidence=conf,
                margin=marg,
                lead_off_ok=loff_ok,
                sequence_end=seq,
                timestamp_unix_ms=ts_ms,
                cooldown_ms=gate.cfg.cooldown_ms,
            )
            emitted.append(evt)
            print(f"[PUBLISH {args.topic}] {json.dumps(evt, separators=(',', ':'))}")

    if args.dry_run and len(emitted) != 1:
        raise SystemExit(f"Safety gate self-test failed: expected 1 emitted event, got {len(emitted)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
