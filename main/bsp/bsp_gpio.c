#include "bsp_gpio.h"
#include "board.h"
#include "gpio_drv.h"

static uint64_t pin_mask(gpio_num_t pin)
{
    return pin == GPIO_NUM_NC ? 0 : (1ULL << pin);
}

static void set_output(gpio_num_t pin, bool on, int active_level)
{
    if (pin != GPIO_NUM_NC) {
        ESP_ERROR_CHECK(gpio_drv_set_level(pin, on ? active_level : !active_level));
    }
}

static bool button_pressed(gpio_num_t pin)
{
    return pin != GPIO_NUM_NC &&
           gpio_drv_get_level(pin) == BUTTON_ACTIVE_LEVEL;
}

void bsp_gpio_init(void)
{
    bsp_gpio_set_light1(false);
    bsp_gpio_set_light2(false);
    bsp_gpio_set_fan(false);
    bsp_gpio_set_buzzer(false);

    uint64_t outputs = pin_mask(PIN_LED1) | pin_mask(PIN_LED2) |
                       pin_mask(PIN_FAN) | pin_mask(PIN_BUZZER);
    if (outputs != 0) {
        ESP_ERROR_CHECK(gpio_drv_configure_mask(outputs, GPIO_MODE_OUTPUT));
    }

    uint64_t buttons = pin_mask(PIN_BUTTON_LED1) | pin_mask(PIN_BUTTON_LED2) |
                       pin_mask(PIN_BUTTON_FAN);
    if (buttons != 0) {
        gpio_config_t inputs = {
            .pin_bit_mask = buttons,
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        ESP_ERROR_CHECK(gpio_drv_configure(&inputs));
    }

    if (PIN_FAN_READ != GPIO_NUM_NC) {
        gpio_config_t fan_input = {
            .pin_bit_mask = pin_mask(PIN_FAN_READ),
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = FAN_READ_ACTIVE_LEVEL == 1 ?
                            GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        ESP_ERROR_CHECK(gpio_drv_configure(&fan_input));
    }
}

void bsp_gpio_set_light1(bool on)
{ set_output(PIN_LED1, on, LED_ACTIVE_LEVEL); }

void bsp_gpio_set_light2(bool on)
{ set_output(PIN_LED2, on, LED_ACTIVE_LEVEL); }

void bsp_gpio_set_fan(bool on)
{ set_output(PIN_FAN, on, FAN_ACTIVE_LEVEL); }

void bsp_gpio_set_buzzer(bool on)
{ set_output(PIN_BUZZER, on, BUZZER_ACTIVE_LEVEL); }

bool bsp_gpio_is_light1_button_pressed(void)
{ return button_pressed(PIN_BUTTON_LED1); }

bool bsp_gpio_is_light2_button_pressed(void)
{ return button_pressed(PIN_BUTTON_LED2); }

bool bsp_gpio_is_fan_button_pressed(void)
{ return button_pressed(PIN_BUTTON_FAN); }

bool bsp_gpio_is_fan_powered(void)
{
    return PIN_FAN_READ != GPIO_NUM_NC &&
           gpio_drv_get_level(PIN_FAN_READ) == FAN_READ_ACTIVE_LEVEL;
}
