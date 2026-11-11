#ifndef BSP_UART_H
#define BSP_UART_H

#include <stdint.h>
#include <stddef.h>

void bsp_uart_init(uint32_t baudrate);
void bsp_uart_send(const char* msg);
int bsp_uart_read(char* rx_buffer, size_t buf_size);

#endif