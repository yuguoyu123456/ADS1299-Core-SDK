/* ARM_CortexM0Plus_Generic progressive example 2: ADS1299 internal test signal diagnostic.
 * Board/SDK details stay behind board_ads1299_binding and ads1299_port. */
#include "ads1299.h"
#include "ads1299_spi.h"
#include "board_ads1299_binding.h"

int main(void)
{
    ads1299_platform_hal_t hal;
    ads1299_mcu_port_t mcu;
    ads1299_t device;
    ads1299_device_id_t identity;
    ads1299_frame_t frame;
    arm_cortexm0plus_generic_ads1299_board_config_t cfg = arm_cortexm0plus_generic_ads1299_board_config_default();

    if (arm_cortexm0plus_generic_ads1299_make_hal(&cfg, &hal) != ARM_CORTEXM0PLUS_GENERIC_ADS1299_BIND_OK) return 1;
    if (ads1299_mcu_port_init(&mcu, &hal) != 0) return 2;

    ads1299_port_t port = ads1299_mcu_make_port(&mcu);
    if (ads1299_init(&device, &port) != ADS1299_OK) return 3;
    if (ads1299_hardware_reset(&device) != ADS1299_OK) return 4;
    if (ads1299_sdatac(&device) != ADS1299_OK) return 5;
    if (ads1299_read_device_id(&device, &identity) != ADS1299_OK ||
        !identity.is_ads1299_family) return 6;

    if (ads1299_configure_internal_test(&device, ADS1299_GAIN_24, 0,
                                        ADS1299_TEST_FREQ_FCLK_DIV_2_21) != ADS1299_OK)
        return 7;
    if (ads1299_rdatac(&device) != ADS1299_OK) return 8;
    if (ads1299_start(&device) != ADS1299_OK) {
        (void)ads1299_sdatac(&device);
        return 9;
    }

    for (unsigned sample = 0; sample < 32u; ++sample) {
        if (ads1299_wait_drdy(&device, 100000u, 100u) != ADS1299_OK) {
            (void)ads1299_stop(&device);
            (void)ads1299_sdatac(&device);
            return 10;
        }
        if (ads1299_read_frame_continuous(&device, &frame) != ADS1299_OK) {
            (void)ads1299_stop(&device);
            (void)ads1299_sdatac(&device);
            return 11;
        }
    }

    if (ads1299_stop(&device) != ADS1299_OK) return 12;
    if (ads1299_sdatac(&device) != ADS1299_OK) return 13;
    return 0;
}
