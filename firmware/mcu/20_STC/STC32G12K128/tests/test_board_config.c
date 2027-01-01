#include <assert.h>

#include "../board/board_ads1299_config.h"

int main(void)
{
    stc32g12k128_ads1299_board_config_t cfg =
        stc32g12k128_ads1299_board_config_default();

    assert(cfg.spi_hz == STC32G12K128_ADS1299_DEFAULT_SPI_HZ);
    assert(!stc32g12k128_ads1299_board_config_is_complete(&cfg));

    cfg.spi_instance = 0;
    cfg.pin_cs = 1;
    cfg.pin_drdy = 2;
    cfg.pin_reset = 3;
    cfg.pin_pwdn = 4;
    cfg.pin_start = 5;
    assert(stc32g12k128_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 0u;
    assert(!stc32g12k128_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 4000001u;
    assert(!stc32g12k128_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 4000000u;
    assert(stc32g12k128_ads1299_board_config_is_complete(&cfg));

    return 0;
}
