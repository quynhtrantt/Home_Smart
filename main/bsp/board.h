#pragma once
#include "driver/gpio.h"
#include "driver/i2c.h"

// ESP32 DevKit V1 pin map. Adapt to your actual wiring.
#define PIN_LED1           GPIO_NUM_16
#define PIN_LED2           GPIO_NUM_17
#define PIN_FAN            GPIO_NUM_18  // External transistor/MOSFET/relay driver
#define PIN_BUZZER         GPIO_NUM_19  // Active buzzer
#define PIN_DHT11          GPIO_NUM_4

#define I2C_PORT           I2C_NUM_0
#define PIN_I2C_SDA        GPIO_NUM_21
#define PIN_I2C_SCL        GPIO_NUM_22
#define LCD_I2C_ADDRESS    0x27         // Try 0x3F if needed
#define LCD_COLUMNS       16

#define WIFI_SSID          "YOUR_WIFI_NAME"
#define WIFI_PASSWORD      "YOUR_WIFI_PASSWORD"
#define TCP_SERVER_PORT    3333

#define SENSOR_PERIOD_MS   2500
#define STATUS_PERIOD_MS   1000
#define LCD_PAGE_PERIOD_MS 5000
#define TEMP_ALARM_C       35.0f
#define HUMIDITY_ALARM_PCT 80.0f
#define AUTO_FAN_ENABLED   1
