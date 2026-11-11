#include "dht11_drv.h"
#include "gpio_drv.h"
#include "esp_timer.h"
#include "rom/ets_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static int wait_for_level(uint8_t pin, int level, int timeout_us) {
    int time_count = 0;
    while (gpio_drv_get_level(pin) == level) {
        if (time_count++ > timeout_us) return -1;
        ets_delay_us(1);
    }
    return time_count;
}

bool dht11_drv_read(uint8_t pin, float *temp, float *hum) {
    uint8_t data[5] = {0, 0, 0, 0, 0};
    
    // Gửi xung Start
    gpio_drv_init_mask((1ULL << pin), GPIO_MODE_OUTPUT);
    gpio_drv_set_level(pin, 0);
    vTaskDelay(pdMS_TO_TICKS(20));
    gpio_drv_set_level(pin, 1);
    ets_delay_us(30);
    gpio_drv_init_mask((1ULL << pin), GPIO_MODE_INPUT);

    // Đọc phản hồi
    if (wait_for_level(pin, 1, 100) == -1) return false;
    if (wait_for_level(pin, 0, 100) == -1) return false;

    for (int i = 0; i < 40; i++) {
        if (wait_for_level(pin, 1, 100) == -1) return false;
        int high_time = wait_for_level(pin, 0, 100);
        if (high_time == -1) return false;
        
        data[i / 8] <<= 1;
        if (high_time > 40) data[i / 8] |= 1;
    }

    if (data[4] == ((data[0] + data[1] + data[2] + data[3]) & 0xFF)) {
        *hum = (float)data[0];
        *temp = (float)data[2];
        return true;
    }
    return false;
}