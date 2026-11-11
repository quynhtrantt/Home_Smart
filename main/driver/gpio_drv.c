#include "gpio_drv.h"
#include "board.h"
#include "driver/gpio.h"

esp_err_t gpio_drv_init(void)
{
    const uint64_t mask = (1ULL << PIN_LED1) | (1ULL << PIN_LED2) |
                          (1ULL << PIN_FAN) | (1ULL << PIN_BUZZER);
    gpio_config_t cfg = {
        .pin_bit_mask = mask,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    esp_err_t err = gpio_config(&cfg);
    if (err != ESP_OK) return err;
    gpio_drv_led1(false);
    gpio_drv_led2(false);
    gpio_drv_fan(false);
    gpio_drv_buzzer(false);
    return ESP_OK;
}
void gpio_drv_led1(bool on) { gpio_set_level(PIN_LED1, on ? 1 : 0); }
void gpio_drv_led2(bool on) { gpio_set_level(PIN_LED2, on ? 1 : 0); }
void gpio_drv_fan(bool on) { gpio_set_level(PIN_FAN, on ? 1 : 0); }
void gpio_drv_buzzer(bool on) { gpio_set_level(PIN_BUZZER, on ? 1 : 0); }
