#ifndef LEDS_H
#define LEDS_H

#include <stdbool.h>

#include "driver/gpio.h"
#include "esp_err.h"

#define PIN_LED_WHITE  GPIO_NUM_1
#define PIN_LED_GREEN  GPIO_NUM_21
#define PIN_LED_YELLOW GPIO_NUM_47
#define PIN_LED_RED    GPIO_NUM_48

void leds_init(void);
esp_err_t leds_set(gpio_num_t pin, bool on);
esp_err_t leds_off(void);
esp_err_t flash(gpio_num_t pin, int on_ms, int off_ms);

#endif // LEDS_H
