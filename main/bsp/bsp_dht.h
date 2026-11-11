#ifndef BSP_DHT_H
#define BSP_DHT_H

#include <stdbool.h>

#define PIN_DHT 33

void bsp_dht_init(void);
bool bsp_dht_read(float *temp, float *hum);

#endif