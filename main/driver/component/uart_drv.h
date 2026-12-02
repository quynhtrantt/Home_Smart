#pragma once
#include <stddef.h>
#include <stdint.h>
#include "driver/uart.h"

esp_err_t uart_drv_init(uart_port_t port, uint32_t baudrate);
void uart_drv_send_line(uart_port_t port, const char *message);
int uart_drv_read_bytes(uart_port_t port, char *buffer, size_t size);
