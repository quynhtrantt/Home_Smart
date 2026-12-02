#include "bsp_dht.h"
#include "board.h"
#include "dht11_drv.h"

void bsp_dht_init(void)
{
    ESP_ERROR_CHECK(dht11_drv_init(PIN_DHT11));
}

bool bsp_dht_read_data(float *temp, float *hum)
{
    return dht11_drv_read_data(PIN_DHT11, temp, hum);
}
