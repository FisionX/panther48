/**
 * @file application.h
 * @brief Application initialization and button-controlled LED task.
 * @author Saul Velo
 */
#pragma once
#include <stdint.h>
#include "esp_err.h"

// Initialize the BSP LEDs and buttons, then start the task and status LED timer.
esp_err_t app_init(void);
