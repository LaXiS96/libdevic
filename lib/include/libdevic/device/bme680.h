#pragma once

#include <libdevic.h>
#include <libdevic/vendor/BME68x_SensorAPI.h>

typedef struct
{
    devic_i2c_t *i2c;

    /** SDO: low = 0x76, high = 0x77 */
    uint8_t address;

    struct bme68x_dev api_dev;
    /** Measurement duration in microseconds */
    uint32_t meas_dur;
    /** Last API result code */
    int8_t api_result;
} devic_bme680_t;

devic_err_t devic_bme680_init(devic_bme680_t *dev);
devic_err_t devic_bme680_measure(devic_bme680_t *dev, struct bme68x_data *data, uint8_t *new_fields);
