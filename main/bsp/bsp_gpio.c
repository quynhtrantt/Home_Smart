#include "bsp_gpio.h"
#include "board.h"
#include "gpio_drv.h"

void bsp_gpio_init(void)
{
    /* Preload inactive levels before enabling the output drivers. */
    bsp_gpio_led1(false);
    bsp_gpio_led2(false);
    bsp_gpio_fan(false);
    bsp_gpio_buzzer(false);
    const uint64_t outputs = (1ULL << PIN_LED1) | (1ULL << PIN_LED2) |
                             (1ULL << PIN_FAN) | (1ULL << PIN_BUZZER);
    ESP_ERROR_CHECK(gpio_drv_init_mask(outputs, GPIO_MODE_OUTPUT));

    gpio_config_t inputs = {
        .pin_bit_mask = (1ULL << PIN_BUTTON_LED1) | (1ULL << PIN_BUTTON_LED2) |
                        (1ULL << PIN_BUTTON_FAN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = BUTTON_ACTIVE_LEVEL == 0 ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
        .pull_down_en = BUTTON_ACTIVE_LEVEL == 1 ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&inputs));
    inputs.pin_bit_mask = 1ULL << PIN_SMOKE;
    inputs.pull_up_en = SMOKE_ACTIVE_LEVEL == 0 ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE;
    inputs.pull_down_en = SMOKE_ACTIVE_LEVEL == 1 ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&inputs));
}

void bsp_gpio_led1(bool on)
{ gpio_drv_set_level(PIN_LED1, on ? LED_ACTIVE_LEVEL : !LED_ACTIVE_LEVEL); }
void bsp_gpio_led2(bool on)
{ gpio_drv_set_level(PIN_LED2, on ? LED_ACTIVE_LEVEL : !LED_ACTIVE_LEVEL); }
void bsp_gpio_fan(bool on)
{ gpio_drv_set_level(PIN_FAN, on ? FAN_ACTIVE_LEVEL : !FAN_ACTIVE_LEVEL); }
void bsp_gpio_buzzer(bool on)
{ gpio_drv_set_level(PIN_BUZZER, on ? BUZZER_ACTIVE_LEVEL : !BUZZER_ACTIVE_LEVEL); }
bool bsp_gpio_button_led1(void)
{ return gpio_drv_get_level(PIN_BUTTON_LED1) == BUTTON_ACTIVE_LEVEL; }
bool bsp_gpio_button_led2(void)
{ return gpio_drv_get_level(PIN_BUTTON_LED2) == BUTTON_ACTIVE_LEVEL; }
bool bsp_gpio_button_fan(void)
{ return gpio_drv_get_level(PIN_BUTTON_FAN) == BUTTON_ACTIVE_LEVEL; }
bool bsp_gpio_smoke(void)
{ return gpio_drv_get_level(PIN_SMOKE) == SMOKE_ACTIVE_LEVEL; }
