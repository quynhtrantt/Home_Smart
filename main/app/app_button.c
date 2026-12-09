#include "app_button.h"
#include "app_main.h"
#include "app_config.h"
#include "bsp_gpio.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

/* Trang thai loc doi chi duoc su dung trong task nut nhan. */
typedef struct {
    bool raw;
    bool stable;
    int64_t changed_us;
} button_state_t;

static button_state_t buttons[3];

static bool app_button_update_state(button_state_t *input, bool raw, int64_t now_us)
{
    if (raw != input->raw) {
        input->raw = raw;
        input->changed_us = now_us;
    }
    if (raw != input->stable &&
        now_us - input->changed_us >= (int64_t)BUTTON_DEBOUNCE_MS * 1000) {
        input->stable = raw;
        return true;
    }
    return false;
}

static void app_button_process_inputs(int64_t now_us)
{
    if (app_button_update_state(&buttons[0], bsp_gpio_is_light1_button_pressed(),
                                now_us) && buttons[0].stable) {
        app_toggle_light1();
    }
    if (app_button_update_state(&buttons[1], bsp_gpio_is_light2_button_pressed(),
                                now_us) && buttons[1].stable) {
        app_toggle_light2();
    }
    if (app_button_update_state(&buttons[2], bsp_gpio_is_fan_button_pressed(),
                                now_us) && buttons[2].stable) {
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
