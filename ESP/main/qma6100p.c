#include "qma6100p.h"
#include "logger.h"

#include <stddef.h>

#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static i2c_master_bus_handle_t bus_handle;
static i2c_master_dev_handle_t device_handle;
static uint8_t device_address;
static bool initialized;

static esp_err_t read_register(uint8_t reg, uint8_t *data, size_t length) {
    return i2c_master_transmit_receive(device_handle, &reg, 1, data, length,
                                       QMA6100P_TIMEOUT_MS);
}

static esp_err_t write_register(uint8_t reg, uint8_t value) {
    const uint8_t transaction[] = {reg, value};
    return i2c_master_transmit(device_handle, transaction, sizeof(transaction),
                               QMA6100P_TIMEOUT_MS);
}

static esp_err_t select_device(void) {
    const uint8_t addresses[] = {0x12, 0x13};
    const i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .scl_speed_hz = QMA6100P_I2C_SPEED_HZ,
    };

    for (size_t index = 0; index < sizeof(addresses); index++) {
        i2c_device_config_t candidate = device_config;
        candidate.device_address = addresses[index];
        esp_err_t error = i2c_master_bus_add_device(bus_handle, &candidate,
                                                    &device_handle);
        if (error != ESP_OK) {
            return error;
        }

        uint8_t chip_id = 0;
        error = read_register(QMA6100P_REG_CHIP_ID, &chip_id, 1);
        if (error == ESP_OK && (chip_id & 0xf0) == 0x90) {
            device_address = addresses[index];
            return ESP_OK;
        }

        error = i2c_master_bus_rm_device(device_handle);
        device_handle = NULL;
        if (error != ESP_OK) {
            return error;
        }
    }
    return ESP_ERR_NOT_FOUND;
}

static esp_err_t initialize_device(void) {
    esp_err_t error = write_register(QMA6100P_REG_RESET, 0xb6);
    if (error != ESP_OK) {
        return error;
    }
    vTaskDelay(pdMS_TO_TICKS(1));
    if ((error = write_register(QMA6100P_REG_RESET, 0x00)) != ESP_OK) {
        return error;
    }

    bool ready = false;
    for (int attempt = 0; attempt < 100; attempt++) {
        uint8_t status = 0;
        error = read_register(QMA6100P_REG_STATUS, &status, 1);
        if (error == ESP_OK && (status & 0x05) == 0x05) {
            ready = true;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    if (!ready) {
        return error == ESP_OK ? ESP_ERR_TIMEOUT : error;
    }

    uint8_t internal_status = 0;
    error = read_register(QMA6100P_REG_INTERNAL_STATUS, &internal_status, 1);
    if (error != ESP_OK || (internal_status & 0xf0) != 0xc0) {
        return error == ESP_OK ? ESP_ERR_INVALID_STATE : error;
    }

    if ((error = write_register(QMA6100P_REG_POWER, 0x80)) != ESP_OK ||
        (error = write_register(QMA6100P_REG_POWER, 0x84)) != ESP_OK ||
        (error = write_register(0x4a, 0x20)) != ESP_OK ||
        (error = write_register(0x56, 0x01)) != ESP_OK ||
        (error = write_register(0x5f, 0x80)) != ESP_OK) {
        return error;
    }
    vTaskDelay(pdMS_TO_TICKS(1));
    if ((error = write_register(0x5f, 0x00)) != ESP_OK ||
        (error = write_register(QMA6100P_REG_RANGE, 0x02)) != ESP_OK ||
        (error = write_register(QMA6100P_REG_ODR, 0x00)) != ESP_OK) {
        return error;
    }
    return ESP_OK;
}

void qma6100p_init(void) {
    if (initialized) {
        return;
    }

    logger_log(QMA6100P, "Initializing accelerometer");
    if (bus_handle == NULL) {
        const i2c_master_bus_config_t bus_config = {
            .i2c_port = -1,
            .sda_io_num = QMA6100P_SDA_GPIO,
            .scl_io_num = QMA6100P_SCL_GPIO,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .flags.enable_internal_pullup = true,
        };
        ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus_handle));
    }
    if (device_handle == NULL) {
        ESP_ERROR_CHECK(select_device());
    }
    ESP_ERROR_CHECK(initialize_device());
    initialized = true;
    logger_log(QMA6100P, "Initialization complete (I2C address 0x%02x)",
               (unsigned)device_address);
}

static int16_t decode_axis(uint8_t lsb, uint8_t msb) {
    uint16_t value = ((uint16_t)msb << 6) | (lsb >> 2);
    if ((value & 0x2000) != 0) {
        value |= 0xc000;
    }
    return (int16_t)value;
}

esp_err_t qma6100p_read(qma6100p_sample_t *sample) {
    if (sample == NULL || !initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t data[6];
    esp_err_t error = read_register(QMA6100P_REG_X_LSB, data, sizeof(data));
    if (error != ESP_OK) {
        return error;
    }

    sample->raw_x = decode_axis(data[0], data[1]);
    sample->raw_y = decode_axis(data[2], data[3]);
    sample->raw_z = decode_axis(data[4], data[5]);
    sample->x_mg = ((int32_t)sample->raw_x * 488) / 1000;
    sample->y_mg = ((int32_t)sample->raw_y * 488) / 1000;
    sample->z_mg = ((int32_t)sample->raw_z * 488) / 1000;
    return ESP_OK;
}

bool qma6100p_is_initialized(void) {
    return initialized;
}

uint8_t qma6100p_address(void) {
    return device_address;
}
