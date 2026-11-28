add_library(libdevic_port_stm32 INTERFACE)

target_include_directories(libdevic_port_stm32 INTERFACE include)

target_sources(libdevic_port_stm32 INTERFACE
    src/gpio.c
    src/i2c.c
    src/time.c
)

target_link_libraries(libdevic_port_stm32 INTERFACE
    libdevic
    libopencm3
)
