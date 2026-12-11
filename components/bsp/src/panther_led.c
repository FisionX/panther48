/**
 * @file panther_led.c
 * @details bsp led configuration
 * @author Saul Velo Loya
 */
#include <stdint.h>
#include "stdbool.h"
#include "esp_err.h"
#include "panther_led.h"
#include "mygpio.h"

// Panther status LED on GPIO5, active high.
#define PANTHER_LED_STATUS_PIN 5u

static const uint8_t led_pins[PANTHER_LED_COUNT] = { PANTHER_LED_STATUS_PIN };
static bool led_state[PANTHER_LED_COUNT];

static esp_err_t panther_led_set(panther_led_id_t led_idx, bool on)
{
    if (led_idx >= PANTHER_LED_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = mygpio_digital_write(led_pins[led_idx], on);
    if (ret != ESP_OK) {
        return ret;
    }

    led_state[led_idx] = on;
    return ESP_OK;
}

esp_err_t panther_led_init(void)
{
    for (int i = 0; i < PANTHER_LED_COUNT; i++) {
        esp_err_t ret = mygpio_set_direction(led_pins[i], MYGPIO_MODE_OUTPUT);
        if (ret != ESP_OK) {
            return ret;
        }

        ret = panther_led_set(i, false);
        if (ret != ESP_OK) {
            return ret;
        }
    }

    return ESP_OK;
}

esp_err_t panther_led_on(panther_led_id_t led_idx)
{
    return panther_led_set(led_idx, true);
}

esp_err_t panther_led_off(panther_led_id_t led_idx)
{
    return panther_led_set(led_idx, false);
}

esp_err_t panther_led_toggle(panther_led_id_t led_idx)
{
    if (led_idx >= PANTHER_LED_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }

    return panther_led_set(led_idx, led_state[led_idx] == false);
}