#include "bsp_uart.h"
#include "driver/uart.h"
#include <string.h>

#define UART_NUM UART_NUM_0
#define BUF_SIZE 1024

void bsp_uart_init(uint32_t baudrate) {
    uart_config_t uart_config = {
        .baud_rate = baudrate,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    uart_driver_install(UART_NUM, BUF_SIZE * 2, 0, 0, NULL, 0);
    uart_param_config(UART_NUM, &uart_config);
    uart_set_pin(UART_NUM, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
}

void bsp_uart_send(const char* msg) {
    uart_write_bytes(UART_NUM, msg, strlen(msg));
    uart_write_bytes(UART_NUM, "\r\n", 2);
}

int bsp_uart_read(char* rx_buffer, size_t buf_size) {
    int len = uart_read_bytes(UART_NUM, (uint8_t*)rx_buffer, buf_size - 1, 20 / portTICK_PERIOD_MS);
    if (len > 0) {
        rx_buffer[len] = '\0';
    }
    return len;
}