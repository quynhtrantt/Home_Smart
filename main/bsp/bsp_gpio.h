#pragma once
#include <stdbool.h>

void bsp_gpio_init(void);
void bsp_gpio_set_light1(bool on);
void bsp_gpio_set_light2(bool on);
void bsp_gpio_set_fan(bool on);
void bsp_gpio_set_buzzer(bool on);
bool bsp_gpio_is_light1_button_pressed(void);
bool bsp_gpio_is_light2_button_pressed(void);
bool bsp_gpio_is_fan_button_pressed(void);
bool bsp_gpio_is_fan_powered(void);
