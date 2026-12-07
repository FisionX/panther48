#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum panther_led_strip_id {
    panther_led_strip_1,
    panther_led_strip_2,
    panther_led_strip_3,
    panther_led_strip_4,

} panther_led_strip_id_e;

esp_err_t panther_led_init(void);
esp_err_t panther_led_rgb_set(uint8_t r, uint8_t g, uint8_t b);
esp_err_t panther_led_strip_set(panther_led_strip_id_e index, bool level);

#ifdef __cplusplus
}
#endif