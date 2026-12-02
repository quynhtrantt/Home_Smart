#pragma once
#include <stdint.h>
#include "esp_err.h"

esp_err_t mq2_drv_init(uint8_t analog_pin);
esp_err_t mq2_drv_read_adc(int *raw_value);
