# ADS1299-Core Serial & Binary-Capture to WebSocket Gateway

Executable cross-platform gateway (`integrations/open_edge_systems/linux_gateway/`) that bridges the repository's canonical **49-byte CRC-16 ADS1299-Core packet stream** into the `websocket-json-v1` JSON stream consumed by [`web_pwa`](../../mobile/web_pwa/README.md), mobile/desktop clients, XR headsets, and IoT/MQTT bridges.

## Install

```bash
python3 -m pip install -r integrations/open_edge_systems/linux_gateway/requirements.txt
```

## 3 Input Modes

### 1. Synthetic 8-Channel Stream (Zero Hardware)

```bash
python3 integrations/open_edge_systems/linux_gateway/gateway.py --simulate --rate 250
```

### 2. Replay Any Canonical 49-Byte `.bin` Capture

```bash
python3 integrations/open_edge_systems/linux_gateway/gateway.py \
  --bin-file /tmp/alpha.bin --loop --rate 250
```

### 3. Live ADS1299-Core Serial / USB-CDC Stream

```bash
# Linux
python3 integrations/open_edge_systems/linux_gateway/gateway.py --serial /dev/ttyACM0 --baud 921600
# Windows
python gateway.py --serial COM5 --baud 921600
```

## JSON Wire Format (`websocket-json-v1`)

Formal JSON Schema: [`../../protocols/websocket_json_v1.schema.json`](../../protocols/websocket_json_v1.schema.json).

```json
{
  "type": "eeg",
  "protocol_version": 0,
  "flags": 0,
  "sequence": 1250,
  "timestamp_us": 5000000,
  "status_hex": "C00000",
  "loff_statp": 0,
  "loff_statn": 0,
  "gpio": 0,
  "channels": [102, -51, 77, 20, -10, 8, 44, -32],
  "channels_uv": [2.28, -1.14, 1.722, 0.447, -0.224, 0.179, 0.984, -0.715],
  "gateway": {
    "received_frames": 1251,
    "sequence_gaps": 0,
    "source": "serial"
  }
}
```

## Network Security Note

Default binding is `127.0.0.1` (`ws://127.0.0.1:8765`). Use `--host 0.0.0.0` only on trusted isolated lab LANs; do not expose unauthenticated WebSocket ports to public networks.

## Validation Status

- Python syntax & end-to-end WebSocket frame delivery: **CI-Verified** (`.github/workflows/integrations-ci.yml`)
- 49-byte `.bin` packet stream replay: **CI-Verified**
- Physical ADS1299 UART/USB-CDC long-run hardware bench test: **Pending Hardware Validation**
