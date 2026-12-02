#pragma once
#include <stdint.h>
#include "driver/i2c.h"

esp_err_t lcd_i2c_drv_init(i2c_port_t port, uint8_t sda, uint8_t scl, uint8_t address);
esp_err_t lcd_i2c_drv_write_lines(i2c_port_t port, uint8_t address,
                               const char *line1, const char *line2);
