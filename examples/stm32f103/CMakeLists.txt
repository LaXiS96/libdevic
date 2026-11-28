set(OPENCM3_DIR ${CMAKE_CURRENT_SOURCE_DIR}/libopencm3)
set(OPENCM3_TARGETS stm32/f1)
set(OPENCM3_FAMILY STM32F1)
set(OPENCM3_DEVICE STM32F103C8T6)

include(cmake/libopencm3.cmake)

add_subdirectory(
    ${CMAKE_CURRENT_SOURCE_DIR}/../../port/stm32
    ${CMAKE_CURRENT_BINARY_DIR}/port/stm32
)

add_executable(examples_stm32f103
    main.c
    libopencm3/tests/shared/trace.c
    libopencm3/tests/shared/trace_stdio.c
)

# Find some of these in the build log after GENLNK (linker script generation)
# Also reference libopencm3/lib/<family>/Makefile
set(FLAGS
    -mcpu=cortex-m3
    -mthumb
    -msoft-float
    -specs=nano.specs
    -specs=nosys.specs
    # -flto
    -ffunction-sections
    -fdata-sections
)

target_compile_options(examples_stm32f103 PRIVATE
    ${FLAGS}
    -Og
    -g
    # -fno-builtin
    -Wall
)

target_link_options(examples_stm32f103 PRIVATE
    ${FLAGS}
    -nostartfiles
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/examples_stm32f103.map,--print-memory-usage"
    -Wl,--gc-sections
)

target_link_libraries(examples_stm32f103 PRIVATE
    libopencm3
    libdevic_port_stm32
    libdevic_ahtxx
    libdevic_bme280
    libdevic_bme680
)

target_compile_definitions(examples_stm32f103 PRIVATE
    BME280_32BIT_ENABLE
    BME68X_DO_NOT_USE_FPU
)

set_target_properties(examples_stm32f103 PROPERTIES
    SUFFIX ".elf"
)

add_custom_target(examples_stm32f103_flash
    COMMAND openocd -f "${CMAKE_CURRENT_SOURCE_DIR}/openocd.cfg" -c "program $<TARGET_FILE:examples_stm32f103> verify reset exit"
)
