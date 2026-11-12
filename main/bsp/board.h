#pragma once
#include "driver/gpio.h"
#include "driver/i2c.h"

/* ESP32-S3 DevKitC-1 / WROOM. Match these GPIOs to your actual board.
 * Keep GPIO19/20 free for USB; avoid flash/PSRAM and boot-strapping pins. */
#define PIN_LED1             GPIO_NUM_16
#define PIN_LED2             GPIO_NUM_17
#define PIN_FAN              GPIO_NUM_18
#define PIN_BUZZER           GPIO_NUM_21
#define PIN_DHT11            GPIO_NUM_4
#define PIN_BUTTON_LED1      GPIO_NUM_5
#define PIN_BUTTON_LED2      GPIO_NUM_6
#define PIN_BUTTON_FAN       GPIO_NUM_7
#define PIN_SMOKE            GPIO_NUM_8

/* Buttons connect GPIO to GND. Smoke input must be 3.3 V compatible. */
#define BUTTON_ACTIVE_LEVEL  0
#define SMOKE_ACTIVE_LEVEL   0
#define LED_ACTIVE_LEVEL     1
#define FAN_ACTIVE_LEVEL     1
#define BUZZER_ACTIVE_LEVEL  1 /* Active buzzer, with a driver as needed. */

#define I2C_PORT             I2C_NUM_0
#define PIN_I2C_SDA          GPIO_NUM_1
#define PIN_I2C_SCL          GPIO_NUM_2
#define LCD_I2C_ADDRESS      0x27 /* Some backpacks use 0x3F. */
#define LCD_COLUMNS         16
#define UART_BAUDRATE        115200

#define SENSOR_PERIOD_MS    2000
#define SENSOR_STALE_MS     6000
#define LCD_REFRESH_MS      250
#define BUTTON_DEBOUNCE_MS  30
#define SMOKE_DEBOUNCE_MS   30
#define TEMP_ALARM_C        35.0f
#define TEMP_ALARM_CLEAR_C  33.0f

void board_init(void);
