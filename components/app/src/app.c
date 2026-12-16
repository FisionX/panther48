/**
 * @file app.c
 * @brief Button 1 cycles RGB colors; button 2 rotates the lit strip LED.
 * @author Saul Velo
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "app.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "mytimer.h"
#include "panther_btn.h"
#include "panther_led.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define APP_BTN_POLL_MS     10
#define APP_BTN_DEBOUNCE_MS 30
#define APP_BTN_RGB_CHANGE_BTN PANTHER_BTN_2
#define APP_BTN_STRIP_ROTATE_BTN PANTHER_BTN_1
#define APP_STATUS_TIMER_ID 0
#define APP_STATUS_PERIOD_US 500000

typedef struct {
    bool sample;
    bool stable;
    TickType_t changed_at;
} app_btn_state_t;

static const char TAG[] = "app";
static TaskHandle_t app_task_handle;
static bool app_status_timer_initialized;
static const uint8_t app_rgb_colors[][3] = {
    {255,   0,   0},
    {255, 255,   0},
    {  0, 255,   0},
    {  0, 255, 255},
    {  0,   0, 255},
    {255,   0, 255},
    {255, 255, 255},
};
static const panther_led_strip_id_e app_strip_leds[] = {
    PANTHER_LED_1, PANTHER_LED_2, PANTHER_LED_3, PANTHER_LED_4,
};

static esp_err_t IRAM_ATTR app_status_timer_callback(void)
{
    static DRAM_ATTR bool app_status_on = true;
    app_status_on = !app_status_on;
    return panther_led_status_set(app_status_on);
}

/**
 * @brief Detect a debounced press of an active-low button.
 * @param button BSP button identifier to read.
 * @param[in,out] state Persistent debounce state for this button; must be non-NULL.
 * @return true once per stable press; false during release, bounce, or a held press.
 */
static bool app_btn_pressed(panther_btn_index_e button, app_btn_state_t *state)
{
    bool level = panther_btn_get(button);
    TickType_t now = xTaskGetTickCount();

    if (level != state->sample) {
        state->sample = level;
        state->changed_at = now;
    }

    if (level == state->stable ||
        now - state->changed_at < pdMS_TO_TICKS(APP_BTN_DEBOUNCE_MS)) {
        return false;
    }

    state->stable = level;
    // The BSP configures pull-ups, so a stable low level means pressed.
    return level == false;
}

/**
 * @brief Turn on the selected strip LED and turn off the others.
 * @param selected Zero-based index into app_strip_leds; must be within the array.
 * @return ESP_OK on success, or the first BSP LED error.
 */
static esp_err_t app_strip_select(size_t selected)
{
    for (size_t i = 0; i < sizeof(app_strip_leds) / sizeof(app_strip_leds[0]); ++i) {
        esp_err_t ret = panther_led_strip_set(app_strip_leds[i], i == selected);
        if (ret != ESP_OK) {
            return ret;
        }
    }

    return ESP_OK;
}

/**
 * @brief Poll buttons to cycle RGB colors and rotate the lit strip LED.
 * @param ctx Unused FreeRTOS task context.
 */
static void app_task_run(void *ctx)
{
    (void)ctx;
    app_btn_state_t rgb_button = {.sample = true, .stable = true};
    app_btn_state_t strip_button = {.sample = true, .stable = true};
    size_t color = 0;
    size_t led = 0;

    while (true) {
        if (app_btn_pressed(APP_BTN_RGB_CHANGE_BTN, &rgb_button)) {
            ESP_LOGI(TAG, "Button 1 pressed: cycling RGB color");
            color = (color + 1) % (sizeof(app_rgb_colors) / sizeof(app_rgb_colors[0]));
            ESP_ERROR_CHECK_WITHOUT_ABORT(panther_led_rgb_set(
                app_rgb_colors[color][0], app_rgb_colors[color][1], app_rgb_colors[color][2]));
        }

        if (app_btn_pressed(APP_BTN_STRIP_ROTATE_BTN, &strip_button)) {
            ESP_LOGI(TAG, "Button 2 pressed: rotating strip LED");
            led = (led + 1) % (sizeof(app_strip_leds) / sizeof(app_strip_leds[0]));
            ESP_ERROR_CHECK_WITHOUT_ABORT(app_strip_select(led));
        }

        vTaskDelay(pdMS_TO_TICKS(APP_BTN_POLL_MS));
    }
}

/**
 * @brief Initialize the BSP and start the application task and status LED timer.
 * @details Starts with the RGB LED red and the first strip and status LEDs lit.
 * @retval ESP_OK Initialization succeeded and the timer and task are running.
 * @retval ESP_ERR_INVALID_STATE The application task already exists.
 * @retval ESP_ERR_NO_MEM The application task could not be created.
 * @return A BSP or timer error if setup fails.
 */
esp_err_t app_init(void)
{
    if (app_task_handle != NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t ret = panther_led_init();
    if (ret != ESP_OK) {
        return ret;
    }

    ret = panther_btn_init();
    if (ret != ESP_OK) {
        return ret;
    }

    ret = panther_led_rgb_set(app_rgb_colors[0][0], app_rgb_colors[0][1], app_rgb_colors[0][2]);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = app_strip_select(0);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = panther_led_status_set(true);
    if (ret != ESP_OK) {
        return ret;
    }

    if (app_status_timer_initialized == false) {
        ret = mytimer_init(APP_STATUS_TIMER_ID, app_status_timer_callback);
        if (ret != ESP_OK) {
            return ret;
        }
        app_status_timer_initialized = true;
    }

    if (xTaskCreate(app_task_run, "app", 2048, NULL, 1, &app_task_handle) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }

    ret = mytimer_start_periodic(APP_STATUS_TIMER_ID, APP_STATUS_PERIOD_US);
    if (ret != ESP_OK) {
        vTaskDelete(app_task_handle);
        app_task_handle = NULL;
    }
    return ret;
}
