#include <assert.h>

#include "../board/board_ads1299_config.h"

int main(void)
{
    nrf52833_ads1299_board_config_t cfg =
        nrf52833_ads1299_board_config_default();

    assert(cfg.spi_hz == NRF52833_ADS1299_DEFAULT_SPI_HZ);
    assert(!nrf52833_ads1299_board_config_is_complete(&cfg));

    cfg.spi_instance = 0;
    cfg.pin_cs = 1;
    cfg.pin_drdy = 2;
    cfg.pin_reset = 3;
    cfg.pin_pwdn = 4;
    cfg.pin_start = 5;
    assert(nrf52833_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 0u;
    assert(!nrf52833_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 4000001u;
    assert(!nrf52833_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 4000000u;
    assert(nrf52833_ads1299_board_config_is_complete(&cfg));

    return 0;
}
