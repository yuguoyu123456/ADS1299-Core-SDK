# Multi-ADS1299 Architecture (16 / 32 / 64 Channels)

Reference guidelines for scaling from a single 8-channel ADS1299 to **16, 32, or 64 synchronized channels**. See also [`docs/MULTI_ADS1299_SPI_ARCHITECTURE.md`](../../docs/MULTI_ADS1299_SPI_ARCHITECTURE.md) and `firmware/core_driver/ads1299/ads1299_multi.c`.

## Default Project Topology: Shared SPI + Independent CS

For 2 to 8 ADS1299 devices, the SDK recommends **shared `SCLK` / `MOSI` / `MISO` with one dedicated `CS_n` per device** over hardware daisy-chaining during initial bring-up:

| Aspect | Shared SPI + Independent CS (Recommended) | Hardware Daisy-Chain (`DAISY_EN=0`) |
|---|---|---|
| Per-chip register readback | Independent, full diagnostics per chip | Limited; requires careful SCLK budget |
| Fault isolation | One bad chip does not corrupt all downstream frames | Single failure breaks entire chain |
| Required SCLK at 64 ch @ 250 SPS | ~1.5–4 MHz easily meets 4 ms frame window | Single 216-byte burst (~432 kbps min) |
| Extra pins | 1 CS GPIO per ADS1299 (or 3-to-8 decoder) | 1 shared CS |

## Clock & Sample Synchronization Rules

1. **Common master clock (`CLK`)**: Drive Device 0 from its internal 2.048 MHz oscillator with `CONFIG1.CLK_EN = 1` (or an external low-jitter 2.048 MHz clock buffer), and fan out `CLK` through a zero-delay buffer to Devices 1..N (`CLKSEL = 0` on followers).
2. **Simultaneous `START`**: Tie all `START` pins together to one host GPIO so all modulators reset and begin converting on the exact same clock edge.
3. **Single `DRDY` interrupt**: Because all devices share `CLK` and `START`, monitor Device 0's `DRDY` (optionally cross-checking others during bring-up) and read all devices within one sample period (`1 / f_DR`).
4. **Shared `BIAS` and `SRB1`**: Designate Device 0 as the primary BIAS amplifier (`PD_BIAS = 1`) and route its `BIASOUT` / `SRB1` cleanly across the analog backplane; disable redundant BIAS buffers on follower chips to avoid contention.
