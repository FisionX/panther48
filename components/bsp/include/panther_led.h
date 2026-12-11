/**
 * @file panther_led.h
 * @brief Panther board LED control API.
 */
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

<<<<<<< HEAD
typedef enum {
    PANTHER_LED_STATUS = 0,
    PANTHER_LED_COUNT
} panther_led_id_t;

/**
 * @brief Configure every board LED as output and leave it turned off.
 *
 * @return ESP_OK on success, or the first error returned by mygpio.
=======
/** @brief Identifiers for the four LED strips. */
typedef enum panther_led_strip_id {
    PANTHER_LED_STRIP_1,
    PANTHER_LED_STRIP_2,
    PANTHER_LED_STRIP_3,
    PANTHER_LED_STRIP_4,
} panther_led_strip_id_e;

/**
 * @brief Configure the RGB PWM timer, channels, and LED strip outputs.
 * @return Result of the last configuration operation.
>>>>>>> dev
 */
esp_err_t panther_led_init(void);

/**
<<<<<<< HEAD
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
=======
 * @brief Set the RGB LED PWM duties.
 * @param r Red duty (0-255).
 * @param g Green duty (0-255).
 * @param b Blue duty (0-255).
 * @return ESP_OK on success, or a driver error.
 */
esp_err_t panther_led_rgb_set(uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief Set the status LED GPIO level.
 * @param state true for high, false for low.
 * @return ESP_OK on success, or a GPIO error.
 */
esp_err_t panther_led_status_set(bool state);

/**
 * @brief Set an LED strip GPIO level.
 * @param index Valid LED strip identifier.
 * @param level true for high, false for low.
 * @return ESP_OK on success, or a GPIO error.
 */
esp_err_t panther_led_strip_set(panther_led_strip_id_e index, bool level);
>>>>>>> dev

#ifdef __cplusplus
}
#endif
