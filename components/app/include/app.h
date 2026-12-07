/**
 * @file application.h
 * @brief Application initialization and periodic LED blinking control.
 */
#pragma once
#include <stdint.h>
#include "esp_err.h"

// Set up the board and start toggling the LED every second. Return any error.
esp_err_t app_init(void);