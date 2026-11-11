#include "smart_home_app.h"
#include "board.h"
#include "bsp_gpio.h"
#include "bsp_dht.h"
#include "bsp_lcd.h"
#include "bsp_uart.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    float temperature;
    float humidity;
    int64_t measured_us;
    bool sensor_valid;
    bool led1;
    bool led2;
    bool fan;
    bool smoke;
    bool hot;
} home_state_t;

typedef struct {
    bool raw;
    bool stable;
    int64_t changed_us;
} debounce_t;

static home_state_t state;
static portMUX_TYPE state_mux = portMUX_INITIALIZER_UNLOCKED;

/* Return true once per stable transition, including release. */
static bool debounce_update(debounce_t *input, bool raw, int64_t now, int delay_ms)
{
    if (raw != input->raw) {
        input->raw = raw;
        input->changed_us = now;
    }
    if (raw != input->stable && now - input->changed_us >= (int64_t)delay_ms * 1000) {
        input->stable = raw;
        return true;
    }
    return false;
}

static home_state_t snapshot(void)
{
    home_state_t result;
    portENTER_CRITICAL(&state_mux);
    result = state;
    portEXIT_CRITICAL(&state_mux);
    return result;
}

static bool sensor_fresh(const home_state_t *s, int64_t now)
{
    return s->sensor_valid && now - s->measured_us <= (int64_t)SENSOR_STALE_MS * 1000;
}

