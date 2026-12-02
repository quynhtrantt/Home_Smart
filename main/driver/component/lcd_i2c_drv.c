#include "lcd_i2c_drv.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdbool.h>

#define LCD_EN 0x04
#define LCD_RS 0x01
#define LCD_BL 0x08
#define LCD_WIDTH 16

static bool bus_installed;

static esp_err_t write_byte(i2c_port_t port, uint8_t address, uint8_t data)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    if (cmd == NULL) return ESP_ERR_NO_MEM;
    esp_err_t err = i2c_master_start(cmd);
    if (err == ESP_OK) err = i2c_master_write_byte(cmd, address << 1, true);
    if (err == ESP_OK) err = i2c_master_write_byte(cmd, data | LCD_BL, true);
    if (err == ESP_OK) err = i2c_master_stop(cmd);
    if (err == ESP_OK) err = i2c_master_cmd_begin(port, cmd, pdMS_TO_TICKS(20) + 1);
    i2c_cmd_link_delete(cmd);
    return err;
}

static esp_err_t pulse(i2c_port_t port, uint8_t address, uint8_t data)
{
    esp_err_t err = write_byte(port, address, data & ~LCD_EN);
    if (err != ESP_OK) return err;
    err = write_byte(port, address, data | LCD_EN);
    if (err != ESP_OK) return err;
    esp_rom_delay_us(1);
    err = write_byte(port, address, data & ~LCD_EN);
    esp_rom_delay_us(50);
    return err;
}

static esp_err_t send_byte(i2c_port_t port, uint8_t address, uint8_t data, uint8_t mode)
{
    esp_err_t err = pulse(port, address, (data & 0xf0) | mode);
    if (err != ESP_OK) return err;
    return pulse(port, address, ((data << 4) & 0xf0) | mode);
}

esp_err_t lcd_i2c_drv_init(i2c_port_t port, uint8_t sda, uint8_t scl, uint8_t address)
{
    if (!bus_installed) {
        i2c_config_t cfg = {
            .mode = I2C_MODE_MASTER,
            .sda_io_num = sda,
            .scl_io_num = scl,
            .sda_pullup_en = GPIO_PULLUP_ENABLE,
            .scl_pullup_en = GPIO_PULLUP_ENABLE,
            .master.clk_speed = 100000,
        };
        esp_err_t err = i2c_param_config(port, &cfg);
        if (err != ESP_OK) return err;
        err = i2c_driver_install(port, cfg.mode, 0, 0, 0);
        if (err != ESP_OK) return err;
        bus_installed = true;
    }
    vTaskDelay(pdMS_TO_TICKS(50) + 1);
    const uint8_t reset[] = {0x30, 0x30, 0x30, 0x20};
    for (unsigned i = 0; i < sizeof(reset); ++i) {
        esp_err_t err = pulse(port, address, reset[i]);
        if (err != ESP_OK) return err;
        if (i == 0) vTaskDelay(pdMS_TO_TICKS(5) + 1);
        else esp_rom_delay_us(150);
    }
    const uint8_t commands[] = {0x28, 0x0c, 0x06, 0x01};
    for (unsigned i = 0; i < sizeof(commands); ++i) {
        esp_err_t err = send_byte(port, address, commands[i], 0);
        if (err != ESP_OK) return err;
    }
    vTaskDelay(pdMS_TO_TICKS(3) + 1);
    return ESP_OK;
}

static esp_err_t write_line(i2c_port_t port, uint8_t address, uint8_t position,
                            const char *text)
{
    esp_err_t err = send_byte(port, address, position, 0);
    if (err != ESP_OK) return err;
    size_t len = strlen(text);
    for (unsigned i = 0; i < LCD_WIDTH; ++i) {
        err = send_byte(port, address, i < len ? (uint8_t)text[i] : ' ', LCD_RS);
        if (err != ESP_OK) return err;
    }
    return ESP_OK;
}

esp_err_t lcd_i2c_drv_write_lines(i2c_port_t port, uint8_t address,
                               const char *line1, const char *line2)
{
    if (line1 == NULL || line2 == NULL) return ESP_ERR_INVALID_ARG;
    esp_err_t err = write_line(port, address, 0x80, line1);
    if (err != ESP_OK) return err;
    return write_line(port, address, 0xc0, line2);
}
