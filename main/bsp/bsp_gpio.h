#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdbool.h>

#define LIGHT1_PIN  25
#define LIGHT2_PIN  26
#define FAN_PIN     27
#define BUZZER_PIN  14

void bsp_gpio_init(void);
void bsp_set_light1(bool state);
void bsp_set_light2(bool state);
void bsp_set_fan(bool state);
void bsp_set_buzzer(bool state);

#endif