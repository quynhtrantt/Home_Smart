#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

esp_err_t dht11_drv_init(uint8_t pin);
bool dht11_drv_read_data(uint8_t pin, float *temp, float *hum);
