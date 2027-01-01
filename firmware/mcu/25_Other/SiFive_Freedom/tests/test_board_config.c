#include <assert.h>

#include "../board/board_ads1299_config.h"

int main(void)
{
    sifive_freedom_ads1299_board_config_t cfg =
        sifive_freedom_ads1299_board_config_default();

    assert(cfg.spi_hz == SIFIVE_FREEDOM_ADS1299_DEFAULT_SPI_HZ);
    assert(!sifive_freedom_ads1299_board_config_is_complete(&cfg));

    cfg.spi_instance = 0;
    cfg.pin_cs = 1;
    cfg.pin_drdy = 2;
    cfg.pin_reset = 3;
    cfg.pin_pwdn = 4;
    cfg.pin_start = 5;
    assert(sifive_freedom_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 0u;
    assert(!sifive_freedom_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 4000001u;
    assert(!sifive_freedom_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 4000000u;
    assert(sifive_freedom_ads1299_board_config_is_complete(&cfg));

    return 0;
}
