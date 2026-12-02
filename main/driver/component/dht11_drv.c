#include "dht11_drv.h"
#include "gpio_drv.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stddef.h>

static portMUX_TYPE dht_mux = portMUX_INITIALIZER_UNLOCKED;

static int pulse_length(uint8_t pin, int level, int timeout_us)
{
    int64_t start = esp_timer_get_time();
    while (gpio_drv_get_level(pin) == level) {
        if (esp_timer_get_time() - start >= timeout_us) return -1;
    }
    return (int)(esp_timer_get_time() - start);
}

esp_err_t dht11_drv_init(uint8_t pin)
{
    gpio_config_t config = {
        .pin_bit_mask = 1ULL << pin,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t err = gpio_drv_set_level(pin, 1);
    if (err != ESP_OK) return err;
    return gpio_drv_configure(&config);
}

bool dht11_drv_read_data(uint8_t pin, float *temp, float *hum)
{
    if (temp == NULL || hum == NULL) return false;
    uint8_t data[5] = {0};

    if (gpio_drv_set_level(pin, 0) != ESP_OK) return false;
    vTaskDelay(pdMS_TO_TICKS(20) + 1);

    bool ok = false;

    portENTER_CRITICAL(&dht_mux);
    if (gpio_drv_set_level(pin, 1) != ESP_OK) goto done;
    if (pulse_length(pin, 1, 120) < 0) goto done;
    if (pulse_length(pin, 0, 120) < 0) goto done;
    if (pulse_length(pin, 1, 120) < 0) goto done;
    for (int i = 0; i < 40; ++i) {
        if (pulse_length(pin, 0, 100) < 0) goto done;
        int high_us = pulse_length(pin, 1, 100);
        if (high_us < 0) goto done;
        data[i / 8] = (uint8_t)((data[i / 8] << 1) | (high_us > 40));
    }
    ok = true;
done:
    portEXIT_CRITICAL(&dht_mux);
    if (!ok || data[4] != (uint8_t)(data[0] + data[1] + data[2] + data[3])) {
        return false;
    }
    float humidity = data[0] + data[1] * 0.1f;
    float temperature = data[2] + (data[3] & 0x7f) * 0.1f;
    if (data[3] & 0x80) temperature = -temperature;
    if (humidity > 100.0f || temperature < -20.0f || temperature > 60.0f) return false;
    *hum = humidity;
    *temp = temperature;
    return true;
}
