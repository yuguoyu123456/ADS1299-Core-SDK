<p align="center">
  <img src="../../assets/images/cartoon/07-packet-transport.jpg" alt="Unified 49-Byte Packet and 6 Transport Backends" width="100%">
</p>

# ADS1299 transport layer

This directory moves complete ADS1299 sample packets from an acquisition task
to a host link. It does not access ADS1299 registers, SPI, CS, DRDY, RESET or
START. Those responsibilities remain in the Core Driver and MCU/FPGA Port.

`ads1299_transport.[ch]` provides a small callback contract for bounded writes,
partial-write handling and optional flush. `ads1299_transport_send_sample()`
encodes the repository's versioned 49-byte packet from
`firmware/common/data_packet/` before submission.

## Data path

```text
ADS1299 -> Core Driver -> acquisition queue -> Transport -> PC/mobile/edge host
```

Never call a blocking transport from the DRDY interrupt. Copy the parsed frame
to a bounded queue and transmit it from a lower-priority task. Queue overflow,
sequence gaps and reconnect behaviour must be visible to the application.

## Backends

| Backend | Directory | Implementation & Boundary |
|---|---|---|
| UART | `uart/` | `ads1299_transport_uart.[ch]` — baud floor check, non-blocking chunk write & byte counters |
| USB | `usb/` | `ads1299_transport_usb.[ch]` — FS 64B / HS 512B MPS chunking & disconnect guard |
| BLE | `ble/` | `ads1299_transport_ble.[ch]` — `ATT_MTU - 3` fragmentation, dynamic MTU update & subscription guard |
| Wi-Fi | `wifi/` | `ads1299_transport_wifi.[ch]` — stream/datagram MTU chunking & offline guard |
| Ethernet | `ethernet/` | `ads1299_transport_ethernet.[ch]` — socket payload chunking & link-down guard |
| LSL | `lsl/` | `ads1299_lsl_bridge.py` — host-side 49-byte CRC-16 packet decoder & `pylsl` outlet bridge |

All five C backend adapters are verified on host by `tests/c/test_ads1299_transport_backends.c`
without bundling vendor middleware or claiming physical bench testing.
