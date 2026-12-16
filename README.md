# Panther48 BSP Project

This project aims to teach firmware development with the use of the panther48 development
board, this project contains module examples with direct register access for the extensa
esp32 and RISCV.

## Documentation

Like most modern software, this project is meant to be browsed inside a GIT repository,
the readme markdown files will be opened automatically below like this README file.

## Architecture

```mermaid
flowchart TD
    Main["main"] --> App["app"]
    App --> BSP["bsp (board LEDs and buttons)"]
    App --> Timer["mytimer"]
    Timer --> TimerHal["timer_hal.c"]
    TimerHal --> TimerHardware["Timer hardware"]
    BSP --> GPIO

    subgraph MyGPIO["mygpio"]
        GPIO["mygpio.h"] -->|ESP32 direct| GPIOESP32["esp32/mygpio.c"]
        GPIOESP32 --> Regs["esp32/regs/regs.c (hardware abstraction)"]
        GPIO -->|ESP32-P4 direct| GPIOP4["esp32p4/mygpio.c"]
        GPIOP4 --> RegsP4["esp32p4/regs/regs.h"]
        GPIO -->|ESP-IDF backend| ESPIDF["idf_gpio/mygpio.c"]
    end

    Regs --> GPIOHardware["GPIO hardware"]
    RegsP4 --> GPIOHardware
    ESPIDF --> Driver["ESP-IDF GPIO driver"]
    Driver --> GPIOHardware
```

## Coding rules

TODO: specify the folder structure `src/`, `include`, `priv_include`, `priv_src`, etc and how to
configure them in `CMakeLists.txt`.

This project does not use `else` statements, it uses explicit comparison `statement == false` instead of
`!statement`, the naming for each function or type has the format `<component>_<module>_<action>` eg:
for a function in the panther bsp module to turn on a led goes like `panther_led_on(led_idx)` this helps with
the redability of the code and makes it easy to track which file does the function comes from without relying on
the linter, also it's recommended to use helper static functions and keep them at the begining of the file.
