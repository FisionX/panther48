/**
 * @file mygpio.c
 * @details Top level source file for mygpio library
 * @author Fernando R. Jacobo
 */
#include <stddef.h>
#include "mygpio.h"
#include "esp_intr_alloc.h"
#include "regs/regs.h"

#define MYGPIO_BANK_WIDTH 32U
#define MYGPIO_BANK_BIT_MASK (MYGPIO_BANK_WIDTH - 1U)
#define MYGPIO_FIRST_INPUT_ONLY_PIN 34

#define IS_PIN_INVALID(pin) ((pin) >= MYGPIO_PIN_COUNT || mygpio_iomux_addr[pin] == 0)

/**
 * @brief Per-pin interrupt state containing the callback, context, allocation
 * handle, status and clear register pointers, and pin bit mask.
 */
typedef struct {
    intr_handler_t callback;
    void *ctx;
    intr_handle_t handle;
    volatile uint32_t *status;
    volatile uint32_t *clear;
    uint32_t mask;
} mygpio_intr_t;

static mygpio_intr_t gpio_interrupts[MYGPIO_PIN_COUNT];

static void mygpio_output_enable(uint8_t pin, bool enable)
{
    uint32_t mask = 1UL << (pin & MYGPIO_BANK_BIT_MASK);
    if (enable) {
        volatile uint32_t *reg = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_ENABLE_W1TS : &MYGPIO_GPIO_ENABLE1_W1TS;
        *reg = mask;
        return;
    }

    volatile uint32_t *reg = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_ENABLE_W1TC : &MYGPIO_GPIO_ENABLE1_W1TC;
    *reg = mask;
}

/**
 * @brief Clear a pending pin interrupt and invoke its callback.
 *
 * @param arg Pointer to the pin's mygpio_intr_t state.
 */
static void mygpio_isr(void *arg)
{
    mygpio_intr_t *intr = arg;
    if (*intr->status & intr->mask) {
        *intr->clear = intr->mask;
        intr->callback(intr->ctx);
    }
}

/**
 * @brief Disable pin interrupts and output, and initialize interrupt registers.
 *
 * @param pin GPIO pin to configure.
 * @param[out] intr Interrupt state whose register pointers and mask are filled.
 */
static void fill_interrupt(uint8_t pin, mygpio_intr_t *intr)
{
    MYGPIO_GPIO_PIN(pin) &= ~MYGPIO_GPIO_INT_ENA_MASK;
    mygpio_output_enable(pin, false);
    intr->mask = 1UL << (pin & MYGPIO_BANK_BIT_MASK);

    intr->status = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_STATUS : &MYGPIO_GPIO_STATUS1;
    intr->clear = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_STATUS_W1TC : &MYGPIO_GPIO_STATUS1_W1TC;
}

/**
 * @brief Set a GPIO pin to output or input with pullup enabled.
 *
 * @param pin GPIO pin to configure.
 * @param mode MYGPIO_MODE_OUTPUT for output; other values select input.
 * @return ESP_OK on success or ESP_ERR_INVALID_ARG for an invalid pin
 *         or an output request on an input-only pin.
 */
esp_err_t mygpio_set_direction(uint8_t pin, mygpio_mode_t mode)
{
    if (IS_PIN_INVALID(pin)) {
        return ESP_ERR_INVALID_ARG;
    }

    if (mode == MYGPIO_MODE_OUTPUT) {
        if (pin >= MYGPIO_FIRST_INPUT_ONLY_PIN) {
            return ESP_ERR_INVALID_ARG;
        }
        mygpio_output_enable(pin, true);
        return ESP_OK;
    }

    mygpio_output_enable(pin, false);
    uint32_t mux = MYGPIO_IOMUX_PIN(pin) & ~(MYGPIO_IOMUX_PULLDOWN | MYGPIO_IOMUX_SLEEP_SELECT);
    MYGPIO_IOMUX_PIN(pin) = mux | MYGPIO_IOMUX_INPUT_ENABLE |
                           (pin < MYGPIO_FIRST_INPUT_ONLY_PIN ? MYGPIO_IOMUX_PULLUP : 0);

    return ESP_OK;
}

/**
 * @brief Set a GPIO pin's output level.
 *
 * @param pin GPIO pin to update.
 * @param state True for high, false for low.
 * @return ESP_OK on success or ESP_ERR_INVALID_ARG for an invalid pin.
 */
