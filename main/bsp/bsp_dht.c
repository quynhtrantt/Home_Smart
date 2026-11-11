#include "bsp_dht.h"
#include "dht11_drv.h" 
#include "gpio_drv.h"
void bsp_dht_init(void) {
    gpio_drv_init_mask((1ULL << PIN_DHT), GPIO_MODE_INPUT);
}

bool bsp_dht_read(float *temp, float *hum) {
    return dht11_drv_read(PIN_DHT, temp, hum);
}