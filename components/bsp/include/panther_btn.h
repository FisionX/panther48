/**
 * @file panther_btn.h
 * @brief Declare Panther board button identifiers, state access, and callback APIs.
 * @author Saul Velo
 */
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*panther_btn_cb)(void *ctx);
typedef enum panther_btn_index {
    PANTHER_BTN_1,
    PANTHER_BTN_2,
    PANTHER_BTN_3,
} panther_btn_index_e;
typedef enum panther_btn_evt_type {
    PANTHER_BTN_POSEDGE,
    PANTHER_BTN_ANYEDGE,
    PANTHER_BTN_NEGEDGE
} panther_btn_evt_type_e;

/**
 * @brief Configure the two supported button GPIOs as inputs.
 * @return ESP_OK on success, or the first GPIO configuration error.
 */
esp_err_t panther_btn_init(void);

/**
 * @brief Register a callback for button GPIO edge events.
 * @param btn_idx Button identifier: PANTHER_BTN_1 or PANTHER_BTN_2.
 * @param evt_type Rising, falling, or either edge to trigger the callback.
 * @param callback Non-NULL callback invoked for the selected event.
 * @param ctx User context passed to the callback.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG for an unsupported button,
 *         invalid event type, or NULL callback, or a GPIO interrupt setup error.
 */
esp_err_t panther_btn_set_cb(panther_btn_index_e btn_idx,
                            panther_btn_evt_type_e evt_type,
                            panther_btn_cb callback,
                            void *ctx);

/**
 * @brief Read the button GPIO logic level.
 * @param btn_idx Button identifier: PANTHER_BTN_1 or PANTHER_BTN_2.
 * @return true for a high level; false for a low level, an unsupported button,
 *         or a GPIO read error.
 */
bool panther_btn_get(panther_btn_index_e btn_idx);

#ifdef __cplusplus
}
#endif
