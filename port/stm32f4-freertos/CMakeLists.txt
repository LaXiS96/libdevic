add_library(libdevic_port_stm32f4_freertos INTERFACE)

target_include_directories(libdevic_port_stm32f4_freertos INTERFACE include)

target_sources(libdevic_port_stm32f4_freertos INTERFACE
    src/time.c
    src/sync.c
)

target_link_libraries(libdevic_port_stm32f4_freertos INTERFACE
    libdevic
    libopencm3
    freertos_kernel
)
