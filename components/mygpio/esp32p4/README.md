# esp32p4 port of mygpio gpio library

This port implements `mygpio.h` using direct ESP32-P4 GPIO and IO MUX register access, with ESP-IDF allocating interrupts. It accepts GPIO numbers 0–54; use pins available on the esp32p4.

- GPIOs 0–31 use the first register bank; GPIOs 32–54 use the second. Output writes and enables use write-one-to-set/clear registers without modifying other pins.
- Direction changes select the GPIO IO MUX function, route the GPIO output signal, disable sleep selection, and configure push-pull operation. Inputs enable the input buffer and internal pull-up; outputs disable both pull resistors.
- Configuring GPIOs 24/25 releases the USB Serial/JTAG PHY pads; GPIOs 26/27 release the USB OTG PHY pads. Using these pins as GPIO takes them away from the corresponding USB interface.
- Interrupts use GPIO interrupt source 74, shared level-1 ESP-IDF allocation, and bank-specific status registers. Each handler clears its pin's pending bit before invoking the callback.

See the [component README](../README.md) for the API and usage example.
