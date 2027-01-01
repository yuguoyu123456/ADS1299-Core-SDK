<p align="center">
  <img src="../assets/images/cartoon/07-packet-transport.jpg" alt="PC Tools and Canonical 49-Byte Packet Protocol" width="100%">
</p>

# PC Tools

Computer-side tools for receiving, checking, recording and visualizing ADS1299-Core data.

## Start here

- `PROTOCOL.md` — canonical 49-byte CRC-16 packet format used across MCU, FPGA, and Linux SBC targets.
- `python/packet.py` — reusable Python packet encoder/decoder matching `firmware/common/data_packet/`.
- `python/packet_replay.py` — zero-dependency CLI tool to CRC-verify, summarize µV statistics, and convert `.bin` captures into `.csv`.
- `python/serial_reader.py`, `python/record_csv.py`, `python/live_plot.py` — live serial streaming, recording, and plotting utilities.

The PC layer is intentionally independent of the selected controller. All 210 MCU, 25 FPGA, and 6 Linux compute targets share this exact 49-byte wire format.

Firmware-side packet encoding lives under `firmware/common/data_packet/`; transport backend adapters (UART/USB/BLE/Wi-Fi/Ethernet/LSL) live under `firmware/transport/`.
