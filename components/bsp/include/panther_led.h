/**
 * @file panther_led.h
 * @brief Declare APIs for the Panther board RGB, status, and strip LEDs.
 */
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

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
 */
esp_err_t panther_led_init(void);

/**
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

#ifdef __cplusplus
}
#endif
