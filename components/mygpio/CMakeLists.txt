idf_component_register(
            SRCS
                "esp32/mygpio.c"
                "esp32/regs/regs.c"
                INCLUDE_DIRS "include"
                PRIV_REQUIRES esp_driver_gpio)
