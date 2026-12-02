#pragma once
#include <stddef.h>

void bsp_uart_init(void);
void bsp_uart_send_line(const char *message);
int bsp_uart_read_bytes(char *buffer, size_t size);
