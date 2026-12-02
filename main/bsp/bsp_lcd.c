#include "bsp_lcd.h"
#include "board.h"
#include "lcd_i2c_drv.h"
#include <stdbool.h>

static bool ready;

esp_err_t bsp_lcd_init(void)
{
    if (ready) return ESP_OK;
    esp_err_t err = lcd_i2c_drv_init(I2C_PORT, PIN_I2C_SDA, PIN_I2C_SCL, LCD_I2C_ADDRESS);
    ready = err == ESP_OK;
    return err;
}

esp_err_t bsp_lcd_display_lines(const char *line1, const char *line2)
{
    if (!ready) return ESP_ERR_INVALID_STATE;
    esp_err_t err = lcd_i2c_drv_write_lines(I2C_PORT, LCD_I2C_ADDRESS, line1, line2);
    if (err != ESP_OK) ready = false;
    return err;
}
