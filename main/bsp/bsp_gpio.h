#pragma once
#include <stdbool.h>

void bsp_gpio_init(void);
void bsp_gpio_led1(bool on);
void bsp_gpio_led2(bool on);
void bsp_gpio_fan(bool on);
void bsp_gpio_buzzer(bool on);
bool bsp_gpio_button_led1(void);
bool bsp_gpio_button_led2(void);
bool bsp_gpio_button_fan(void);
bool bsp_gpio_smoke(void);
