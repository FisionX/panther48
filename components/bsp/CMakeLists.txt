idf_component_register(
                SRCS
                    "src/panther.c"
                    "src/panther_led.c"
                    "src/panther_lcd.c"
                    "src/panther_btn.c"

                INCLUDE_DIRS "include"
                PRIV_REQUIRES
                    mygpio
                    mytimer)
