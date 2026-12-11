/**
 * @file panther_lcd.c
 * @details OLED display module of the panther.
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include "panther_lcd.h"
#include "esp_log.h"
#include "driver/i2c_master.h"

#define LCD_SDA_PIN        21
#define LCD_SCL_PIN        22
#define LCD_I2C_PORT       I2C_NUM_0
#define LCD_I2C_ADDR       0x3C
#define LCD_I2C_HZ         400000
#define LCD_I2C_TIMEOUT_MS 100

#define LCD_PAGES   (PANTHER_LCD_HEIGHT / 8)
#define LCD_FB_SIZE (PANTHER_LCD_WIDTH * LCD_PAGES)

// First byte of every SSD1306 I2C transfer: commands or display data follow.
#define LCD_CTRL_CMD  0x00
#define LCD_CTRL_DATA 0x40

#define LCD_CMD_BUF_MAX 32

#define LCD_FONT_W     5
#define LCD_CHAR_W     (LCD_FONT_W + 1)  // one blank column between characters
#define LCD_FONT_FIRST '1'
#define LCD_FONT_LAST  '4'

static const char TAG[] = "panther_lcd";

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t dev;
static bool initialized;

// Byte 0 holds the control byte and bytes 1.. hold the framebuffer,
// so a whole frame goes out in a single I2C transfer.
static uint8_t tx_buf[1 + LCD_FB_SIZE];
static uint8_t *const framebuffer = &tx_buf[1];

// SSD1306 power-up sequence for a 128x64 panel with internal charge pump.
static const uint8_t init_cmds[] = {
    0xAE,       // display off
    0xD5, 0x80, // clock divide ratio
    0xA8, 0x3F, // multiplex ratio: 64 rows
    0xD3, 0x00, // display offset: 0
    0x40,       // start line: 0
    0x8D, 0x14, // charge pump on
    0x20, 0x00, // horizontal addressing mode
    0xA1,       // segment remap: column 127 is SEG0
    0xC8,       // COM scan direction: remapped
    0xDA, 0x12, // COM pins configuration
    0x81, 0xCF, // contrast
    0xD9, 0xF1, // pre-charge period
    0xDB, 0x40, // VCOMH deselect level
    0xA4,       // output follows RAM
    0xA6,       // normal (not inverted)
    0xAF,       // display on
};

// 5x7 pixels font drawin each column with one byte, asigning hex values to each
// character to write on the oled screen.
static const uint8_t font_digits[LCD_DIGIT_LAST - LCD_DIGIT_FIRST + 1][LCD_FONT_W] = {
    { 0x00, 0x42, 0x7F, 0x40, 0x00 }, // '1'
    { 0x42, 0x61, 0x51, 0x49, 0x46 }, // '2'
    { 0x21, 0x41, 0x45, 0x4B, 0x31 }, // '3'
    { 0x18, 0x14, 0x12, 0x7F, 0x10 }, // '4'
};

static const uint8_t font_letters['Z' - 'A' + 1][LCD_FONT_W] = {
    { 0x7E, 0x09, 0x09, 0x09, 0x7E }, // 'A'
    { 0x7F, 0x49, 0x49, 0x49, 0x36 }, // 'B'
    { 0x3E, 0x41, 0x41, 0x41, 0x22 }, // 'C'
    { 0x7F, 0x41, 0x41, 0x41, 0x3E }, // 'D'
    { 0x7F, 0x49, 0x49, 0x49, 0x41 }, // 'E'
    { 0x7F, 0x09, 0x09, 0x09, 0x01 }, // 'F'
    { 0x3E, 0x41, 0x49, 0x49, 0x7A }, // 'G'
    { 0x7F, 0x08, 0x08, 0x08, 0x7F }, // 'H'
    { 0x00, 0x41, 0x7F, 0x41, 0x00 }, // 'I'
    { 0x20, 0x40, 0x41, 0x3F, 0x01 }, // 'J'
    { 0x7F, 0x08, 0x14, 0x22, 0x41 }, // 'K'
    { 0x7F, 0x40, 0x40, 0x40, 0x40 }, // 'L'
    { 0x7F, 0x02, 0x0C, 0x02, 0x7F }, // 'M'
    { 0x7F, 0x04, 0x08, 0x10, 0x7F }, // 'N'
    { 0x3E, 0x41, 0x41, 0x41, 0x3E }, // 'O'
    { 0x7F, 0x09, 0x09, 0x09, 0x06 }, // 'P'
    { 0x3E, 0x41, 0x51, 0x21, 0x5E }, // 'Q'
    { 0x7F, 0x09, 0x19, 0x29, 0x46 }, // 'R'
    { 0x46, 0x49, 0x49, 0x49, 0x31 }, // 'S'
    { 0x01, 0x01, 0x7F, 0x01, 0x01 }, // 'T'
    { 0x3F, 0x40, 0x40, 0x40, 0x3F }, // 'U'
    { 0x1F, 0x20, 0x40, 0x20, 0x1F }, // 'V'
    { 0x3F, 0x40, 0x38, 0x40, 0x3F }, // 'W'
    { 0x63, 0x14, 0x08, 0x14, 0x63 }, // 'X'
    { 0x03, 0x04, 0x78, 0x04, 0x03 }, // 'Y'
    { 0x61, 0x51, 0x49, 0x45, 0x43 }, // 'Z'
};

// Drawn for space and for any character outside the font.
static const uint8_t font_blank[LCD_FONT_W] = { 0 };

static esp_err_t panther_lcd_send_cmds(const uint8_t *cmds, size_t len)
{
    uint8_t buf[1 + LCD_CMD_BUF_MAX];

    if (len > LCD_CMD_BUF_MAX) {
        return ESP_ERR_INVALID_SIZE;
    }

    buf[0] = LCD_CTRL_CMD;
    memcpy(&buf[1], cmds, len);

    return i2c_master_transmit(dev, buf, len + 1, LCD_I2C_TIMEOUT_MS);
}

// Maps characters to their corresponding array element.
static const uint8_t *panther_lcd_glyph(char c)
{
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');
    }

    if (c >= 'A' && c <= 'Z') {
        return font_letters[c - 'A'];
    }

    if (c >= LCD_DIGIT_FIRST && c <= LCD_DIGIT_LAST) {
        return font_digits[c - LCD_DIGIT_FIRST];
    }

    return font_blank;
}

esp_err_t panther_lcd_init(void)
{
    if (initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    const i2c_master_bus_config_t bus_cfg = {
        .i2c_port = LCD_I2C_PORT,
        .sda_io_num = LCD_SDA_PIN,
        .scl_io_num = LCD_SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false, // board has 10k pull-ups (R17, R18)
    };

    esp_err_t ret = i2c_new_master_bus(&bus_cfg, &bus);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create I2C bus");
        return ret;
    }

    ret = i2c_master_probe(bus, LCD_I2C_ADDR, LCD_I2C_TIMEOUT_MS);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "No display found at 0x%02X", LCD_I2C_ADDR);
        i2c_del_master_bus(bus);
        return ret;
    }

    const i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = LCD_I2C_ADDR,
        .scl_speed_hz = LCD_I2C_HZ,
    };

    ret = i2c_master_bus_add_device(bus, &dev_cfg, &dev);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add display to the I2C bus");
        i2c_del_master_bus(bus);
        return ret;
    }

    ret = panther_lcd_send_cmds(init_cmds, sizeof(init_cmds));
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send init sequence");
        return ret;
    }

    initialized = true;

    ret = panther_lcd_clear();
    if (ret != ESP_OK) {
        return ret;
    }

    return panther_lcd_update();
}

esp_err_t panther_lcd_clear(void)
{
    if (initialized == false) {
        return ESP_ERR_INVALID_STATE;
    }

    memset(framebuffer, 0, LCD_FB_SIZE);
    return ESP_OK;
}

esp_err_t panther_lcd_set_pixel(uint8_t x, uint8_t y, bool on)
{
    if (initialized == false) {
        return ESP_ERR_INVALID_STATE;
    }

    if (x >= PANTHER_LCD_WIDTH || y >= PANTHER_LCD_HEIGHT) {
        return ESP_ERR_INVALID_ARG;
    }

    // Each byte is a vertical column of 8 pixels inside one page.
    uint16_t idx = x + (y / 8) * PANTHER_LCD_WIDTH;
    uint8_t mask = 1u << (y % 8);

    if (on) {
        framebuffer[idx] |= mask;
        return ESP_OK;
    }

    framebuffer[idx] &= (uint8_t)~mask;
    return ESP_OK;
}

esp_err_t panther_lcd_draw_text(uint8_t x, uint8_t row, const char *text)
{
    if (initialized == false) {
        return ESP_ERR_INVALID_STATE;
    }

    if (text == NULL || x >= PANTHER_LCD_WIDTH || row >= PANTHER_LCD_TEXT_ROWS) {
        return ESP_ERR_INVALID_ARG;
    }

    // A text row is exactly one page, so glyph columns map to framebuffer bytes.
    uint8_t *page = &framebuffer[row * PANTHER_LCD_WIDTH];

    for (; *text != '\0'; text++) {
        if (x + LCD_CHAR_W > PANTHER_LCD_WIDTH) {
            return ESP_OK; // cut the rest of the text
        }

        memcpy(&page[x], panther_lcd_glyph(*text), LCD_FONT_W);
        page[x + LCD_FONT_W] = 0x00;
        x += LCD_CHAR_W;
    }

    return ESP_OK;
}

esp_err_t panther_lcd_update(void)
{
    if (initialized == false) {
        return ESP_ERR_INVALID_STATE;
    }

    // Write window: every column and every page.
    static const uint8_t window[] = {
        0x21, 0, PANTHER_LCD_WIDTH - 1, // column address range
        0x22, 0, LCD_PAGES - 1,         // page address range
    };

    esp_err_t ret = panther_lcd_send_cmds(window, sizeof(window));
    if (ret != ESP_OK) {
        return ret;
    }

    tx_buf[0] = LCD_CTRL_DATA;
    return i2c_master_transmit(dev, tx_buf, sizeof(tx_buf), LCD_I2C_TIMEOUT_MS);
}   