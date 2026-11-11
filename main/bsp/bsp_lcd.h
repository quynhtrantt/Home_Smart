#pragma once
#include "esp_err.h"

esp_err_t bsp_lcd_init(void);
esp_err_t bsp_lcd_show_lines(const char *line1, const char *line2);
