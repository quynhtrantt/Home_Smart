#include "mq2_drv.h"
#include "esp_adc/adc_oneshot.h"
#include <stddef.h>

#define MQ2_SAMPLE_COUNT 8
#define MQ2_ADC_MAX      4095

static adc_oneshot_unit_handle_t adc_handle;
static adc_channel_t adc_channel;
static int configured_pin = -1;

esp_err_t mq2_drv_init(uint8_t analog_pin)
{
    if (adc_handle != NULL) {
        return configured_pin == analog_pin ? ESP_OK : ESP_ERR_INVALID_STATE;
    }

    adc_unit_t unit;
    adc_channel_t channel;
    esp_err_t err = adc_oneshot_io_to_channel(analog_pin, &unit, &channel);
    if (err != ESP_OK) return err;
    if (unit != ADC_UNIT_1) return ESP_ERR_NOT_SUPPORTED;

    adc_oneshot_unit_init_cfg_t unit_config = {
        .unit_id = unit,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    err = adc_oneshot_new_unit(&unit_config, &adc_handle);
    if (err != ESP_OK) return err;

    adc_oneshot_chan_cfg_t channel_config = {
        .bitwidth = ADC_BITWIDTH_12,
        .atten = ADC_ATTEN_DB_12,
    };
    err = adc_oneshot_config_channel(adc_handle, channel, &channel_config);
    if (err != ESP_OK) {
        adc_oneshot_del_unit(adc_handle);
        adc_handle = NULL;
        return err;
    }
    adc_channel = channel;
    configured_pin = analog_pin;
    return ESP_OK;
}

esp_err_t mq2_drv_read_adc(int *raw_value)
{
    if (raw_value == NULL) return ESP_ERR_INVALID_ARG;
    if (adc_handle == NULL) return ESP_ERR_INVALID_STATE;

    /* Lay trung binh 8 mau de giam nhieu, ket qua van la ADC tho 12 bit. */
    int total = 0;
    for (int i = 0; i < MQ2_SAMPLE_COUNT; ++i) {
        int sample;
        esp_err_t err = adc_oneshot_read(adc_handle, adc_channel, &sample);
        if (err != ESP_OK) return err;
        if (sample < 0 || sample > MQ2_ADC_MAX) return ESP_ERR_INVALID_RESPONSE;
        total += sample;
    }
    *raw_value = total / MQ2_SAMPLE_COUNT;
    return ESP_OK;
}
