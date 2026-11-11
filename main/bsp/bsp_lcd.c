#include "bsp_lcd.h"
#include "lcd_i2c_drv.h"

#define I2C_PORT I2C_NUM_0
#define SDA_PIN  21
#define SCL_PIN  22
#define LCD_ADDR 0x27

void bsp_lcd_init(void) {
    lcd_i2c_drv_init(I2C_PORT, SDA_PIN, SCL_PIN, LCD_ADDR);
}

void bsp_lcd_show_sensor(float temp, float hum) {
    lcd_i2c_drv_show_sensor(I2C_PORT, LCD_ADDR, temp, hum);
}

void bsp_lcd_show_message(const char* msg) {
    lcd_i2c_drv_show_message(I2C_PORT, LCD_ADDR, msg);
}