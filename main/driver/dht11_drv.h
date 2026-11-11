#ifndef DHT11_DRV_H
#define DHT11_DRV_H

#include <stdint.h>
#include <stdbool.h>

bool dht11_drv_read(uint8_t pin, float *temp, float *hum);

#endif