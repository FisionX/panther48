/**
 * @file panther_led.h
 * @brief Panther board LED control API.
 */
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PANTHER_LED_STATUS = 0,
    PANTHER_LED_COUNT
} panther_led_id_t;

/**
 * @brief Configure every board LED as output and leave it turned off.
 *
 * @return ESP_OK on success, or the first error returned by mygpio.
 */
esp_err_t panther_led_init(void);

/**
 * @brief Turn a LED on.
 *
 * @param led_idx LED to turn on.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if led_idx is invalid.
 */
esp_err_t panther_led_on(panther_led_id_t led_idx);

/**
 * @brief Turn a LED off.
 *
 * @param led_idx LED to turn off.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if led_idx is invalid.
 */
esp_err_t panther_led_off(panther_led_id_t led_idx);

/**
 * @brief Invert the current state of a LED.
 *
 * @param led_idx LED to toggle.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if led_idx is invalid.
 */
esp_err_t panther_led_toggle(panther_led_id_t led_idx);

#ifdef __cplusplus
}
#endif