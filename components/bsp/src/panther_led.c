#include "mygpio.h"
#include "panther_led.h"
#include "driver/ledc.h"

#define TIMER_HZ   5000

#define RGB_LED_STATUS 5

#define RGB_LED_R 14
#define RGB_LED_B 12
#define RGB_LED_G 13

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
    const ledc_timer_config_t timer = {         // Configure ledc timer config
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = TIMER_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };

    esp_err_t ret = ledc_timer_config(&timer);
    if (ret != ESP_OK) {
        goto exit;
    }

    const int pins[] = {RGB_LED_R, RGB_LED_G, RGB_LED_B};
    for (int i = 0; i < 3; ++i) {               // Set ledc_channel_config for each RGB GPIO
        ret = set_ledc_channel(i, pins[i]);
        if (ret != ESP_OK) {
            goto exit;
        }
    }

exit:
    return ret;
}

esp_err_t panther_led_rgb_set(uint8_t r, uint8_t g, uint8_t b)
{
    const uint8_t duties[] = {r, g, b};
    esp_err_t ret = ESP_OK;
    for (int i = 0; i < 3; ++i) {
        ret = set_duty(i, duties[i]);

        if (ret != ESP_OK) {
            return ret;
        }
    }

    return ESP_OK;
}

esp_err_t panther_led_status_set(bool state)
{
    return ESP_ERR_NOT_FINISHED; // TODO
}
