#pragma once
#include <stdint.h>
#include "driver/gpio.h"

esp_err_t gpio_drv_configure(const gpio_config_t *config);
esp_err_t gpio_drv_configure_mask(uint64_t pin_bit_mask, gpio_mode_t mode);
esp_err_t gpio_drv_set_level(uint8_t pin, uint8_t level);
int gpio_drv_get_level(uint8_t pin);