static void task_sensor(void *arg)
{
    (void)arg;
    /* DHT11 needs time after power-up before the first start signal. */
    vTaskDelay(pdMS_TO_TICKS(1500));
    while (1) {
        float temperature = 0, humidity = 0;
        bool valid = bsp_dht_read(&temperature, &humidity);
        int64_t now = esp_timer_get_time();
        portENTER_CRITICAL(&state_mux);
        state.sensor_valid = valid;
        if (valid) {
            state.temperature = temperature;
            state.humidity = humidity;
            state.measured_us = now;
        }
        portEXIT_CRITICAL(&state_mux);
        vTaskDelay(pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}

static void send_status(void)
{
    home_state_t s = snapshot();
    char message[128];
    if (sensor_fresh(&s, esp_timer_get_time())) {
        snprintf(message, sizeof(message),
                 "T:%.1fC H:%.1f%% L1:%d L2:%d FAN:%d SMOKE:%d HOT:%d",
                 s.temperature, s.humidity, s.led1, s.led2, s.fan, s.smoke, s.hot);
    } else {
        snprintf(message, sizeof(message),
                 "SENSOR_ERROR L1:%d L2:%d FAN:%d SMOKE:%d HOT:%d",
                 s.led1, s.led2, s.fan, s.smoke, s.hot);
    }
    bsp_uart_send(message);
}

static bool process_command(const char *command, bool *led1, bool *led2, bool *fan)
{
    if (strcmp(command, "L1_ON") == 0) *led1 = true;
    else if (strcmp(command, "L1_OFF") == 0) *led1 = false;
    else if (strcmp(command, "L2_ON") == 0) *led2 = true;
    else if (strcmp(command, "L2_OFF") == 0) *led2 = false;
    else if (strcmp(command, "FAN_ON") == 0) *fan = true;
    else if (strcmp(command, "FAN_OFF") == 0) *fan = false;
    else if (strcmp(command, "STATUS") != 0) {
        bsp_uart_send("ERR: Unknown command");
        return false;
    }
    return true;
}

static void task_control(void *arg)
{
    (void)arg;
    debounce_t buttons[3] = {0};
    debounce_t smoke = {0};
    bool led1 = false, led2 = false, fan = false, hot = false;
    char command[32];
    size_t used = 0;
    bool overflow = false;

    while (1) {
        int64_t now = esp_timer_get_time();
        if (debounce_update(&buttons[0], bsp_gpio_button_led1(), now, BUTTON_DEBOUNCE_MS)
            && buttons[0].stable) led1 = !led1;
        if (debounce_update(&buttons[1], bsp_gpio_button_led2(), now, BUTTON_DEBOUNCE_MS)
            && buttons[1].stable) led2 = !led2;
        if (debounce_update(&buttons[2], bsp_gpio_button_fan(), now, BUTTON_DEBOUNCE_MS)
            && buttons[2].stable) fan = !fan;
        debounce_update(&smoke, bsp_gpio_smoke(), now, SMOKE_DEBOUNCE_MS);

        /* UART is a byte stream. Keep fragments; handle every complete line. */
        char rx[64];
        int count = bsp_uart_read(rx, sizeof(rx));
        bool reply = false;
        for (int i = 0; i < count; ++i) {
            char c = rx[i];
            if (c == '\r' || c == '\n') {
                if (overflow) bsp_uart_send("ERR: Command too long");
                else if (used) {
                    command[used] = '\0';
                    reply |= process_command(command, &led1, &led2, &fan);
                }
                used = 0;
                overflow = false;
            } else if (!overflow) {
                if (used < sizeof(command) - 1) command[used++] = c;
                else overflow = true;
            }
        }

        home_state_t s = snapshot();
        /* Retain an existing heat alarm on read failure; clear only on a
           successful reading below the reset threshold. */
        if (sensor_fresh(&s, now)) {
            if (s.temperature >= TEMP_ALARM_C) hot = true;
            else if (s.temperature <= TEMP_ALARM_CLEAR_C) hot = false;
        }
        bsp_gpio_led1(led1);
        bsp_gpio_led2(led2);
        bsp_gpio_fan(fan);
        bsp_gpio_buzzer(smoke.stable || hot);
        portENTER_CRITICAL(&state_mux);
        state.led1 = led1;
        state.led2 = led2;
        state.fan = fan;
        state.smoke = smoke.stable;
        state.hot = hot;
        portEXIT_CRITICAL(&state_mux);

        if (reply || s.led1 != led1 || s.led2 != led2 || s.fan != fan ||
            s.smoke != smoke.stable || s.hot != hot) send_status();
        vTaskDelay(pdMS_TO_TICKS(10) + 1);
    }
}

static void task_lcd(void *arg)
{
    (void)arg;
    char previous1[LCD_COLUMNS + 1] = "";
    char previous2[LCD_COLUMNS + 1] = "";
    bool redraw = true;
    while (1) {
        esp_err_t err = bsp_lcd_init();
        if (err != ESP_OK) {
            ESP_LOGW("lcd", "LCD retry: %s", esp_err_to_name(err));
            vTaskDelay(pdMS_TO_TICKS(5000));
            continue;
        }
        home_state_t s = snapshot();
        char line1[LCD_COLUMNS + 1];
        char line2[LCD_COLUMNS + 1];
        const char *alarm = s.smoke ? "SMOKE!" : (s.hot ? "HOT!" : "OK");
        if (sensor_fresh(&s, esp_timer_get_time())) {
            snprintf(line1, sizeof(line1), "T:%.1fC %s", s.temperature, alarm);
        } else {
            snprintf(line1, sizeof(line1), "T:ERR %s", alarm);
        }
        snprintf(line2, sizeof(line2), "L1:%d L2:%d F:%d", s.led1, s.led2, s.fan);
        if (redraw || strcmp(previous1, line1) != 0 || strcmp(previous2, line2) != 0) {
            err = bsp_lcd_show_lines(line1, line2);
            if (err == ESP_OK) {
                strcpy(previous1, line1);
                strcpy(previous2, line2);
                redraw = false;
            } else {
                redraw = true;
                ESP_LOGW("lcd", "LCD write failed: %s", esp_err_to_name(err));
                vTaskDelay(pdMS_TO_TICKS(5000));
            }
        }
        vTaskDelay(pdMS_TO_TICKS(LCD_REFRESH_MS));
    }
}

void smart_home_app_init(void)
{
    /* Do not put task creation inside configASSERT: it can be compiled out. */
    BaseType_t result = xTaskCreate(task_sensor, "sensor", 3072, NULL, 4, NULL);
    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    result = xTaskCreate(task_control, "control", 4096, NULL, 5, NULL);
    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    result = xTaskCreate(task_lcd, "lcd", 3072, NULL, 3, NULL);
    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
