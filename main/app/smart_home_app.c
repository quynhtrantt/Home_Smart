#include "smart_home_app.h"
#include "bsp_gpio.h"
#include "bsp_dht.h"
#include "bsp_lcd.h"
#include "bsp_uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdio.h>

#define TEMP_WARNING 35.0

static float cur_temp = 0.0, cur_hum = 0.0;
static char pc_msg[17] = "No MSG"; 

static void task_sensor(void *pvParam) {
    while (1) {
        if (bsp_dht_read(&cur_temp, &cur_hum)) {
            if (cur_temp > TEMP_WARNING) {
                bsp_gpio_buzzer(true);
                
                char warn[64];
                snprintf(warn, sizeof(warn), "WARNING: High Temp! %.1fC", cur_temp);
                bsp_uart_send(warn);
            } else {
                bsp_gpio_buzzer(false);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

static void task_lcd(void *pvParam) {
    while (1) {
        bsp_lcd_show_sensor(cur_temp, cur_hum);
        bsp_lcd_show_message(pc_msg);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

static void task_comm(void *pvParam) {
    char rx_buf[128];
    while (1) {
        int len = bsp_uart_read(rx_buf, sizeof(rx_buf));
        if (len > 0) {
            char *nl = strpbrk(rx_buf, "\r\n");
            if (nl) *nl = 0;

            if (strcmp(rx_buf, "L1_ON") == 0)        bsp_gpio_led1(true);
            else if (strcmp(rx_buf, "L1_OFF") == 0)  bsp_gpio_led1(false);
            else if (strcmp(rx_buf, "L2_ON") == 0)   bsp_gpio_led2(true);
            else if (strcmp(rx_buf, "L2_OFF") == 0)  bsp_gpio_led2(false);
            else if (strcmp(rx_buf, "FAN_ON") == 0)  bsp_gpio_fan(true);
            else if (strcmp(rx_buf, "FAN_OFF") == 0) bsp_gpio_fan(false);
            else if (strncmp(rx_buf, "MSG:", 4) == 0) {
                strncpy(pc_msg, rx_buf + 4, 16);
                pc_msg[16] = '\0';
                
                char ack[32];
                snprintf(ack, sizeof(ack), "ACK: %s", pc_msg);
                bsp_uart_send(ack);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(50)); 
    }
}

void smart_home_app_init(void) {
    xTaskCreate(task_sensor, "sensor", 2048, NULL, 5, NULL);
    xTaskCreate(task_lcd,    "lcd",    2048, NULL, 5, NULL);
    xTaskCreate(task_comm,   "comm",   2048, NULL, 6, NULL);
}