#include "bsp_gpio.h"
#include "gpio_drv.h"
void bsp_gpio_init(void) {
    const uint64_t mask = (1ULL << PIN_LED1) | (1ULL << PIN_LED2) | 
                          (1ULL << PIN_FAN)  | (1ULL << PIN_BUZZER);
                          
    gpio_drv_init_mask(mask, GPIO_MODE_OUTPUT);
    
    bsp_gpio_led1(false);
    bsp_gpio_led2(false);
    bsp_gpio_fan(false);
    bsp_gpio_buzzer(false);
}

void bsp_gpio_led1(bool on)   
{ gpio_drv_set_level(PIN_LED1, on ? 1 : 0); }
void bsp_gpio_led2(bool on)  

{ gpio_drv_set_level(PIN_LED2, on ? 1 : 0); }
void bsp_gpio_fan(bool on)   
 { gpio_drv_set_level(PIN_FAN, on ? 1 : 0); }
void bsp_gpio_buzzer(bool on)
 { gpio_drv_set_level(PIN_BUZZER, on ? 1 : 0); }