#pragma once

#include <libdevic.h>

// https://www.aosong.com/userfiles/files/media/AHT20%20%E8%8B%B1%E6%96%87%E7%89%88%E8%AF%B4%E6%98%8E%E4%B9%A6%20A0%2020201222.pdf

#define DEVIC_AHTXX_ADDRESS 0x38

typedef struct
{
    devic_i2c_t *i2c;
} devic_ahtxx_t;

devic_err_t devic_ahtxx_init(devic_ahtxx_t *dev);
devic_err_t devic_ahtxx_measure(devic_ahtxx_t *dev, uint32_t *humidity, int32_t *temperature);
