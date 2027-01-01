#include <assert.h>

#include "../board/board_ads1299_config.h"

int main(void)
{
    sipeed_maix_riscv_ads1299_board_config_t cfg =
        sipeed_maix_riscv_ads1299_board_config_default();

    assert(cfg.spi_hz == SIPEED_MAIX_RISCV_ADS1299_DEFAULT_SPI_HZ);
    assert(!sipeed_maix_riscv_ads1299_board_config_is_complete(&cfg));

    cfg.spi_instance = 0;
    cfg.pin_cs = 1;
    cfg.pin_drdy = 2;
    cfg.pin_reset = 3;
    cfg.pin_pwdn = 4;
    cfg.pin_start = 5;
    assert(sipeed_maix_riscv_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 0u;
    assert(!sipeed_maix_riscv_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 4000001u;
    assert(!sipeed_maix_riscv_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 4000000u;
    assert(sipeed_maix_riscv_ads1299_board_config_is_complete(&cfg));

    return 0;
}
