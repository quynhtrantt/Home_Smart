#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float temperature;
    float humidity;
    int64_t measured_us;
    bool sensor_valid;
    bool led1;
    bool led2;
    bool fan;
    int gas_adc;
    int64_t gas_measured_us;
    bool gas_valid;
    bool gas;
    bool hot;
} app_state_t;

void app_main(void);
void app_state_init(void);
app_state_t app_get_state(void);

/* Du lieu cam bien, do task DHT cap nhat. */
bool app_is_data_fresh(const app_state_t *sample, int64_t now_us);
void app_update_data(bool valid, float temperature, float humidity, int64_t measured_us);

/* Lenh bat/tat tu UART va nut nhan. */
void app_set_light1(bool on);
void app_set_light2(bool on);
void app_set_fan(bool on);
void app_toggle_light1(void);
void app_toggle_light2(void);
void app_toggle_fan(void);

/* Du lieu ADC va canh bao gas, do task gas cap nhat. */
bool app_is_gas_data_fresh(const app_state_t *sample, int64_t now_us);
void app_update_gas_data(bool valid, int raw_value, bool alarm, int64_t measured_us);

/* Moi task chi cap nhat canh bao ma no phu trach. */
void app_set_gas_alarm(bool active);
void app_set_heat_alarm(bool active);
