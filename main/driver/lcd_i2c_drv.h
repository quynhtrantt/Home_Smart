#ifndef LCD_I2C_DRV_H
#define LCD_I2C_DRV_H

#include <stdint.h>
#include "driver/i2c.h"

void lcd_i2c_drv_init(i2c_port_t i2c_num, uint8_t sda_pin, uint8_t scl_pin, uint8_t lcd_addr);
void lcd_i2c_drv_show_sensor(i2c_port_t i2c_num, uint8_t lcd_addr, float temp, float hum);
void lcd_i2c_drv_show_message(i2c_port_t i2c_num, uint8_t lcd_addr, const char* msg);

#endif