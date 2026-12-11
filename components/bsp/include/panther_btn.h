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

esp_err_t panther_btn_init(void); // set all gpio btns to inputs
esp_err_t panther_btn_set_cb(panther_btn_index_e btn_idx,
                            panther_btn_evt_type_e evt_type,
                            panther_btn_cb callback,
                            void *ctx); // set a cb
bool panther_btn_get(panther_btn_index_e btn_idx);

#ifdef __cplusplus
}
#endif