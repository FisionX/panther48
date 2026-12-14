/**
 * @file main.c
 * @details Main file containing the entry point of the program
 * @author Fernando R Jacobo & Alejandro Rocha
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "app.h"
#include "esp_log.h"
#include "panther_led.h"
#include "sdkconfig.h"

static const char *TAG = "main";

// ESP-IDF requires a void entry point. Report startup errors here.
void app_main(void)
{
    // Let the application choose the behavior; no pin or register access here.
    esp_err_t ret = app_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start LED: %s", esp_err_to_name(ret));
        return;
    }

    while (true) {
        ESP_ERROR_CHECK(panther_led_status_set(true));
        vTaskDelay(pdMS_TO_TICKS(500));
        ESP_ERROR_CHECK(panther_led_status_set(false));
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
