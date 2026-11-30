#ifndef TOUCH_SENSOR_H
#define TOUCH_SENSOR_H

#include <stdint.h>

#define TOUCH_CHANNEL       2
#define TOUCH_THRESHOLD     1000

extern volatile uint64_t touch_sensor_latest_tick_count;

void touch_sensor_init(void);

#endif // TOUCH_SENSOR_H
