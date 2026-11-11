#include "board.h"
#include "bsp_gpio.h"
#include "bsp_dht.h"
#include "bsp_lcd.h"
#include "bsp_uart.h"

void board_init(void) {
    bsp_gpio_init();
    bsp_uart_init();
    bsp_dht_init();
    bsp_lcd_init();
}