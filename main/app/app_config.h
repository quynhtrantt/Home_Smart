#pragma once

#define DHT_STARTUP_DELAY_MS 1500
#define SENSOR_PERIOD_MS    2000
#define SENSOR_STALE_MS     6000

#define GAS_TASK_PERIOD_MS     20
#define BUTTON_TASK_PERIOD_MS  20
#define CONTROL_TASK_PERIOD_MS 20
#define UART_TASK_PERIOD_MS    20
#define LCD_REFRESH_MS         250
#define LCD_RETRY_MS           5000

#define BUTTON_DEBOUNCE_MS  30
#define TEMP_ALARM_C        40.0f
#define TEMP_ALARM_CLEAR_C  40.0f


/* Nguong ADC tam; can chinh theo MQ-2 va mach chia ap thuc te. */
#define GAS_ADC_MAX             4095
#define GAS_ALARM_THRESHOLD     3500
#define GAS_HYSTERESIS_PERCENT  10
#define GAS_STALE_MS            1000
