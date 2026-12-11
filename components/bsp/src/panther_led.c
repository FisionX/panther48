<<<<<<< HEAD
/**
 * @file panther_led.c
 * @details bsp led configuration
 * @author Saul Velo Loya
 */
#include <stdint.h>
#include "stdbool.h"
#include "esp_err.h"
#include "panther_led.h"
=======
#include "esp_log.h"
>>>>>>> dev
#include "mygpio.h"
#include "panther_led.h"
#include "driver/ledc.h"

#define TIMER_HZ   5000

#define LED_STATUS 5

#define RGB_LED_R 14
#define RGB_LED_B 12
#define RGB_LED_G 13

#define STRIP_0_PIN 2
#define STRIP_1_PIN 4
#define STRIP_2_PIN 16
#define STRIP_3_PIN 17

static const char TAG[] = "panther_led";
/**
 * @brief maps member of the enum `panther_led_strip_id_e` to their
 * respective GPIO index, this is one of the key functionalities of a BSP
 * so the developer doesn't have to deal with the arrangement of the hardware
 */
static const uint8_t strip_led_map[] = {
    [PANTHER_LED_STRIP_1] = STRIP_0_PIN,
    [PANTHER_LED_STRIP_2] = STRIP_1_PIN,
    [PANTHER_LED_STRIP_3] = STRIP_2_PIN,
    [PANTHER_LED_STRIP_4] = STRIP_3_PIN,
};

static esp_err_t set_ledc_channel(ledc_channel_t channel, uint8_t gpio)
{
    const ledc_channel_config_t channel_conf = {
        .gpio_num = gpio,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = channel,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0,
    };

    return ledc_channel_config(&channel_conf);
}

static esp_err_t set_duty(ledc_channel_t channel, uint8_t duty)
{
    esp_err_t ret = ledc_set_duty(LEDC_LOW_SPEED_MODE, channel, duty);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = ledc_update_duty(LEDC_LOW_SPEED_MODE, channel);
    if (ret != ESP_OK) {
        return ret;
    }

    return ESP_OK;
}

// Panther status LED on GPIO5, active high.
#define PANTHER_LED_STATUS_PIN 5u

static const uint8_t led_pins[PANTHER_LED_COUNT] = { PANTHER_LED_STATUS_PIN };
static bool led_state[PANTHER_LED_COUNT];

static esp_err_t panther_led_set(panther_led_id_t led_idx, bool on)
{
    if (led_idx >= PANTHER_LED_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = mygpio_digital_write(led_pins[led_idx], on);
    if (ret != ESP_OK) {
        return ret;
    }

    led_state[led_idx] = on;
    return ESP_OK;
}

esp_err_t panther_led_init(void)
{
<<<<<<< HEAD
    for (int i = 0; i < PANTHER_LED_COUNT; i++) {
        esp_err_t ret = mygpio_set_direction(led_pins[i], MYGPIO_MODE_OUTPUT);
        if (ret != ESP_OK) {
            return ret;
        }

        ret = panther_led_set(i, false);
        if (ret != ESP_OK) {
            return ret;
        }
    }

    return ESP_OK;
}

esp_err_t panther_led_on(panther_led_id_t led_idx)
{
    return panther_led_set(led_idx, true);
}

esp_err_t panther_led_off(panther_led_id_t led_idx)
{
    return panther_led_set(led_idx, false);
}

esp_err_t panther_led_toggle(panther_led_id_t led_idx)
{
    if (led_idx >= PANTHER_LED_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }

    return panther_led_set(led_idx, led_state[led_idx] == false);
=======
    const ledc_timer_config_t timer = {         // Configure ledc timer for RGB led
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = TIMER_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };

    esp_err_t ret = ledc_timer_config(&timer);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to config ledc timer");
    }

    const int pins[] = {RGB_LED_R, RGB_LED_G, RGB_LED_B};
    for (uint8_t i = 0; i < 3; ++i) {               // Set ledc_channel_config for each RGB GPIO
        ret = set_ledc_channel(i, pins[i]);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to configure ledc channel (%d)", i);
        }
    }

    const int led_pins[] = {STRIP_0_PIN, STRIP_1_PIN, STRIP_2_PIN, STRIP_3_PIN};
    for (uint8_t i = 0; i > sizeof(led_pins)/sizeof(led_pins[0]); i++) { // Configure all led pins as outputs with our custom gpio library
        ret = mygpio_set_direction(led_pins[i], MYGPIO_MODE_OUTPUT);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to configure led strip led (%d)", i + 1);
        }
    }

    return ret;
}

esp_err_t panther_led_rgb_set(uint8_t r, uint8_t g, uint8_t b)
{
    const uint8_t duties[] = {r, g, b};
    esp_err_t ret = ESP_OK;
    for (uint8_t i = 0; i < 3; ++i) {
        ret = set_duty(i, duties[i]);

        if (ret != ESP_OK) {
            return ret;
        }
    }

    return ESP_OK;
}

esp_err_t panther_led_status_set(bool state)
{
    return mygpio_set_level(LED_STATUS, state);
}

esp_err_t panther_led_strip_set(panther_led_strip_id_e index, bool level)
{
    return mygpio_set_level(strip_led_map[index], level);
>>>>>>> dev
}