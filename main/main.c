/**
 * @file main.c
 * @details Main file containing the entry point of the program
 * @author Fernando R Jacobo & Alejandro Rocha & Saul Velo
 */
#include "freertos/FreeRTOS.h"
#include "app.h"
#include "esp_log.h"
#include "sdkconfig.h"

static const char *TAG = "main";

// ESP-IDF requires a void entry point. Report startup errors here.
void app_main(void)
{
    // Let the application choose the behavior; no pin or register access here.
    esp_err_t ret = app_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start app: %s", esp_err_to_name(ret));
        vTaskDelay(portMAX_DELAY); // Stop the esp from entering a restarting loop
        return;
    }
}
