# Atmel_ATmega328 avr-libc / Microchip AVR Device Pack Build Integration

Status: TEMPLATE / PLANNED (host contract tests pass; target cross-compiler and board verification require the vendor SDK and physical hardware).

Use avr-gcc / avr-libc for Atmel_ATmega328. Note tight SRAM/Flash limits on 8-bit AVR devices. Configure hardware SPI (or USI on ATtiny) in Mode 1 (CPOL=0, CPHA=1), MSB-first, software CS.

## Source files to add to your avr-libc / Microchip AVR Device Pack project

- Shared core driver: `firmware/core_driver/ads1299/` (`ads1299.c`, `ads1299_frame.c`, `ads1299_model.c`, `ads1299_multi.c`)
- MCU port layer: `ads1299_port/ads1299_spi.c`, `ads1299_port/ads1299_gpio.c`, `ads1299_port/ads1299_drdy.c`
- Board binding and adapter: `board/board_ads1299_binding.c`, `board/atmel_atmega328_avr_libc_adapter.c`
- Exactly one progressive bring-up example at a time:
  1. `examples/probe_id.c`
  2. `examples/internal_test.c`
  3. `examples/input_short.c`
  4. `examples/eeg_250sps.c`
  5. `examples/stream_bounded.c`

## Include paths and opt-in macro

- Add include directories: `firmware/core_driver/ads1299`, `ads1299_port`, `board`, and your avr-libc / Microchip AVR Device Pack device/board headers.
- Define `ATMEL_ATMEGA328_ADS1299_ENABLE_AVR_ADAPTER=1` when compiling `board/atmel_atmega328_avr_libc_adapter.c`. Without this macro, `board/board_ads1299_binding.c` intentionally fails closed with `ATMEL_ATMEGA328_ADS1299_BIND_ERR_SDK`.

## Hardware contract and bring-up order

- SPI bus: Master/Controller, Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first, software-controlled CS. Start at 1 MHz; the default validator caps bring-up at 4 MHz.
- GPIOs: `DRDY` input (active-low), `CS`, `RESET`, `PWDN`, `START` outputs. Assign concrete board resource IDs in `board/board_ads1299_config.h`.
- Keep all ADS1299 register and acquisition semantics in `firmware/core_driver/ads1299`. Keep radio/network/console transport outside the DRDY-critical path.
- Keep status as `Planned` until an actual avr-libc / Microchip AVR Device Pack toolchain build succeeds (`Compiles`) and physical bench capture succeeds (`Bench-tested`).
