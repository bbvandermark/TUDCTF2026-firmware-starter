#include "utils.h"

#include "driver/gpio.h"

esp_err_t reset_pin(int pin, bool value, bool output){
    esp_err_t err = gpio_reset_pin(pin);
    if(err != ESP_OK){
        return err;
    }
    if(output){
        err = gpio_set_level(pin, value);
        if(err != ESP_OK){
            return err;
        }
    }
    return gpio_set_direction(pin, output ? GPIO_MODE_OUTPUT : GPIO_MODE_INPUT);
}