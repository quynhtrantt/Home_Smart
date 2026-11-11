#ifndef GPIO_DRV_H
#define GPIO_DRV_H

#include <stdint.h>
#include <stdbool.h>
#include "driver/gpio.h"

esp_err_t gpio_drv_init_mask(uint64_t pin_bit_mask, gpio_mode_t mode);
void gpio_drv_set_level(uint8_t pin, uint8_t level);
int gpio_drv_get_level(uint8_t pin);

#endif