# esp32 port of mygpio gpio library

This port implements `mygpio.h` using direct ESP32 GPIO and IO MUX register access, with ESP-IDF allocating interrupts. Use pins available on your ESP32 board.

- Interrupt configuration accepts GPIOs 0-19, 21-23, 25-27, and 32-39, as listed in the IO MUX address table. GPIOs 34-39 are input-only and need external pull resistors; interrupt inputs below GPIO 34 enable the internal pull-up.
- Interrupt setup selects IO MUX GPIO function 2, enables the input buffer, and disables pull-down and sleep selection. Rising, falling, and either-edge triggers are supported.
- Interrupts use `ETS_GPIO_INTR_SOURCE` with shared level-1 ESP-IDF allocation and route to the CPU selected by the allocator. GPIOs 0-31 and 32-39 use separate status banks; each handler checks and clears its pin's pending bit before invoking the callback.
- The current direction, write, and read functions use only the first 32-bit register bank. `mygpio_digital_write()` modifies output enable rather than the output latch, so it does not currently provide the high/low behavior described by the common API. These functions also use a different pin validation path from interrupt setup.

See the [component README](../README.md) for the common API and usage example; the limitations above apply to this port.
