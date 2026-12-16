/**
 * @file panther_btn.c
 * @brief Configure Panther board buttons, read their states, and register callbacks.
 * @author Saul Velo
 */
#include <stdbool.h>
#include <stddef.h>
#include "panther_btn.h"
#include "mygpio.h"

#define SW1_PIN  18
#define SW2_PIN  19

static int panther_btn_pin(panther_btn_index_e btn_idx)
{
    switch (btn_idx) {
    case PANTHER_BTN_1:
        return SW1_PIN;
    case PANTHER_BTN_2:
        return SW2_PIN;
    default:
        return -1;
    }
}

static mygpio_intr_type_t panther_btn_intr_type(panther_btn_evt_type_e evt_type)
{
    switch (evt_type) {
    case PANTHER_BTN_POSEDGE:
        return MYGPIO_INTR_RISING;
    case PANTHER_BTN_ANYEDGE:
        return MYGPIO_INTR_ANYEDGE;
    case PANTHER_BTN_NEGEDGE:
        return MYGPIO_INTR_FALLING;
    default:
        return 0;
    }
}

esp_err_t panther_btn_init(void)
{
    esp_err_t err = mygpio_set_direction(SW1_PIN, MYGPIO_MODE_INPUT);
    if (err != ESP_OK) {
        return err;
    }

    return mygpio_set_direction(SW2_PIN, MYGPIO_MODE_INPUT);
}

esp_err_t panther_btn_set_cb(panther_btn_index_e btn_idx,
                            panther_btn_evt_type_e evt_type,
                            panther_btn_cb callback,
                            void *ctx)
{
    int pin = panther_btn_pin(btn_idx);
    if (pin < 0 || callback == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    mygpio_intr_type_t type = panther_btn_intr_type(evt_type);
    if (type == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    return mygpio_set_intr(pin, type, callback, ctx);
}

bool panther_btn_get(panther_btn_index_e btn_idx)
{
    int pin = panther_btn_pin(btn_idx);
    if (pin < 0) {
        return false;
    }

    bool state = false;
    if (mygpio_get_level(pin, &state) != ESP_OK) {
        return false;
    }

    return state;
}
