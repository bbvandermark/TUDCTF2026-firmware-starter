#ifndef QMA6100P_H
#define QMA6100P_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "driver/gpio.h"

#define QMA6100P_SDA_GPIO GPIO_NUM_35
#define QMA6100P_SCL_GPIO GPIO_NUM_36
#define QMA6100P_I2C_SPEED_HZ 100000
#define QMA6100P_TIMEOUT_MS 50

#define QMA6100P_REG_CHIP_ID 0x00
#define QMA6100P_REG_X_LSB 0x01
#define QMA6100P_REG_RANGE 0x0f
#define QMA6100P_REG_ODR 0x10
#define QMA6100P_REG_POWER 0x11
#define QMA6100P_REG_STATUS 0x33
#define QMA6100P_REG_RESET 0x36
#define QMA6100P_REG_INTERNAL_STATUS 0x45

typedef struct {
    int16_t raw_x;
    int16_t raw_y;
    int16_t raw_z;
    int32_t x_mg;
    int32_t y_mg;
    int32_t z_mg;
} qma6100p_sample_t;

void qma6100p_init(void);
esp_err_t qma6100p_read(qma6100p_sample_t *sample);
bool qma6100p_is_initialized(void);
uint8_t qma6100p_address(void);

#endif // QMA6100P_H
