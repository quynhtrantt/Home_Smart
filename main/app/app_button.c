#include "app_button.h"
#include "app_main.h"
#include "app_config.h"
#include "app_debounce.h"
#include "bsp_gpio.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static app_debounce_t buttons[3];

static void app_button_process_inputs(int64_t now_us)
{
    if (app_debounce_update(&buttons[0], bsp_gpio_is_light1_button_pressed(),
                            now_us, BUTTON_DEBOUNCE_MS) && buttons[0].stable) {
        app_toggle_light1();
    }
    if (app_debounce_update(&buttons[1], bsp_gpio_is_light2_button_pressed(),
                            now_us, BUTTON_DEBOUNCE_MS) && buttons[1].stable) {
        app_toggle_light2();
    }
    if (app_debounce_update(&buttons[2], bsp_gpio_is_fan_button_pressed(),
                            now_us, BUTTON_DEBOUNCE_MS) && buttons[2].stable) {
        app_toggle_fan();
    }
}

/* Task nut nhan: chong doi, moi lan nhan chi dao trang thai mot lan. */
static void task_button(void *arg)
{
    (void)arg;
    while (1) {
        app_button_process_inputs(esp_timer_get_time());
        vTaskDelay(pdMS_TO_TICKS(BUTTON_TASK_PERIOD_MS));
    }
}

void app_button_init(void)
{
    memset(buttons, 0, sizeof(buttons));
}

void app_button_start_task(void)
{
    BaseType_t result = xTaskCreate(task_button, "button", 2048, NULL, 4, NULL);
    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
