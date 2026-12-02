#include "bsp_gas.h"
#include "board.h"
#include "gpio_drv.h"
#include "mq2_drv.h"

void bsp_gas_init(void)
{
    /* DO o IO39 chi la dau vao; AO do driver ADC quan ly. */
    gpio_config_t config = {
        .pin_bit_mask = 1ULL << PIN_GAS_DO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_drv_configure(&config));
    ESP_ERROR_CHECK(mq2_drv_init(PIN_GAS_AO));
}

bool bsp_gas_read_adc(int *raw_value)
{
    return mq2_drv_read_adc(raw_value) == ESP_OK;
}

bool bsp_gas_is_alarm_active(void)
{
    return gpio_drv_get_level(PIN_GAS_DO) == GAS_ACTIVE_LEVEL;
}
