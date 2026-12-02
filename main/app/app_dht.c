#include "app_dht.h"
#include "app_main.h"
#include "app_config.h"
#include "bsp_dht.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* Task DHT: doc nhiet do/do am va cap nhat du lieu chung. */
static void task_dht(void *arg)
{
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(DHT_STARTUP_DELAY_MS));
    while (1) {
        float temperature = 0, humidity = 0;
        bool valid = bsp_dht_read_data(&temperature, &humidity);
        app_update_data(valid, temperature, humidity, esp_timer_get_time());
        vTaskDelay(pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}

void app_dht_init(void)
{
    bsp_dht_init();
}

void app_dht_start_task(void)
{
    BaseType_t result = xTaskCreate(task_dht, "dht", 3072, NULL, 4, NULL);
    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
