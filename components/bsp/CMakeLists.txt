idf_component_register(
                SRCS
                    "src/panther.c"
                    "src/panther_led.c"
                    "src/panther_btn.c"

                INCLUDE_DIRS "include"
                PRIV_REQUIRES
                    driver
                    esp_driver_ledc
                    esp_hal_gpio
                    mygpio
                    mytimer)
