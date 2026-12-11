/**
 * @file panther_lcd.h
 * @brief Panther board OLED display API (128x64, I2C).
 * @note Drawing functions only modify a RAM framebuffer, call
 *       panther_lcd_update() to send it to the display.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PANTHER_LCD_WIDTH  128
#define PANTHER_LCD_HEIGHT 64

#define PANTHER_LCD_TEXT_ROWS 8   // one text row per 8-pixel page
#define PANTHER_LCD_TEXT_COLS 21  // 6-pixel wide characters

/**
 * @brief Start the I2C bus, detect the display and leave it blank.
 * @return ESP_OK on success, ESP_ERR_INVALID_STATE if already initialized,
 *         or the error returned by the I2C driver.
 */
esp_err_t panther_lcd_init(void);

/**
 * @brief Turn off every pixel of the framebuffer.
 * @return ESP_OK on success, ESP_ERR_INVALID_STATE if not initialized.
 */
esp_err_t panther_lcd_clear(void);

/**
 * @brief Set one pixel of the framebuffer.
 * @param x Column, 0 to PANTHER_LCD_WIDTH - 1.
 * @param y Row, 0 to PANTHER_LCD_HEIGHT - 1.
 * @param on true to turn the pixel on, false to turn it off.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if out of range,
 *         ESP_ERR_INVALID_STATE if not initialized.
 */
esp_err_t panther_lcd_set_pixel(uint8_t x, uint8_t y, bool on);

/**
 * @brief Write text into the framebuffer with a 5x7 font.
 * @param x Starting column in pixels, 0 to PANTHER_LCD_WIDTH - 1.
 * @param row Text row, 0 to PANTHER_LCD_TEXT_ROWS - 1.
 * @param text Null terminated string.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if out of range or text is
 *         NULL, ESP_ERR_INVALID_STATE if not initialized.
 */
esp_err_t panther_lcd_draw_text(uint8_t x, uint8_t row, const char *text);

/**
 * @brief Send the whole framebuffer to the display.
 * @return ESP_OK on success, ESP_ERR_INVALID_STATE if not initialized,
 *         or the error returned by the I2C driver.
 */
esp_err_t panther_lcd_update(void);

#ifdef __cplusplus
}
#endif