/**
 * @file mygpio.h
 * @brief GPIO direction, digital I/O, and edge interrupt configuration API.
 */
#pragma once
#ifndef MY_GPIO_H
#define MY_GPIO_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "esp_intr_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GPIO_MODE {
    MYGPIO_MODE_OUTPUT,
    MYGPIO_MODE_INPUT
} mygpio_mode_t;

typedef enum {
    MYGPIO_INTR_RISING = 1,
    MYGPIO_INTR_FALLING = 2,
    MYGPIO_INTR_ANYEDGE = 3
} mygpio_intr_type_t;

/**
 * @brief Configure a pin's direction.
 * @param pin GPIO number supported by the selected port and board.
 * @param mode Input or output direction.
 * @return ESP_OK on success
 */
esp_err_t mygpio_set_direction(uint8_t pin, mygpio_mode_t mode);

/**
 * @brief Set the digital output level of a pin configured as an output.
 * @param pin GPIO number supported by the selected port and board.
 * @param state true for high, false for low.
 * @return ESP_OK on success, or an error from the selected port.
 */
esp_err_t mygpio_digital_write(uint8_t pin, bool state);  // todo: rename to just `mygpio_set()`

/**
 * @brief Read a pin's digital input level.
 * @param pin GPIO number supported by the selected port and board.
 * @param[out] state Non-NULL pointer receiving true for high or false for low on success.
 * @return ESP_OK on success, or an error from the selected port.
 */
esp_err_t mygpio_get_level(uint8_t pin, bool *state);

/**
 * @brief Configure a pin as an input and register an edge interrupt callback.
 * @param pin GPIO number supported by the selected port and board.
 * @param type Edge that triggers the interrupt.
 * @param cb Non-NULL callback invoked in interrupt context. Keep it short and
 *           use only ISR-safe APIs.
 * @param ctx User context passed to cb; keep it valid while interrupts can fire.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG for rejected arguments,
 *         ESP_ERR_INVALID_STATE if the direct-register port already has a
 *         handler for the pin, or an error from ESP-IDF interrupt setup.
 */
esp_err_t mygpio_set_intr(uint8_t pin, mygpio_intr_type_t type,
                          intr_handler_t cb, void *ctx);

#ifdef __cplusplus
}
#endif

#endif // MY_GPIO_H
