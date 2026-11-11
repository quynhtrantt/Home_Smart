cmake_minimum_required(VERSION 3.16)

# This directory can be built directly, or used as the main component of a
# parent ESP-IDF project.
if(COMMAND idf_component_register)
    idf_component_register(
        SRCS
            "main.c"
            "app/smart_home_app.c"
            "bsp/board.c"
            "bsp/bsp_gpio.c"
            "bsp/bsp_dht.c"
            "bsp/bsp_lcd.c"
            "bsp/bsp_uart.c"
            "driver/gpio_drv.c"
            "driver/dht11_drv.c"
            "driver/lcd_i2c_drv.c"
        INCLUDE_DIRS "." "app" "bsp" "driver"
        REQUIRES driver esp_timer
    )
else()
    set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}")
    include($ENV{IDF_PATH}/tools/cmake/project.cmake)
    project(esp32_smart_home)
endif()
