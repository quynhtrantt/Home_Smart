#pragma once
#include <stdbool.h>

void bsp_dht_init(void);
bool bsp_dht_read_data(float *temp, float *hum);
