if(CONFIG_MYGPIO_BACKEND_DIRECT)     # Use Custom direct register access libraries
    if(IDF_TARGET STREQUAL "esp32")
        set(srcs "esp32/mygpio.c" "esp32/regs/regs.c")
    elseif(IDF_TARGET STREQUAL "esp32p4")
        set(srcs "esp32p4/mygpio.c")
    else()
        message(FATAL_ERROR "mygpio direct backend ${IDF_TARGET} is not supported")
    endif()
else()                                # Use Espressifs driver
    set(srcs "idf_gpio/mygpio.c")
endif()

idf_component_register(
    SRCS ${srcs}
    INCLUDE_DIRS "include"
    PRIV_REQUIRES esp_driver_gpio
)