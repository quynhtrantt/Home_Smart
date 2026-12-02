#include "app_main.h"
#include "app_button.h"
#include "app_control.h"
#include "app_dht.h"
#include "app_gas.h"
#include "app_lcd.h"
#include "app_uart.h"
#include "app_config.h"
#include "freertos/FreeRTOS.h"
#include <string.h>

static app_state_t state;
static portMUX_TYPE state_mux = portMUX_INITIALIZER_UNLOCKED;

void app_main(void)
{
    /* 1. Khoi tao trang thai chung. */
    app_state_init();

    /* 2. Khoi tao du phan cung truoc khi chay bat ky task nao. */
    app_control_init();
    app_button_init();
    app_uart_init();
    app_dht_init();
    app_gas_init();
    app_lcd_init();

    /* 3. Moi chuc nang co mot task rieng. */
    app_dht_start_task();
    app_gas_start_task();
    app_button_start_task();
    app_control_start_task();
    app_uart_start_task();
    app_lcd_start_task();
}

void app_state_init(void)
{
    portENTER_CRITICAL(&state_mux);
    memset(&state, 0, sizeof(state));
    portEXIT_CRITICAL(&state_mux);
}

app_state_t app_get_state(void)
{
    app_state_t result;
    portENTER_CRITICAL(&state_mux);
    result = state;
    portEXIT_CRITICAL(&state_mux);
    return result;
}

bool app_is_data_fresh(const app_state_t *sample, int64_t now_us)
{
    return sample->sensor_valid &&
           now_us - sample->measured_us <= (int64_t)SENSOR_STALE_MS * 1000;
}

void app_update_data(bool valid, float temperature, float humidity, int64_t measured_us)
{
    portENTER_CRITICAL(&state_mux);
    state.sensor_valid = valid;
    if (valid) {
        state.temperature = temperature;
        state.humidity = humidity;
        state.measured_us = measured_us;
    }
    portEXIT_CRITICAL(&state_mux);
}

/* Khoa truoc khi sua, tranh ghi de du lieu tu task khac. */
static void set_flag(bool *flag, bool value)
{
    portENTER_CRITICAL(&state_mux);
    *flag = value;
    portEXIT_CRITICAL(&state_mux);
}

static void toggle_flag(bool *flag)
{
    portENTER_CRITICAL(&state_mux);
    *flag = !*flag;
    portEXIT_CRITICAL(&state_mux);
}

void app_set_light1(bool on) { set_flag(&state.led1, on); }
void app_set_light2(bool on) { set_flag(&state.led2, on); }
void app_set_fan(bool on) { set_flag(&state.fan, on); }
void app_toggle_light1(void) { toggle_flag(&state.led1); }
void app_toggle_light2(void) { toggle_flag(&state.led2); }
void app_toggle_fan(void) { toggle_flag(&state.fan); }
void app_set_gas_alarm(bool active) { set_flag(&state.gas, active); }
void app_set_heat_alarm(bool active) { set_flag(&state.hot, active); }


bool app_is_gas_data_fresh(const app_state_t *sample, int64_t now_us)
{
    return sample->gas_valid &&
           now_us - sample->gas_measured_us <= (int64_t)GAS_STALE_MS * 1000;
}

void app_update_gas_data(bool valid, int raw_value, bool alarm, int64_t measured_us)
{
    valid = valid && raw_value >= 0 && raw_value <= GAS_ADC_MAX;
    portENTER_CRITICAL(&state_mux);
    state.gas_valid = valid;
    if (valid) {
        state.gas_adc = raw_value;
        state.gas_measured_us = measured_us;
        state.gas = alarm;
    }
    portEXIT_CRITICAL(&state_mux);
}
