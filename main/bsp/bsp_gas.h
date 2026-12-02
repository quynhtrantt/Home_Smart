#pragma once
#include <stdbool.h>

void bsp_gas_init(void);
bool bsp_gas_read_adc(int *raw_value);
bool bsp_gas_is_alarm_active(void);
