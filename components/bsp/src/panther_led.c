/**
 * @file panther_led.c
 * @brief Configure and control the Panther board RGB, status, and strip LEDs.
 */
#include "esp_attr.h"
#include "esp_log.h"
#include "mygpio.h"
#include "panther_led.h"
#include "driver/ledc.h"
#include "hal/gpio_ll.h"

#define TIMER_HZ   5000

#define LED_STATUS 5

#define RGB_LED_R_PIN 14
#define RGB_LED_B_PIN 12
#define RGB_LED_G_PIN 13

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
    [PANTHER_LED_1] = STRIP_0_PIN,
    [PANTHER_LED_2] = STRIP_1_PIN,
    [PANTHER_LED_3] = STRIP_2_PIN,
    [PANTHER_LED_4] = STRIP_3_PIN,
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

esp_err_t panther_led_init(void)
{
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
        return ret;
    }

    const int pins[] = {RGB_LED_R_PIN, RGB_LED_G_PIN, RGB_LED_B_PIN};
    for (uint8_t i = 0; i < 3; ++i) {               // Set ledc_channel_config for each RGB GPIO
        ret = set_ledc_channel(i, pins[i]);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to configure ledc channel (%d)", i);
            return ret;
        }
    }

    const int led_pins[] = {STRIP_0_PIN, STRIP_1_PIN, STRIP_2_PIN, STRIP_3_PIN};
    for (uint8_t i = 0; i < sizeof(led_pins)/sizeof(led_pins[0]); i++) { // Configure all led pins as outputs with our custom gpio library
        ret = mygpio_set_direction(led_pins[i], MYGPIO_MODE_OUTPUT);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to configure led strip led (%d)", i + 1);
            return ret;
        }
    }

    ret = mygpio_set_direction(LED_STATUS, MYGPIO_MODE_OUTPUT);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configurate led status blue");
        return ret;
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

esp_err_t IRAM_ATTR panther_led_status_set(bool state)
{
    gpio_ll_set_level(&GPIO, LED_STATUS, state);
    return ESP_OK;
}

esp_err_t panther_led_strip_set(panther_led_strip_id_e index, bool level)
{
    return mygpio_set_level(strip_led_map[index], level);
}
