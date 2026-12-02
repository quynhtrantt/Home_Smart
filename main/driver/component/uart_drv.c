#include "uart_drv.h"
#include "freertos/FreeRTOS.h"
#include <string.h>

esp_err_t uart_drv_init(uart_port_t port, uint32_t baudrate)
{
    uart_config_t config = {
        .baud_rate = baudrate,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t err = uart_param_config(port, &config);
    if (err != ESP_OK) return err;
    err = uart_set_pin(port, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE,
                       UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (err != ESP_OK) return err;
    if (!uart_is_driver_installed(port)) {
        return uart_driver_install(port, 2048, 2048, 0, NULL, 0);
    }
    return ESP_OK;
}

void uart_drv_send_line(uart_port_t port, const char *message)
{
    if (message == NULL) return;
    uart_write_bytes(port, message, strlen(message));
    uart_write_bytes(port, "\r\n", 2);
}

int uart_drv_read_bytes(uart_port_t port, char *buffer, size_t size)
{
    if (buffer == NULL || size < 2) return 0;
    int len = uart_read_bytes(port, (uint8_t *)buffer, size - 1, 0);
    buffer[len > 0 ? len : 0] = '\0';
    return len;
}
