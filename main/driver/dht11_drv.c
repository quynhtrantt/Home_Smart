#include "dht11_drv.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stddef.h>

static portMUX_TYPE dht_mux = portMUX_INITIALIZER_UNLOCKED;

/* Wait until a level ends and measure its duration in real microseconds. */
static int pulse_length(uint8_t pin, int level, int timeout_us)
{
    int64_t start = esp_timer_get_time();
    while (gpio_get_level((gpio_num_t)pin) == level) {
        if (esp_timer_get_time() - start >= timeout_us) return -1;
    }
    return (int)(esp_timer_get_time() - start);
}

bool dht11_drv_read(uint8_t pin, float *temp, float *hum)
{
    if (temp == NULL || hum == NULL) return false;
    uint8_t data[5] = {0};
    /* The pin is open drain: writing 1 releases it to the pull-up. */
    if (gpio_set_level((gpio_num_t)pin, 0) != ESP_OK) return false;
    vTaskDelay(pdMS_TO_TICKS(20) + 1);

    bool ok = false;
    /* Protect only the short response/data phase, never the 20 ms start. */
    portENTER_CRITICAL(&dht_mux);
    gpio_set_level((gpio_num_t)pin, 1);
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
