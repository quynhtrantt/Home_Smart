#include "board.h"
#include "bsp_gpio.h"
#include "bsp_dht.h"
#include "bsp_lcd.h"
#include "bsp_uart.h"
#include "esp_log.h"

void board_init(void)
{
    bsp_gpio_init();
    bsp_uart_init(UART_BAUDRATE);
    bsp_dht_init();
    esp_err_t err = bsp_lcd_init();
    if (err != ESP_OK) {
        /* Keep buttons and alarms running if the LCD is disconnected. */
        ESP_LOGW("board", "LCD unavailable: %s", esp_err_to_name(err));
    }
}
