# Frontline Assembly & Bench Functional Circuit Test (FCT) SOP

**Audience:** SMT/PCBA assembly operators, laboratory hardware technicians, and students bringing up newly soldered ADS1299 boards.  
**Design Philosophy:** *Poka-Yoke* (error-proofing) — catch reversed power, cold TQFP-64 pins, missing `VCAP1`, or wrong SPI clock phase **before** connecting any MCU or electrode cable.

---

## Stage 1 — Pre-Power Visual & ESD Inspection (30 Seconds)

1. **ESD Wrist Strap & Mat:** Verify wrist-strap tester is **GREEN** (`1 MΩ` ground path). `ADS1299IPAG` CMOS analog inputs (`IN1P..IN8N`) are ultra-high-impedance (`> 1 GΩ`) and sensitive to HBM ESD.
2. **Pin-1 Orientation Poka-Yoke (4 Checkpoints):**
   - `U1 (ADS1299 TQFP-64)`: Molded circular dimple on top-left corner aligns with PCB **white dot / chamfered silkscreen corner** (`Pin 1 = IN8N`).
   - `D_ESD1..5`: Cathode bar / bevel faces Pin-1 dot.
   - `Y1 (2.048 MHz XO)`: Chamfered pad aligns with Pin-1 mark (`Pin 1 = OE/STBY`, `Pin 4 = VDD`).
   - `J_HOST (2x10 Shrouded IDC)`: Keyway slot faces **odd-numbered pin row (`Pin 1 = DVDD` square pad)**.
3. **0.5 mm Pitch TQFP Bridge Check:** Inspect all 4 sides of `U1` under 10×–20× magnification for solder bridges or lifted gull-wing leads, especially corners (`Pins 1/64`, `16/17`, `32/33`, `48/49`) and `VCAP1` (`Pin 28`).
4. **Capacitor Dielectric Check:** Confirm `C_DIFF1..8` and `C_CM1..16` come from the **C0G/NP0** reel (pale gray/white body on many vendors), never X7R (piezoelectric tap noise!).

---

## Stage 2 — Unconnected Power-On & 5-Point Multimeter Check (45 Seconds)

> [!CAUTION]
> **DO NOT** plug in the MCU/FPGA host ribbon cable yet. Set bench PSU current limit to **`50 mA`** per rail first.

| Step | Multimeter Black Probe | Multimeter Red Probe | PASS Window | If FAIL → Fault Code |
|---:|---|---|---|---|
| 1 | `DGND` | `DVDD` (`J_HOST` Pin 1) | `3.20 V – 3.40 V` (or `1.75–1.90 V` for 1.8V I/O) | `E01` (Digital LDO / short) |
| 2 | `DGND` | `AVDD` (`TP_AVDD`) | `+2.45 V – +2.55 V` (bipolar) or `+4.90 V – +5.10 V` (unipolar) | `E02` (Positive analog LDO) |
| 3 | `DGND` | `AVSS` (`TP_AVSS`) | `-2.55 V – -2.45 V` (bipolar) or `0.00 V ± 0.02 V` (unipolar) | `E03` (Negative rail / charge pump) |
| 4 | **`AVSS`** | **`VCAP1` (`U1` Pin 28)** | **`+1.10 V – +1.30 V` above `AVSS`** | **`E04` (PWDN low / cold Pin 28 / dead IC)** |
| 5 | `DGND` | Bench PSU `I_total` | **`5 mA – 18 mA`** (1× ADS1299 idle) | `E05` (`> 35 mA` = rail bridge / latch-up; power off immediately!) |

**Golden Rule of ADS1299 Bench Testing:** If `VCAP1 - AVSS ≈ 1.20 V`, the ADS1299 internal bandgap, power-on reset, and `PWDN` pin are alive. Never waste time debugging SPI software until `VCAP1` reads `~1.2 V` above `AVSS`!

---

## Stage 3 — Automated Host FCT Acceptance Sequence (60 Seconds)

Connect the keyed `J_HOST` ribbon cable to the FCT test jig (or any reference MCU/Linux SBC) and run the automated acceptance grader [`pc_tools/python/fct_bench_runner.py`](../pc_tools/python/fct_bench_runner.py):

```bash
# Quick built-in self-verification of the FCT grading engine
python3 pc_tools/python/fct_bench_runner.py --self-test

# Grade a captured shorted-input noise file and internal calibration square-wave file
python3 pc_tools/python/fct_bench_runner.py \
  --board-sn ADS1299-REV1-0001 \
  --input-short-bin /tmp/board0001_short.bin \
  --internal-test-bin /tmp/board0001_cal.bin \
  --report-json /tmp/board0001_fct.json
```

### Quantitative PASS / FAIL Acceptance Thresholds (250 SPS, Gain = 24, `VREF` = 4.5 V)

