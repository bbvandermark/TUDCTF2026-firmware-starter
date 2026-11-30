#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>

#include "esp_err.h"

#define ESP_RETURN_ON_ERR(expr) do { \
    esp_err_t err = (expr);          \
    if (err != ESP_OK) return err;   \
} while (0)

esp_err_t reset_pin(int pin, bool value, bool output);

#endif // UTILS_H