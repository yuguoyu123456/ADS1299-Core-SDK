# ADS1299 Hardware Bring-Up Troubleshooting Decision Tree

Fast symptom-to-root-cause guide for students, firmware engineers, and bench technicians.

```mermaid
flowchart TD
    A["Power On Board"] --> B{"Pre-SPI Multimeter Check:\nVCAP1 ≈ AVSS + 1.2V?\nVREFP - AVSS ≈ 4.5V?"}
    B -- "No" --> B1["STOP! Check AVDD/AVSS rails,\nINTERNAL VREF bit CONFIG3[7]=1,\nand 100 uF VCAP1 polarity (SOP E01-E04)"]
    B -- "Yes" --> C{"Read ID Register (0x00)\nReturns 0x3E / 0x3D / 0x3C?"}
    C -- "Reads 0x00 or 0xFF" --> C1["Check SPI Mode 1 (CPOL=0, CPHA=1),\nsend SDATAC (0x11) first, PWDN=1, RESET=1,\nand tSCCS >= 4 tCLK before CS high"]
    C -- "Bit-shifted e.g. 0x7C / 0x1F" --> C2["Wrong SPI clock phase! Switch from\nMode 0/3 to Mode 1 (CPOL=0, CPHA=1)"]
    C -- "Yes (0x3E)" --> D{"DRDY Toggling at 250 Hz\nafter START + RDATAC?"}
    D -- "No" --> D1["Verify CLKSEL pin (high for internal 2.048 MHz),\nassert START high or send START (0x08)"]
    D -- "Yes" --> E{"Internal 1x Test Signal\nShows ±1875 uV Square Wave?"}
    E -- "Railed at ±187500 uV" --> E1["Ensure CONFIG2=0xD0 and CHnSET=0x65;\ncheck status header starts with 0xC"]
    E -- "Clean ±1875 uV" --> F{"Input-Short Noise (CHnSET=0x01)\n< 1.0 uVrms @ 250 SPS?"}
    F -- "High 50/60 Hz or > 2 uVrms" --> F1["Separate analog/digital ground return,\nuse LDO after DCDC, shorten SPI jumper wires"]
    F -- "Yes (< 1.0 uVrms)" --> G["Ready for Wet/Dry Electrodes!\nConnect SRB1 Reference + BIAS Drive"]
```

## Top 5 Classic Mistakes

1. **Reading registers without sending `SDATAC (0x11)` first**: ADS1299 powers up in `RDATAC` continuous mode and ignores `RREG`/`WREG` until `SDATAC` is decoded (`>= 4 tCLK`).
2. **Using SPI Mode 0 (`CPOL=0, CPHA=0`) instead of SPI Mode 1 (`CPOL=0, CPHA=1`)**: causes 1-bit MSB shift (`0x3E` becomes `0x7C` or `0x1F`) and corrupts the `0xC0` status nibble.
3. **Forgetting `CONFIG3 = 0xE0` (internal reference buffer power-up)**: leaves `VREFP` unbuffered so all 8 channels rail or drift wildly.
4. **Running 250 SPS × 49-byte packets over `115200` baud UART**: `250 * 49 * 10 = 122,500 bps > 115,200 bps` causes deterministic FIFO overflow (`FLAGS` bit 6). Always use **`>= 230400` baud** (`921600` recommended).
5. **Floating `SRB1` or `BIAS` with human electrodes**: high-impedance differential PGA inputs saturate on common-mode 50/60 Hz body potential unless `SRB1` and `BIAS` establish a valid common-mode return path within `AVSS + 0.3 V .. AVDD - 0.3 V`.
