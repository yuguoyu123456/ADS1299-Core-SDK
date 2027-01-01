# ADS1299 Core Module Hardware Reference

Engineering checklist for bringing up a single-chip **ADS1299-4 / ADS1299-6 / ADS1299-8** analog front-end board. Always cross-check electrical ratings and pin numbers against the current **Texas Instruments SBAS499C** datasheet.

## Digital Interface Contract (Host MCU / FPGA / Linux SBC)

| Signal | Direction (Host -> ADS1299) | Notes |
|---|---|---|
| `SCLK` | Output | SPI Mode 1 (**CPOL=0, CPHA=1**), start bring-up at 1 MHz (up to 4–20 MHz per DVDD/t_SCLK limits) |
| `DIN` (MOSI) | Output | MSB-first, 8-bit transfers |
| `DOUT` (MISO) | Input | Tri-stated when `CS` is high |
| `CS` | Output (active-low) | Software-controlled GPIO owned by `firmware/core_driver/ads1299` |
| `DRDY` | Input (active-low) | Falling edge indicates new conversion data ready |
| `RESET` | Output (active-low) | Pull high for normal operation; ≥ 2 t_CLK low pulse triggers reset |
| `PWDN` | Output (active-low) | Pull high to enable internal references and clocks |
| `START` | Output (active-high) | Drive high (or use SPI `START` opcode) to begin conversions |

## Power & Analog Front-End Essentials

- **Analog rails**: Bipolar `±2.5 V` (`AVDD = +2.5 V, AVSS = -2.5 V`) or unipolar `5.0 V` (`AVDD = +5.0 V, AVSS = 0 V`) using low-noise LDOs with star-ground separation from digital `DVDD` (`1.8 V`–`3.3 V`).
- **Bypass capacitors**: Place `0.1 µF` + `1 µF` close to every `AVDD`, `AVSS`, and `DVDD` pin; fit TI-recommended `VCAP1` (22–100 µF), `VCAP2` (1 µF), `VCAP3` (1 µF + 0.1 µF), and `VCAP4` (1 µF) capacitors with low-ESR X7R/NP0 dielectrics.
- **Internal reference**: Enable `CONFIG3.PD_REFBUF = 1` for the built-in 4.5 V reference (stabilizes after power-up; wait ≥ 150 ms before calibrated measurements).
- **Input protection**: Add series current-limiting resistors (e.g., 4.7 kΩ–10 kΩ) plus low-capacitance ESD diodes and RC anti-aliasing filters before `INxP` / `INxN`.
- **BIAS & SRB**: Route `BIASOUT` through a closed-loop RC network (`BIASINV`) for common-mode rejection; expose `SRB1` (common reference bus) and `SRB2` jumpers for flexible montage selection.

## First-Power Bring-Up Checklist

1. Verify `AVDD`, `AVSS`, `DVDD`, `VCAP1` (~1.2 V above `AVSS`), and `VREFP` (4.5 V above `AVSS`) with a multimeter before attaching the host.
2. Run `probe_id` / `*_full_demo` to confirm `ID` register (`0x3E` for ADS1299-8, `0x3D` for ADS1299-6, `0x3C` for ADS1299-4).
3. Run `internal_test` to confirm expected square-wave amplitude at Gain=24.
4. Run `input_short` to verify input-referred noise stays near the datasheet floor (~1 µV_pp at 250 SPS, Gain=24).
