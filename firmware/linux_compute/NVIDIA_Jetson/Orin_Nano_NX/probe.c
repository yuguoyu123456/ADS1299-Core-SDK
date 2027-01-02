#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ads1299.h"
#include "ads1299_linux_port.h"
#include "board_config.h"

static int config_ready(void){if(JETSON_ORIN_ADS1299_CS_LINE==UINT_MAX){fprintf(stderr,"CONFIG: set JETSON_ORIN_ADS1299_CS_LINE in board_config.h before running.\n");return 0;}return 1;}

int main(void){
 if(!config_ready())return 2;
 const jetson_orin_ads1299_linux_config_t cfg={JETSON_ORIN_ADS1299_SPIDEV,JETSON_ORIN_ADS1299_GPIOCHIP,JETSON_ORIN_ADS1299_SPI_HZ,JETSON_ORIN_ADS1299_CS_LINE,JETSON_ORIN_ADS1299_RESET_LINE,JETSON_ORIN_ADS1299_PWDN_LINE,JETSON_ORIN_ADS1299_START_LINE,JETSON_ORIN_ADS1299_DRDY_LINE};
 jetson_orin_ads1299_linux_t linux_ctx;ads1299_port_t port;ads1299_t dev;ads1299_device_id_t id;
 int rc=jetson_orin_ads1299_linux_open(&linux_ctx,&cfg);if(rc){fprintf(stderr,"PORT: open failed (%d: %s). Check spidev/gpiochip permissions, device-tree exposure and line offsets.\n",rc,strerror(-rc));return 3;}
 rc=jetson_orin_ads1299_linux_bind(&linux_ctx,&port);if(rc){fprintf(stderr,"PORT: bind failed (%d).\n",rc);jetson_orin_ads1299_linux_close(&linux_ctx);return 4;}
 ads1299_status_t st=ads1299_init(&dev,&port);if(st!=ADS1299_OK){fprintf(stderr,"CORE: ads1299_init failed (%d).\n",(int)st);jetson_orin_ads1299_linux_close(&linux_ctx);return 5;}
 st=ads1299_read_device_id(&dev,&id);if(st!=ADS1299_OK){fprintf(stderr,"SPI/ID: probe failed (%d). Check wiring, CS and SPI device selection.\n",(int)st);jetson_orin_ads1299_linux_close(&linux_ctx);return 6;}
 printf("ADS1299 probe OK: raw_id=0x%02X family=%u channels=%u revision=%u\n",id.raw,id.is_ads1299_family,id.channel_count,id.revision);
 if(!id.is_ads1299_family){fprintf(stderr,"ID: response is not recognized as ADS1299 family.\n");jetson_orin_ads1299_linux_close(&linux_ctx);return 7;}
 jetson_orin_ads1299_linux_close(&linux_ctx);return 0;
}
