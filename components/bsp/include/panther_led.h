#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum panther_led_strip_id {
    PANTHER_LED_STRIP_1,
    PANTHER_LED_STRIP_2,
    PANTHER_LED_STRIP_3,
    PANTHER_LED_STRIP_4,
} panther_led_strip_id_e;

esp_err_t panther_led_init(void);
esp_err_t panther_led_rgb_set(uint8_t r, uint8_t g, uint8_t b);
esp_err_t panther_led_status_set(bool state);
esp_err_t panther_led_strip_set(panther_led_strip_id_e index, bool level);

#ifdef __cplusplus
}
#endif