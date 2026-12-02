cmake_minimum_required(VERSION 3.16)

if(COMMAND idf_component_register)
    idf_component_register(
        SRCS
            "app/app_main.c"
            "app/app_control.c"
            "app/app_button.c"
            "app/app_dht.c"
            "app/app_gas.c"
            "app/app_lcd.c"
            "app/app_uart.c"
            "bsp/bsp_gpio.c"
            "bsp/bsp_dht.c"
            "bsp/bsp_gas.c"
            "bsp/bsp_lcd.c"
            "bsp/bsp_uart.c"
            "driver/device/gpio_drv.c"
            "driver/component/mq2_drv.c"
            "driver/component/dht11_drv.c"
            "driver/component/lcd_i2c_drv.c"
            "driver/component/uart_drv.c"
        INCLUDE_DIRS
            "app"
            "bsp"
            "driver/device"
            "driver/component"
        REQUIRES driver esp_timer esp_adc
        REQUIRED_IDF_TARGETS esp32
    )
else()
    set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}")
    include($ENV{IDF_PATH}/tools/cmake/project.cmake)
    project(esp32_smart_home)
endif()
