#include "app_lcd.h"
#include "app_main.h"
#include "app_config.h"
#include "bsp_lcd.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Task LCD: lay trang thai chung va cap nhat hai dong hien thi. */
static void task_lcd(void *arg)
{
    (void)arg;
    char previous1[LCD_COLUMNS + 1] = "";
    char previous2[LCD_COLUMNS + 1] = "";
    bool redraw = true;
    while (1) {
        esp_err_t err = bsp_lcd_init();
        if (err != ESP_OK) {
            ESP_LOGW("lcd", "LCD retry: %s", esp_err_to_name(err));
            vTaskDelay(pdMS_TO_TICKS(LCD_RETRY_MS));
            continue;
        }
        app_state_t sample = app_get_state();
        char line1[LCD_COLUMNS + 1];
        char line2[LCD_COLUMNS + 1];
        const char *alarm = sample.gas ? "GAS/SMK" : (sample.hot ? "HOT!" : "OK");
        if (app_is_data_fresh(&sample, esp_timer_get_time())) {
            snprintf(line1, sizeof(line1), "T:%.1fC %s", sample.temperature, alarm);
        } else {
            snprintf(line1, sizeof(line1), "T:ERR %s", alarm);
        }
        snprintf(line2, sizeof(line2), "L1:%d L2:%d F:%d",
                 sample.led1, sample.led2, sample.fan);
        if (redraw || strcmp(previous1, line1) != 0 || strcmp(previous2, line2) != 0) {
            err = bsp_lcd_display_lines(line1, line2);
            if (err == ESP_OK) {
                strcpy(previous1, line1);
                strcpy(previous2, line2);
                redraw = false;
            } else {
                redraw = true;
                ESP_LOGW("lcd", "LCD write failed: %s", esp_err_to_name(err));
                vTaskDelay(pdMS_TO_TICKS(LCD_RETRY_MS));
            }
        }
        vTaskDelay(pdMS_TO_TICKS(LCD_REFRESH_MS));
    }
}

void app_lcd_init(void)
{
    esp_err_t err = bsp_lcd_init();
    if (err != ESP_OK) {
        ESP_LOGW("lcd", "LCD unavailable: %s", esp_err_to_name(err));
    }
}

void app_lcd_start_task(void)
{
    BaseType_t result = xTaskCreate(task_lcd, "lcd", 3072, NULL, 3, NULL);
    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
