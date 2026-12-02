#include "app_uart.h"
#include "app_main.h"
#include "app_config.h"
#include "bsp_uart.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <string.h>

static char command[32];
static size_t used;
static bool overflow;

static bool app_uart_handle_command(const char *text)
{
    if (strcmp(text, "L1_ON") == 0) app_set_light1(true);
    else if (strcmp(text, "L1_OFF") == 0) app_set_light1(false);
    else if (strcmp(text, "L2_ON") == 0) app_set_light2(true);
    else if (strcmp(text, "L2_OFF") == 0) app_set_light2(false);
    else if (strcmp(text, "FAN_ON") == 0) app_set_fan(true);
    else if (strcmp(text, "FAN_OFF") == 0) app_set_fan(false);
    else if (strcmp(text, "STATUS") != 0) {
        bsp_uart_send_line("ERR: Unknown command");
        return false;
    }
    return true;
}

static bool app_uart_process_commands(void)
{
    char rx[64];
    int count = bsp_uart_read_bytes(rx, sizeof(rx));
    bool reply = false;
    for (int i = 0; i < count; ++i) {
        char c = rx[i];
        if (c == '\r' || c == '\n') {
            if (overflow) bsp_uart_send_line("ERR: Command too long");
            else if (used) {
                command[used] = '\0';
                reply |= app_uart_handle_command(command);
            }
            used = 0;
            overflow = false;
        } else if (!overflow) {
            if (used < sizeof(command) - 1) command[used++] = c;
            else overflow = true;
        }
    }
    return reply;
}

static void app_uart_send_state(void)
{
    app_state_t sample = app_get_state();
    char message[160];
    char gas_text[12];
    int64_t now = esp_timer_get_time();
    if (app_is_gas_data_fresh(&sample, now)) {
        snprintf(gas_text, sizeof(gas_text), "%d", sample.gas_adc);
    } else {
        strcpy(gas_text, "ERR");
    }
    if (app_is_data_fresh(&sample, now)) {
        snprintf(message, sizeof(message),
                 "T:%.1fC H:%.1f%% GAS:%s TH:%d L1:%d L2:%d FAN:%d ALM:%d HOT:%d",
                 sample.temperature, sample.humidity, gas_text, GAS_ALARM_THRESHOLD,
                 sample.led1, sample.led2, sample.fan, sample.gas, sample.hot);
    } else {
        snprintf(message, sizeof(message),
                 "SENSOR_ERROR GAS:%s TH:%d L1:%d L2:%d FAN:%d ALM:%d HOT:%d",
                 gas_text, GAS_ALARM_THRESHOLD,
                 sample.led1, sample.led2, sample.fan, sample.gas, sample.hot);
    }
    bsp_uart_send_line(message);
}

/* Task UART: nhan lenh, cap nhat yeu cau va gui trang thai. */
static void task_uart(void *arg)
{
    (void)arg;
    app_state_t previous = app_get_state();
    while (1) {
        bool reply = app_uart_process_commands();
        app_state_t current = app_get_state();
        bool changed = current.led1 != previous.led1 ||
                       current.led2 != previous.led2 ||
                       current.fan != previous.fan ||
                       current.gas != previous.gas ||
                       current.hot != previous.hot ||
                       current.gas_valid != previous.gas_valid;
        if (reply || changed) {
            app_uart_send_state();
        }
        previous = current;
        vTaskDelay(pdMS_TO_TICKS(UART_TASK_PERIOD_MS));
    }
}

void app_uart_init(void)
{
    bsp_uart_init();
    used = 0;
    overflow = false;
}

void app_uart_start_task(void)
{
    BaseType_t result = xTaskCreate(task_uart, "uart", 4096, NULL, 4, NULL);
    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
