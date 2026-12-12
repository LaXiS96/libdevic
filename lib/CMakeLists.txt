add_library(libdevic INTERFACE)
target_include_directories(libdevic INTERFACE include)
target_precompile_headers(libdevic INTERFACE
    <stdint.h>
    <stddef.h>
    <stdbool.h>
)

add_library(libdevic_blink INTERFACE)
target_sources(libdevic_blink INTERFACE src/device/blink.c)
target_link_libraries(libdevic_blink INTERFACE libdevic)

add_library(libdevic_ahtxx INTERFACE)
target_sources(libdevic_ahtxx INTERFACE src/device/ahtxx.c)
target_link_libraries(libdevic_ahtxx INTERFACE libdevic)

add_library(libdevic_bme280 INTERFACE)
target_sources(libdevic_bme280 INTERFACE src/device/bme280.c)
target_link_libraries(libdevic_bme280 INTERFACE libdevic BME280_SensorAPI)
target_compile_definitions(libdevic_bme280 INTERFACE BME280_INTF_RET_TYPE=int32_t)

add_library(libdevic_bme680 INTERFACE)
target_sources(libdevic_bme680 INTERFACE src/device/bme680.c)
target_link_libraries(libdevic_bme680 INTERFACE libdevic BME68x_SensorAPI)
target_compile_definitions(libdevic_bme680 INTERFACE BME68X_INTF_RET_TYPE=int32_t)

add_library(libdevic_ina226 INTERFACE)
target_sources(libdevic_ina226 INTERFACE src/device/ina226.c)
target_link_libraries(libdevic_ina226 INTERFACE libdevic)

add_library(libdevic_ydp420 INTERFACE)
target_sources(libdevic_ydp420 INTERFACE src/device/ydp420.c)
target_link_libraries(libdevic_ydp420 INTERFACE libdevic)
