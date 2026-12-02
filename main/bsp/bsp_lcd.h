#pragma once
#include "esp_err.h"

#define LCD_COLUMNS 16

esp_err_t bsp_lcd_init(void);
esp_err_t bsp_lcd_display_lines(const char *line1, const char *line2);