esp_err_t mygpio_set_level(uint8_t pin, bool state)
{
    if (IS_PIN_INVALID(pin) || pin >= MYGPIO_FIRST_INPUT_ONLY_PIN) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t mask = 1UL << (pin & MYGPIO_BANK_BIT_MASK);
    if (state) {
        volatile uint32_t *reg = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_OUT_W1TS : &MYGPIO_GPIO_OUT1_W1TS;
        *reg = mask;
        return ESP_OK;
    }

    volatile uint32_t *reg = pin < MYGPIO_BANK_WIDTH ? &MYGPIO_GPIO_OUT_W1TC : &MYGPIO_GPIO_OUT1_W1TC;
    *reg = mask;
    return ESP_OK;
}

/**
 * @brief Configure a GPIO input and register its edge interrupt callback.
 *
 * @param pin GPIO pin to configure.
 * @param type Rising, falling, or any-edge interrupt trigger.
 * @param cb Non-NULL callback invoked in interrupt context.
 * @param ctx User context passed to the callback.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG for an invalid pin, trigger,
 *         or NULL callback, ESP_ERR_INVALID_STATE if the pin already has an
 *         interrupt registered, or an error returned by esp_intr_alloc().
 */
esp_err_t mygpio_set_intr(uint8_t pin, mygpio_intr_type_t type,
                          intr_handler_t cb, void *ctx)
{
    if (IS_PIN_INVALID(pin) || cb == NULL ||
        type < MYGPIO_INTR_RISING || type > MYGPIO_INTR_ANYEDGE) {
        return ESP_ERR_INVALID_ARG;
    }

    mygpio_intr_t *intr = &gpio_interrupts[pin];
    if (intr->handle != NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    fill_interrupt(pin, intr);

    // Select GPIO input mode, disable pulldown and sleep selection, and enable
    // the pullup on pins that support it while preserving other IOMUX settings.
    uint32_t mux = MYGPIO_IOMUX_PIN(pin) & ~(MYGPIO_IOMUX_FUNCTION_MASK | MYGPIO_IOMUX_PULLDOWN |
                                           MYGPIO_IOMUX_SLEEP_SELECT);
    MYGPIO_IOMUX_PIN(pin) = mux | MYGPIO_IOMUX_GPIO_FUNCTION | MYGPIO_IOMUX_INPUT_ENABLE |
                           (pin < MYGPIO_FIRST_INPUT_ONLY_PIN ? MYGPIO_IOMUX_PULLUP : 0);

    intr->callback = cb;
    intr->ctx = ctx;
    esp_err_t err = esp_intr_alloc(MYGPIO_GPIO_INTR_SOURCE,
                                   ESP_INTR_FLAG_SHARED | ESP_INTR_FLAG_LEVEL1,
                                   mygpio_isr, intr, &intr->handle);
    if (err != ESP_OK) {
        intr->callback = NULL;
        return err;
    }

    MYGPIO_GPIO_PIN(pin) = (MYGPIO_GPIO_PIN(pin) & ~MYGPIO_GPIO_INT_TYPE_MASK) |
                           ((uint32_t)type << MYGPIO_GPIO_INT_TYPE_SHIFT);
    *intr->clear = intr->mask;
    MYGPIO_GPIO_PIN(pin) |= esp_intr_get_cpu(intr->handle) == 0
                               ? MYGPIO_GPIO_CPU0_INTR_ENABLE
                               : MYGPIO_GPIO_CPU1_INTR_ENABLE;
    return ESP_OK;
}

/**
 * @brief Read a GPIO pin's input level.
 *
 * @param pin GPIO pin to read.
 * @param[out] state Non-NULL pointer receiving true for high or false for low.
 * @return ESP_OK on success or ESP_ERR_INVALID_ARG for an invalid pin.
 */
esp_err_t mygpio_get_level(uint8_t pin, bool *state)
{
    if (IS_PIN_INVALID(pin) || state == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t input = pin < MYGPIO_BANK_WIDTH ? MYGPIO_GPIO_IN : MYGPIO_GPIO_IN1;
    *state = (input & (1UL << (pin & MYGPIO_BANK_BIT_MASK))) != 0;

    return ESP_OK;
}
