# DSP_Cadence_Tensilica DSP_Cadence_Tensilica Vendor BSP / HAL Build Integration

Status: TEMPLATE / PLANNED (host contract tests pass; target cross-compiler and board verification require the vendor SDK and physical hardware).

Integrate with the official vendor BSP / SDK for DSP_Cadence_Tensilica. Configure the SPI controller in Mode 1 (CPOL=0, CPHA=1), 8-bit MSB-first, with software-controlled CS.

## Source files to add to your DSP_Cadence_Tensilica Vendor BSP / HAL project

- Shared core driver: `firmware/core_driver/ads1299/` (`ads1299.c`, `ads1299_frame.c`, `ads1299_model.c`, `ads1299_multi.c`)
- MCU port layer: `ads1299_port/ads1299_spi.c`, `ads1299_port/ads1299_gpio.c`, `ads1299_port/ads1299_drdy.c`
- Board binding and adapter: `board/board_ads1299_binding.c`, `board/dsp_cadence_tensilica_vendor_bsp_adapter.c`
- Exactly one progressive bring-up example at a time:
  1. `examples/probe_id.c`
  2. `examples/internal_test.c`
  3. `examples/input_short.c`
  4. `examples/eeg_250sps.c`
  5. `examples/stream_bounded.c`

## Include paths and opt-in macro

- Add include directories: `firmware/core_driver/ads1299`, `ads1299_port`, `board`, and your DSP_Cadence_Tensilica Vendor BSP / HAL device/board headers.
- Define `DSP_CADENCE_TENSILICA_ADS1299_ENABLE_VENDOR_BSP_ADAPTER=1` when compiling `board/dsp_cadence_tensilica_vendor_bsp_adapter.c`. Without this macro, `board/board_ads1299_binding.c` intentionally fails closed with `DSP_CADENCE_TENSILICA_ADS1299_BIND_ERR_SDK`.

## Hardware contract and bring-up order

- SPI bus: Master/Controller, Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first, software-controlled CS. Start at 1 MHz; the default validator caps bring-up at 4 MHz.
- GPIOs: `DRDY` input (active-low), `CS`, `RESET`, `PWDN`, `START` outputs. Assign concrete board resource IDs in `board/board_ads1299_config.h`.
- Keep all ADS1299 register and acquisition semantics in `firmware/core_driver/ads1299`. Keep radio/network/console transport outside the DRDY-critical path.
- Keep status as `Planned` until an actual DSP_Cadence_Tensilica Vendor BSP / HAL toolchain build succeeds (`Compiles`) and physical bench capture succeeds (`Bench-tested`).
