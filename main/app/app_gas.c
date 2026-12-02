#include "app_gas.h"
#include "app_main.h"
#include "app_config.h"
#include "bsp_gas.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* Task gas: doc AO, so sanh nguong ADC va giu canh bao khi doc loi. */
static void task_gas(void *arg)
{
    (void)arg;
    bool alarm = app_get_state().gas;
    const int clear_threshold = GAS_ALARM_THRESHOLD -
        GAS_ALARM_THRESHOLD * GAS_HYSTERESIS_PERCENT / 100;

    while (1) {
        int raw_value = 0;
        bool valid = bsp_gas_read_adc(&raw_value);
        valid = valid && raw_value >= 0 && raw_value <= GAS_ADC_MAX;

        if (valid) {
            if (raw_value > GAS_ALARM_THRESHOLD) alarm = true;
            else if (raw_value < clear_threshold) alarm = false;
        }
        app_update_gas_data(valid, raw_value, alarm, esp_timer_get_time());
        vTaskDelay(pdMS_TO_TICKS(GAS_TASK_PERIOD_MS));
    }
}

void app_gas_init(void)
{
    bsp_gas_init();
}

void app_gas_start_task(void)
{
    BaseType_t result = xTaskCreate(task_gas, "gas", 2048, NULL, 5, NULL);
    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
