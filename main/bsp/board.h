#pragma once
#include "driver/gpio.h"
#include "driver/i2c.h"

#define PIN_LED1             GPIO_NUM_32
#define PIN_LED2             GPIO_NUM_33
#define PIN_FAN              GPIO_NUM_17
#define PIN_BUZZER           GPIO_NUM_2
#define PIN_DHT11            GPIO_NUM_4

/* WT32-ETH01 V1.4: mỗi nút cần điện trở 10k kéo lên 3V3, nhấn nối GND.
 * GPIO35/36/39 chỉ hỗ trợ đầu vào, không có điện trở kéo bên trong. */
#define PIN_BUTTON_LED1      GPIO_NUM_35
#define PIN_BUTTON_LED2      GPIO_NUM_36
#define PIN_BUTTON_FAN       GPIO_NUM_39
#define PIN_SMOKE            GPIO_NUM_5

#define BUTTON_ACTIVE_LEVEL  0
#define SMOKE_ACTIVE_LEVEL   0
#define LED_ACTIVE_LEVEL     1
#define FAN_ACTIVE_LEVEL     1
#define BUZZER_ACTIVE_LEVEL  1

#define I2C_PORT             I2C_NUM_0
#define PIN_I2C_SDA          GPIO_NUM_14
#define PIN_I2C_SCL          GPIO_NUM_15
#define LCD_I2C_ADDRESS      0x27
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
