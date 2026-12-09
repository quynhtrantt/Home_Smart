#pragma once
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/uart.h"

/* LCD1602 I2C: U6 chan 3 SDA, chan 4 SCL; tin hieu qua Q2/Q3. */
#define I2C_PORT             I2C_NUM_0
#define PIN_I2C_SDA          GPIO_NUM_32
#define PIN_I2C_SCL          GPIO_NUM_33
#define LCD_I2C_ADDRESS      0x27

/* DHT11: P2 chan 3 DATA, chan 4 3V3, chan 1 GND; chan 2 bo trong. */
#define PIN_DHT11            GPIO_NUM_4

/* MQ-2: P4 chan 2 DO, chan 1 AO; ca hai tin hieu deu qua chia ap. */
#define PIN_GAS_DO           GPIO_NUM_39
#define PIN_GAS_AO           GPIO_NUM_36
#define GAS_ACTIVE_LEVEL     0

/* Coi: P3 chan 1 dieu khien qua Q4, chan 3 la nguon 5V. */
#define PIN_BUZZER           GPIO_NUM_17
#define BUZZER_ACTIVE_LEVEL  1  /* Active-high: 1 bat coi, 0 tat coi. */

/* J3: IO14 chi doc trang thai nguon quat, khong dieu khien quat. */
#define PIN_FAN_READ         GPIO_NUM_14
#define FAN_READ_ACTIVE_LEVEL 1

/* Chua co chan cho cac ngoai vi nay trong so do duoc cung cap. */
#define PIN_LED1             GPIO_NUM_NC
#define PIN_LED2             GPIO_NUM_NC
#define PIN_FAN              GPIO_NUM_NC
#define PIN_BUTTON_LED1      GPIO_NUM_NC
#define PIN_BUTTON_LED2      GPIO_NUM_NC
#define PIN_BUTTON_FAN       GPIO_NUM_NC

#define BUTTON_ACTIVE_LEVEL  0
#define LED_ACTIVE_LEVEL     1
#define FAN_ACTIVE_LEVEL     1

#define UART_PORT            UART_NUM_0
#define UART_BAUDRATE        115200
