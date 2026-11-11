#include "driver_lcd.h"
#include "driver/i2c.h"
#include "rom/ets_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <string.h>

#define I2C_NUM I2C_NUM_0
#define LCD_ADDR 0x27

#define LCD_EN 0x04 
#define LCD_RS 0x01 
#define LCD_BL 0x08 

static esp_err_t i2c_write_byte(uint8_t data) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (LCD_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, data | LCD_BL, true);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(I2C_NUM, cmd, pdMS_TO_TICKS(10));
    i2c_cmd_link_delete(cmd);
    return ret;
}

static void lcd_pulse(uint8_t data) {
    i2c_write_byte(data | LCD_EN);
    ets_delay_us(1);
    i2c_write_byte(data & ~LCD_EN);
    ets_delay_us(50);
}

static void lcd_send(uint8_t data, uint8_t mode) {
    lcd_pulse((data & 0xF0) | mode);
    lcd_pulse(((data << 4) & 0xF0) | mode);
}

static void lcd_print(const char* str) {
    while(*str) {
        lcd_send((uint8_t)(*str++), LCD_RS);
    }
}

void driver_lcd_init(void) {
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = 21, 
        .scl_io_num = 22,
        .sda_pullup_en = 1, 
        .scl_pullup_en = 1,
        .master.clk_speed = 100000,
    };
    i2c_param_config(I2C_NUM, &conf);
    i2c_driver_install(I2C_NUM, conf.mode, 0, 0, 0);
    
    vTaskDelay(pdMS_TO_TICKS(50));
    
    lcd_pulse(0x30); vTaskDelay(pdMS_TO_TICKS(5));
    lcd_pulse(0x30); ets_delay_us(150);
    lcd_pulse(0x30); ets_delay_us(150);
    lcd_pulse(0x20); ets_delay_us(150); 

    lcd_send(0x28, 0); 
    lcd_send(0x0C, 0); 
    lcd_send(0x06, 0); 
    lcd_send(0x01, 0); 
    vTaskDelay(pdMS_TO_TICKS(2));
}

void driver_lcd_show_sensor(float temp, float hum) {
    char buf[17];
    snprintf(buf, sizeof(buf), "T:%.1fC H:%.1f%%", temp, hum);
    for(int i = strlen(buf); i < 16; i++) buf[i] = ' ';
    buf[16] = '\0';
    
    lcd_send(0x80, 0); 
    lcd_print(buf);
}

void driver_lcd_show_message(const char* msg) {
    char buf[17];
    snprintf(buf, sizeof(buf), "%-16s", msg); 
    buf[16] = '\0';
    
    lcd_send(0xC0, 0); 
    lcd_print(buf);
}