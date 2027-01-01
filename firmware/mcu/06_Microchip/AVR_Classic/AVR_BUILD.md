# AVR_Classic Microchip AVR-Libc / MCC Melody Build Integration

Status: TEMPLATE / PLANNED (host contract tests pass; target cross-compiler and board verification require the vendor SDK and physical hardware).

Use Microchip MPLAB XC8 or avr-gcc for AVR_Classic. Configure hardware SPI in Master mode, SPI Mode 1 (`SPI_MODE_1_gc` / CPOL=0, CPHA=1), MSB-first, software GPIO CS.

## Source files to add to your Microchip AVR-Libc / MCC Melody project

- Shared core driver: `firmware/core_driver/ads1299/` (`ads1299.c`, `ads1299_frame.c`, `ads1299_model.c`, `ads1299_multi.c`)
- MCU port layer: `ads1299_port/ads1299_spi.c`, `ads1299_port/ads1299_gpio.c`, `ads1299_port/ads1299_drdy.c`
- Board binding and adapter: `board/board_ads1299_binding.c`, `board/avr_classic_avr_libc_adapter.c`
- Exactly one progressive bring-up example at a time:
  1. `examples/probe_id.c`
  2. `examples/internal_test.c`
  3. `examples/input_short.c`
  4. `examples/eeg_250sps.c`
  5. `examples/stream_bounded.c`

## Include paths and opt-in macro

- Add include directories: `firmware/core_driver/ads1299`, `ads1299_port`, `board`, and your Microchip AVR-Libc / MCC Melody device/board headers.
- Define `AVR_CLASSIC_ADS1299_ENABLE_AVR_ADAPTER=1` when compiling `board/avr_classic_avr_libc_adapter.c`. Without this macro, `board/board_ads1299_binding.c` intentionally fails closed with `AVR_CLASSIC_ADS1299_BIND_ERR_SDK`.

## Hardware contract and bring-up order

- SPI bus: Master/Controller, Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first, software-controlled CS. Start at 1 MHz; the default validator caps bring-up at 4 MHz.
- GPIOs: `DRDY` input (active-low), `CS`, `RESET`, `PWDN`, `START` outputs. Assign concrete board resource IDs in `board/board_ads1299_config.h`.
- Keep all ADS1299 register and acquisition semantics in `firmware/core_driver/ads1299`. Keep radio/network/console transport outside the DRDY-critical path.
- Keep status as `Planned` until an actual Microchip AVR-Libc / MCC Melody toolchain build succeeds (`Compiles`) and physical bench capture succeeds (`Bench-tested`).
