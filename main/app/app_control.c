#include "app_control.h"
#include "app_main.h"
#include "app_config.h"
#include "bsp_gpio.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* Task dieu khien: ghi GPIO cho den, quat va coi. */
static void task_control(void *arg)
{
    (void)arg;
    while (1) {
        app_state_t sample = app_get_state();

        /* Chi xoa canh bao nong khi doc duoc nhiet do thap hon nguong tat. */
        bool hot = sample.hot;
        if (app_is_data_fresh(&sample, esp_timer_get_time())) {
            if (sample.temperature >= TEMP_ALARM_C) hot = true;
            else if (sample.temperature <= TEMP_ALARM_CLEAR_C) hot = false;
        }
        app_set_heat_alarm(hot);

        /* Chi task nay duoc phep dieu khien cac ngo ra. */
        bsp_gpio_set_light1(sample.led1);
        bsp_gpio_set_light2(sample.led2);
        bsp_gpio_set_fan(sample.fan);
        bsp_gpio_set_buzzer(sample.gas || hot);

        vTaskDelay(pdMS_TO_TICKS(CONTROL_TASK_PERIOD_MS));
    }
}

void app_control_init(void)
{
    bsp_gpio_init();
}

void app_control_start_task(void)
{
    BaseType_t result = xTaskCreate(task_control, "control", 4096, NULL, 5, NULL);
    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
