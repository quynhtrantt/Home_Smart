#include "bsp_uart.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include <string.h>

#define APP_UART UART_NUM_0

void bsp_uart_init(uint32_t baudrate)
{
    uart_config_t cfg = {
        .baud_rate = baudrate,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_param_config(APP_UART, &cfg));
    ESP_ERROR_CHECK(uart_set_pin(APP_UART, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE,
                                UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    if (!uart_is_driver_installed(APP_UART)) {
        /* TX ring buffer keeps a status reply from blocking the control loop. */
        ESP_ERROR_CHECK(uart_driver_install(APP_UART, 2048, 2048, 0, NULL, 0));
    }
}

void bsp_uart_send(const char *msg)
{
    if (msg == NULL) return;
    uart_write_bytes(APP_UART, msg, strlen(msg));
    uart_write_bytes(APP_UART, "\r\n", 2);
}

int bsp_uart_read(char *buffer, size_t size)
{
    if (buffer == NULL || size < 2) return 0;
    int len = uart_read_bytes(APP_UART, (uint8_t *)buffer, size - 1, 0);
    buffer[len > 0 ? len : 0] = '\0';
    return len;
}
