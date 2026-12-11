/** @file app.c
 *  @details Application behavior: 
 *           SW1 toggles the selected LED, SW2 selects the next one
 *           (LED 1-4, then RGB red, green and blue). An RGB channel that is on
 *           sweeps 0 -> 255 -> 0.
 *  @note Utilization of bsp files to test all components ("Normal" LEDS, RGB LEDS, SW1 & SW2)
 */
#include <stdbool.h>
#include <stdint.h>
#include "app.h"
#include "panther.h"
#include "panther_led.h"
#include "panther_btn.h"
#include "mytimer.h"
#include "esp_attr.h"
#include "esp_log.h"

#define APP_TIMER_ID       0u
#define APP_TICK_US        10000u  // 10 ms base tick
#define APP_SWEEP_STEP     5u      // 0 -> 255 -> 0 takes ~1 s at 10 ms per step
#define APP_SWEEP_MAX      255u
#define APP_DEBOUNCE_TICKS 3u      // reading must hold 30 ms to count

/** @brief Every LED that SW2 can select, in selection order. */
typedef enum {
    APP_SEL_LED_1 = PANTHER_LED_STRIP_1,
    APP_SEL_LED_2 = PANTHER_LED_STRIP_2,
    APP_SEL_LED_3 = PANTHER_LED_STRIP_3,
    APP_SEL_LED_4 = PANTHER_LED_STRIP_4,
    APP_SEL_RGB_R,
    APP_SEL_RGB_G,
    APP_SEL_RGB_B,
    APP_SEL_COUNT
} app_sel_e;

/** @brief Debounce state of one button. */
typedef struct {
    panther_btn_index_e idx;
    bool stable;    // debounced state, true while pressed
    uint8_t count;  // ticks the raw reading has differed from stable
} app_btn_t;

static const char TAG[] = "app";

static const char *const sel_names[APP_SEL_COUNT] = {
    [APP_SEL_LED_1] = "led 1",
    [APP_SEL_LED_2] = "led 2",
    [APP_SEL_LED_3] = "led 3",
    [APP_SEL_LED_4] = "led 4",
    [APP_SEL_RGB_R] = "rgb red",
    [APP_SEL_RGB_G] = "rgb green",
    [APP_SEL_RGB_B] = "rgb blue",
};

// Written by the timer ISR, so it lives in internal RAM like mytimer's context.
static DRAM_ATTR volatile bool tick_flag;

static app_sel_e selected;
static bool sel_on[APP_SEL_COUNT];
static uint16_t sweep_level;
static bool sweep_up = true;

/**
 * @brief mytimer callback, runs inside the ISR: only signal the main loop.
 * @return Always ESP_OK, otherwise mytimer stops the timer.
 */
static esp_err_t IRAM_ATTR app_tick_cb(void)
{
    tick_flag = true;
    return ESP_OK;
}

static void app_check(esp_err_t ret, const char *what)
{
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "%s failed: %s", what, esp_err_to_name(ret));
    }
}

/**
 * @brief Sample a button once per tick.
 * @return true only once per press, when the debounced state goes to pressed.
 */
static bool app_btn_pressed(app_btn_t *btn)
{
    bool raw = panther_btn_get(btn->idx);
    if (raw == btn->stable) {
        btn->count = 0;
        return false;
    }

    btn->count++;
    if (btn->count < APP_DEBOUNCE_TICKS) {
        return false;
    }

    btn->count = 0;
    btn->stable = raw;
    return raw;
}

static bool app_rgb_active(void)
{
    return sel_on[APP_SEL_RGB_R] || sel_on[APP_SEL_RGB_G] || sel_on[APP_SEL_RGB_B];
}

// Every RGB channel that is on follows the sweep, the others stay at 0.
static void app_rgb_apply(void)
{
    uint8_t r = sel_on[APP_SEL_RGB_R] ? sweep_level : 0;
    uint8_t g = sel_on[APP_SEL_RGB_G] ? sweep_level : 0;
    uint8_t b = sel_on[APP_SEL_RGB_B] ? sweep_level : 0;

    app_check(panther_led_rgb_set(r, g, b), "rgb led");
}

// Triangle wave: 0 -> APP_SWEEP_MAX -> 0 in APP_SWEEP_STEP increments.
static void app_sweep_step(void)
{
    if (sweep_up) {
        sweep_level += APP_SWEEP_STEP;
        if (sweep_level >= APP_SWEEP_MAX) {
            sweep_level = APP_SWEEP_MAX;
            sweep_up = false;
        }
        return;
    }

    if (sweep_level <= APP_SWEEP_STEP) {
        sweep_level = 0;
        sweep_up = true;
        return;
    }

    sweep_level -= APP_SWEEP_STEP;
}

static void app_toggle_selected(void)
{
    sel_on[selected] = (sel_on[selected] == false);
    ESP_LOGI(TAG, "SW1: %s %s", sel_names[selected], sel_on[selected] ? "on" : "off");

    if (selected >= APP_SEL_RGB_R) {
        app_rgb_apply();
        return;
    }

    app_check(panther_led_strip_set((panther_led_strip_id_e)selected,
                                    sel_on[selected]), "strip led");
}

static void app_select_next(void)
{
    selected = (selected + 1) % APP_SEL_COUNT;
    ESP_LOGI(TAG, "SW2: selected %s", sel_names[selected]);
}

/**
 * @brief Superloop paced by mytimer. Never returns.
 */
static void app_loop(void)
{
    app_btn_t sw1 = { .idx = PANTHER_BTN_1 };
    app_btn_t sw2 = { .idx = PANTHER_BTN_2 };

    for (;;) {
        if (tick_flag == false) {
            continue;
        }
        tick_flag = false;

        if (app_btn_pressed(&sw1)) {
            app_toggle_selected();
        }

        if (app_btn_pressed(&sw2)) {
            app_select_next();
        }

        if (app_rgb_active()) {
            app_sweep_step();
            app_rgb_apply();
        }
    }
}

esp_err_t app_init(void)
{
    esp_err_t ret = panther_init();
    if (ret != ESP_OK) {
        return ret;
    }

    ret = mytimer_init(APP_TIMER_ID, app_tick_cb);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = mytimer_start_periodic(APP_TIMER_ID, APP_TICK_US);
    if (ret != ESP_OK) {
        return ret;
    }

    ESP_LOGI(TAG, "test running, selected %s", sel_names[selected]);
    app_loop();

    return ESP_OK; // not reached
}