/**
 * @file panther_lcd.c
 * @details OLED display module of the Panther BSP: SSD1306 over I2C.
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "panther_lcd.h"
#include "esp_log.h"
#include "driver/i2c_master.h"