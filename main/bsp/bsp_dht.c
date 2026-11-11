#include "bsp_dht.h"
#include "board.h"
#include "dht11_drv.h"

void bsp_dht_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << PIN_DHT11,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_set_level(PIN_DHT11, 1));
    ESP_ERROR_CHECK(gpio_config(&cfg));
}

bool bsp_dht_read(float *temp, float *hum)
{
    return dht11_drv_read(PIN_DHT11, temp, hum);
}
