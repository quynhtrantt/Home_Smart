#include "bsp_gas.h"
#include "board.h"
#include "gpio_drv.h"

void bsp_gas_init(void)
{
    /* IO36/39 chi ho tro dau vao, khong co dien tro keo ben trong. */
    gpio_config_t config = {
        .pin_bit_mask = (1ULL << PIN_GAS_DO) | (1ULL << PIN_GAS_AO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_drv_configure(&config));
}

bool bsp_gas_is_alarm_active(void)
{
    return gpio_drv_get_level(PIN_GAS_DO) == GAS_ACTIVE_LEVEL;
}
