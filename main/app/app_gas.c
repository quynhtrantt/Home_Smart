#include "app_gas.h"
#include "app_main.h"
#include "app_config.h"
#include "app_debounce.h"
#include "bsp_gas.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static app_debounce_t gas_input;

/* Task gas: doc chan DO, loc tin hieu va cap nhat canh bao. */
static void task_gas(void *arg)
{
    (void)arg;
    while (1) {
        bool detected = bsp_gas_is_alarm_active();
        app_debounce_update(&gas_input, detected, esp_timer_get_time(), SMOKE_DEBOUNCE_MS);
        app_set_gas_alarm(gas_input.stable);
        vTaskDelay(pdMS_TO_TICKS(GAS_TASK_PERIOD_MS));
    }
}

void app_gas_init(void)
{
    bsp_gas_init();
    memset(&gas_input, 0, sizeof(gas_input));
}

void app_gas_start_task(void)
{
    BaseType_t result = xTaskCreate(task_gas, "gas", 2048, NULL, 5, NULL);
    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