| Test Item | Condition | Numerical PASS Criterion | Fault Code on Failure |
|---|---|---|---|
| Device ID | `SDATAC` + `RREG 0x00` | `0x3E` (8CH), `0x3D` (6CH), or `0x3C` (4CH) | `E06` (`0x00`/`0xFF`) or `E07` (bit-shifted ID = SPI Mode 0/3!) |
| Internal Ref `VREFP` | `CONFIG3.PD_REFBUF = 1`, wait 150 ms | `VREFP - AVSS = 4.50 V ± 0.05 V` | `E08` (`C_VREF` / `VCAP3` / Pin 24–26 solder) |
| Status Header | Every 27-byte frame `status[0]` | `(status[0] & 0xF0) == 0xC0` on 100% of frames | `E09` (DRDY glitch / SCLK ringing / CS framing) |
| Packet Integrity | 1,000 frames (4.0 s @ 250 SPS) | `crc_errors == 0` and `sequence_gaps == 0` | `E10` (UART baud / DMA / ring-buffer overrun) |
| Input-Short Noise | `CHnSET = 0x61` (`MUX = SHORT`, Gain = 24) | Per-channel `RMS <= 0.45 µV` and `PP <= 2.50 µV` | `E11` (Noisy LDO / missing `C_VREF` / ground loop) |
| Internal Square Wave | `CONFIG2 = 0xD0`, `CHnSET = 0x65` | Non-zero bimodal square wave across all 8 CH, channel-to-channel spread `<= 5%` | `E12` (Dead PGA channel / register write verify error) |

---

## Stage 4 — Frontline Fault-Code → 30-Second Rework Lookup Table

| Code | Symptom Observed | Root Cause (95% Probability) | Immediate Bench Action |
|---|---|---|---|
| `E01` | `DVDD` out of range | `3.3V` LDO shutdown or `DVDD-DGND` bridge | Check `J_HOST` Pin 1–3 resistance (`> 1 kΩ` unpowered) |
| `E02` | `AVDD` out of range | Analog LDO enable pin or feedback divider open | Reflow `U_LDO_P` and check input supply |
| `E03` | `AVSS` stuck near `0 V` on bipolar board | Negative LDO / inverter (`TPS7A3301` / charge pump) not starting | Check `U_LDO_N` enable & output tantalum/X7R polarity |
| `E04` | `VCAP1 - AVSS < 0.5 V` | `PWDN_N` (`Pin 35`) or `RESET_N` (`Pin 36`) held LOW, or `C_VCAP1A` (`22 µF`, `Pin 28`) open/shorted | Measure `Pin 35` & `Pin 36` (`must be == DVDD`); reflow `Pin 28` & `C_VCAP1A` |
| `E05` | Supply current `> 35 mA` | Reversed `U1` Pin-1 or `AVDD-AVSS` bridge under TQFP | Power off immediately; inspect `U1` Pin-1 dot & power pins |
| `E06` | `ID` reads `0x00` or `0xFF` | Swapped `MISO`/`MOSI`, `CS_N` stuck HIGH, or missing `CLK` when `CLKSEL=0` | Probe `CS_N`, `SCLK`, `DIN`, `DOUT` during `probe_id` |
| `E07` | `ID` reads `0x7C` or `0x1F` (`0x3E << 1` / `>> 1`) | Host MCU configured in **SPI Mode 0** (`CPHA=0`) instead of **SPI Mode 1** (`CPOL=0, CPHA=1`) | Fix host SPI phase to `CPOL=0, CPHA=1` (`2nd edge` capture) |
| `E08` | Square-wave amplitude wrong on all 8 CH | `VREFP` (`4.5 V`) unbuffered or `C_VREF` (`10 µF`) missing | Enable `CONFIG3 = 0xE0`, wait `150 ms`, measure `VREFP - AVSS` |
| `E09` | Occasional `status[0] != 0xC*` | Reading SPI while `DRDY_N` transitions (race condition) or long unshielded `SCLK` wire ringing | Trigger SPI strictly on `DRDY_N` falling edge; add `22–33 Ω` series damping on `SCLK` |
| `E10` | Sequence gaps or CRC mismatches | Host UART baud too low (`< 250 kbps` for 8CH @ 250 SPS) or blocking `printf` inside ISR | Use `921600` baud + ring buffer (`ads1299_ring_buffer.h`) |
| `E11` | Shorted-input noise `> 2.5 µV_pp` | Switching USB 5V ripple coupling into `AVDD`/`VREFP`, or X7R capacitor microphonics | Check `AVDD` ripple (`< 1 mV_pp`), verify `C_VREF` & star ground |
| `E12` | One channel flatlined or railed (`±8388607`) | Open/bridged `U1` analog pin (`Pins 1–16`) or open `R_PROT` on that channel | Reflow `U1` left-edge pins (`IN8N..IN1P`) & measure `R_PROT = 4.99 kΩ` |
