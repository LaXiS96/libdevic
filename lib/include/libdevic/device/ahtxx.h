#pragma once

#include <libdevic.h>

#define DEVIC_AHTXX_ADDRESS 0x38

typedef struct
{
    devic_i2c_t *i2c;
} devic_ahtxx_t;

devic_err_t devic_ahtxx_init(devic_ahtxx_t *dev);
devic_err_t devic_ahtxx_measure(devic_ahtxx_t *dev, uint32_t *humidity, int32_t *temperature);
