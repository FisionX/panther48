#include "mygpio.h"
#include <stddef.h>
#include "esp_intr_alloc.h"
#include "regs/regs.h"

#define MYGPIO_PIN_COUNT 55
#define MYGPIO_BANK_WIDTH 32U
#define MYGPIO_BANK_BIT_MASK (MYGPIO_BANK_WIDTH - 1U)
#define MYGPIO_INTR_SOURCE 74

#define IS_PIN_INVALID(pin) ((pin) >= MYGPIO_PIN_COUNT)

typedef struct {
    intr_handler_t callback;
    void *ctx;
    intr_handle_t handle;
    volatile uint32_t *clear;
    uint32_t mask;
} mygpio_intr_t;

static mygpio_intr_t gpio_interrupts[MYGPIO_PIN_COUNT];

static inline void mygpio_output_enable(uint8_t pin, bool enable)
{
    uint32_t mask = 1UL << (pin & MYGPIO_BANK_BIT_MASK);
    if (enable == true) {
        volatile uint32_t *reg = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_ENABLE_W1TS : &MYGPIO_GPIO_ENABLE1_W1TS;
        *reg = mask;
        return;
    }

    volatile uint32_t *reg = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_ENABLE_W1TC : &MYGPIO_GPIO_ENABLE1_W1TC;
    *reg = mask;
}

static void mygpio_config_iomux(uint8_t pin, mygpio_mode_t mode)
{
    // Release the USB PHY pads before selecting their GPIO function.
    if (pin == MYGPIO_USB_USJ_DM_PIN || pin == MYGPIO_USB_USJ_DP_PIN) {
        MYGPIO_USB_USJ_CONF &= ~MYGPIO_USB_USJ_PAD_ENABLE;
    }

    if (pin == MYGPIO_USB_OTG_DM_PIN || pin == MYGPIO_USB_OTG_DP_PIN) {
        MYGPIO_USB_OTG_CONF &= ~MYGPIO_USB_OTG_PAD_ENABLE;
    }

    uint32_t mux = MYGPIO_IOMUX_PIN(pin) & ~(MYGPIO_IOMUX_FUNCTION_MASK | MYGPIO_IOMUX_SLEEP_SELECT |
                                     MYGPIO_IOMUX_INPUT_ENABLE | MYGPIO_IOMUX_PULLDOWN | MYGPIO_IOMUX_PULLUP);
    mux |= MYGPIO_IOMUX_GPIO_FUNCTION;
    if (mode == MYGPIO_MODE_INPUT) {
        mux |= MYGPIO_IOMUX_INPUT_ENABLE | MYGPIO_IOMUX_PULLUP;
    }

    MYGPIO_IOMUX_PIN(pin) = mux;
    MYGPIO_GPIO_FUNC_OUT_SEL(pin) = MYGPIO_GPIO_OUTPUT_SELECT;
    MYGPIO_GPIO_PIN(pin) &= ~MYGPIO_GPIO_PAD_DRIVER;
}

static void mygpio_isr(void *arg)
{
    mygpio_intr_t *intr = arg;
    *intr->clear = intr->mask;
    intr->callback(intr->ctx);
}

esp_err_t mygpio_set_direction(uint8_t pin, mygpio_mode_t mode)
{
    if (IS_PIN_INVALID(pin)) {
        return ESP_ERR_INVALID_ARG;
    }

    mygpio_output_enable(pin, false);
    mygpio_config_iomux(pin, mode);
    if (mode == MYGPIO_MODE_OUTPUT) {
        mygpio_output_enable(pin, true);
    }

    return ESP_OK;
}

esp_err_t mygpio_digital_write(uint8_t pin, bool state)
{
    if (pin >= MYGPIO_PIN_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t mask = 1UL << (pin & MYGPIO_BANK_BIT_MASK);

    if (state == true) {
        volatile uint32_t *reg = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_OUT_W1TS : &MYGPIO_GPIO_OUT1_W1TS;
        *reg = mask;
        return ESP_OK;
    }

    volatile uint32_t *reg = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_OUT_W1TC : &MYGPIO_GPIO_OUT1_W1TC;
    *reg = mask;

    return ESP_OK;
}

esp_err_t mygpio_get_level(uint8_t pin, bool *state)
{
    if (IS_PIN_INVALID(pin) || state == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t input = pin < MYGPIO_BANK_WIDTH ? MYGPIO_GPIO_IN : MYGPIO_GPIO_IN1;
    *state = (input & (1UL << (pin & MYGPIO_BANK_BIT_MASK))) != 0;
    return ESP_OK;
}

esp_err_t mygpio_set_intr(uint8_t pin, mygpio_intr_type_t type,
                          intr_handler_t cb, void *ctx)
{
    if (IS_PIN_INVALID(pin) || cb == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    mygpio_intr_t *intr = &gpio_interrupts[pin];
    if (intr->handle != NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    MYGPIO_GPIO_PIN(pin) &= ~MYGPIO_GPIO_INT_ENA_MASK;
    mygpio_set_direction(pin, MYGPIO_MODE_INPUT);
    intr->callback = cb;
    intr->ctx = ctx;
    intr->mask = 1UL << (pin & MYGPIO_BANK_BIT_MASK);
    intr->clear = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_STATUS_W1TC : &MYGPIO_GPIO_STATUS1_W1TC;
    volatile uint32_t *status = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_INTR0 : &MYGPIO_GPIO_INTR1_0;

    esp_err_t err = esp_intr_alloc_intrstatus(
        MYGPIO_INTR_SOURCE, ESP_INTR_FLAG_SHARED | ESP_INTR_FLAG_LEVEL1,
        (uint32_t)(uintptr_t)status, intr->mask, mygpio_isr, intr, &intr->handle);

    if (err != ESP_OK) {
        intr->callback = NULL;
        return err;
    }

    MYGPIO_GPIO_PIN(pin) = (MYGPIO_GPIO_PIN(pin) & ~MYGPIO_GPIO_INT_TYPE_MASK) | ((uint32_t)type << MYGPIO_GPIO_INT_TYPE_SHIFT);
    *intr->clear = intr->mask;
    MYGPIO_GPIO_PIN(pin) |= MYGPIO_GPIO_INTR0_ENABLE;
    return ESP_OK;
}
