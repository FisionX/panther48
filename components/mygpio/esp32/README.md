# esp32 port of mygpio gpio library

This port implements `mygpio.h` using direct ESP32 GPIO and IO MUX register access, with ESP-IDF allocating interrupts. Use pins available on your ESP32 board.

- Interrupt configuration accepts GPIOs 0-19, 21-23, 25-27, and 32-39, as listed in the IO MUX address table. GPIOs 34-39 are input-only and need external pull resistors; interrupt inputs below GPIO 34 enable the internal pull-up.
- Interrupt setup selects IO MUX GPIO function 2, enables the input buffer, and disables pull-down and sleep selection. Rising, falling, and either-edge triggers are supported.
- Interrupts use GPIO source 22 with shared level-1 ESP-IDF allocation and route to the CPU selected by the allocator. Each handler checks and clears its pin's pending bit before invoking the callback.
- Direction, level, and interrupt operations select the register bank for GPIOs 0-31 or 32-39. Output direction and `mygpio_set_level()` are available on supported pins through GPIO 33.

See the [component README](../README.md) for the common API and usage example; the limitations above apply to this port.
