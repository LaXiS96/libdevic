#pragma once

#include <libopencm3/stm32/i2c.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

struct devic_i2c
{
    /** I2C peripheral, e.g. I2C1 */
    uint32_t i2c;
};

devic_err_t devic_i2c_init(devic_i2c_t *dev, enum i2c_speeds speed, bool remap);
