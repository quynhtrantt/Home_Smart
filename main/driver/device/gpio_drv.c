#include "gpio_drv.h"

esp_err_t gpio_drv_configure(const gpio_config_t *config)
{
    return gpio_config(config);
}

esp_err_t gpio_drv_configure_mask(uint64_t pin_bit_mask, gpio_mode_t mode)
{
    gpio_config_t config = {
        .pin_bit_mask = pin_bit_mask,
        .mode = mode,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    return gpio_drv_configure(&config);
}

esp_err_t gpio_drv_set_level(uint8_t pin, uint8_t level)
{
    return gpio_set_level((gpio_num_t)pin, level);
}

int gpio_drv_get_level(uint8_t pin)
{
    return gpio_get_level((gpio_num_t)pin);
}
