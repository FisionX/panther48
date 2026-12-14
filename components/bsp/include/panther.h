/**
 * @file panther.h
 * @brief Panther board initialization API.
 */
/**
 * @note This component is not thread safe, task sync should be handled
 *       by upper software layers
 */
#pragma once
#include "esp_err.h"

esp_err_t panther_init(void);
