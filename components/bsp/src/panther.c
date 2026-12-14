/**
 * @file panther.c
 * @brief Initialize the Panther board peripherals.
 */
#include <stdbool.h>
#include "panther.h"
#include "panther_led.h"
#include "panther_btn.h"
#include "panther_lcd.h"
#include "esp_log.h"
#include "esp_cpu.h"

// Panther status LED on GPIO5, active high.
#define LED_BIT 5u
static char* TAG = "panther";
static bool initialized;

esp_err_t panther_init(void)
{
    if (initialized) {
        ESP_LOGE(TAG, "bsp is already initialized");
        return ESP_ERR_INVALID_STATE;
    }

    // Initialize hardware, we do not return on failure because don't
    // want the modules interfer with one another
    esp_err_t ret = panther_led_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Could not start panther leds");
    }

    ret = panther_btn_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Could not start panther buttons");
    }

    ret = panther_lcd_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Could not start panther screen");
    }

    initialized = true;
    ESP_LOGI(TAG, "panther BSP initialized");

    return ret;
}
