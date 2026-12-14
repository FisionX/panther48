/**
 * @file panther.h
 * @brief Panther board initialization API.
 */
#pragma once
#include "esp_err.h"

/**
 * @brief Starts all panther hardware
 * @note LDC support is still pending to finish
*/
esp_err_t panther_init(void);
