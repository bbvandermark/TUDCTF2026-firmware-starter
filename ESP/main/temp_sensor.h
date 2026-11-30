#ifndef TEMP_SENSOR_H
#define TEMP_SENSOR_H

#include "esp_err.h"

void setup_temp_sensor(void);
esp_err_t read_temp(int *temperature);

#endif // TEMP_SENSOR_H
