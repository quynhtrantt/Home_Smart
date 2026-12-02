#include "bsp_uart.h"
#include "board.h"
#include "uart_drv.h"

void bsp_uart_init(void)
{
    ESP_ERROR_CHECK(uart_drv_init(UART_PORT, UART_BAUDRATE));
}

void bsp_uart_send_line(const char *message)
{
    uart_drv_send_line(UART_PORT, message);
}

int bsp_uart_read_bytes(char *buffer, size_t size)
{
    return uart_drv_read_bytes(UART_PORT, buffer, size);
}
