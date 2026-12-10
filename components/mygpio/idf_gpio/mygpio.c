#include "mygpio.h"
#include "driver/gpio.h"

esp_err_t mygpio_set_direction(uint8_t pin, mygpio_mode_t mode)
{
    if (mode != MYGPIO_MODE_OUTPUT && mode != MYGPIO_MODE_INPUT) {
        return ESP_ERR_INVALID_ARG;
    }

    return gpio_set_direction((gpio_num_t)pin,
                              mode == MYGPIO_MODE_OUTPUT ? GPIO_MODE_OUTPUT
                                                         : GPIO_MODE_INPUT);
}

esp_err_t mygpio_digital_write(uint8_t pin, bool state)
{
    return gpio_set_level((gpio_num_t)pin, state);
}

esp_err_t mygpio_get_level(uint8_t pin, bool *state)
{
    if (GPIO_IS_VALID_GPIO(pin) == false || state == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    *state = gpio_get_level((gpio_num_t)pin) != 0;
    return ESP_OK;
}

esp_err_t mygpio_set_intr(uint8_t pin, mygpio_intr_type_t type,
                          intr_handler_t cb, void *ctx)
{
    if (GPIO_IS_VALID_GPIO(pin) == false|| cb == NULL ||
        type < MYGPIO_INTR_RISING || type > MYGPIO_INTR_ANYEDGE) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t err = gpio_install_isr_service(0);
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        return err;
    }

    gpio_config_t config = {
        .pin_bit_mask = 1ULL << pin,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    err = gpio_config(&config);
    if (err != ESP_OK) {
        return err;
    }

    err = gpio_isr_handler_add((gpio_num_t)pin, cb, ctx);
    if (err != ESP_OK) {
        return err;
    }

    err = gpio_set_intr_type((gpio_num_t)pin, (gpio_int_type_t)type);
    if (err != ESP_OK) {
        return err;
    }

    return gpio_intr_enable((gpio_num_t)pin);
}
