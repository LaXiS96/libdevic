#include <libdevic/device/ahtxx.h>

// This implementation is based on the official example code "AHT20-21_DEMO_V1.3"
// There are some differences (e.g. initialization) versus existing implementations found online

static devic_err_t cal_init(devic_ahtxx_t *dev, uint8_t reg)
{
    uint8_t buf[3] = {};
    devic_err_return(devic_i2c_transfer(dev->i2c, DEVIC_AHTXX_ADDRESS,
                                        (uint8_t[]){reg, 0x00, 0x00}, 3,
                                        buf, 3));
    devic_err_return(devic_i2c_transfer(dev->i2c, DEVIC_AHTXX_ADDRESS,
                                        (uint8_t[]){reg | 0xB0, buf[1], buf[2]}, 3,
                                        NULL, 0));
    return DEVIC_OK;
}

devic_err_t devic_ahtxx_init(devic_ahtxx_t *dev)
{
    uint8_t value = 0;
    devic_err_return(devic_i2c_transfer(dev->i2c, DEVIC_AHTXX_ADDRESS, NULL, 0, &value, 1));
    if ((value & 0x18) != 0x18)
    {
        devic_err_return(cal_init(dev, 0x1B));
        devic_err_return(cal_init(dev, 0x1C));
        devic_err_return(cal_init(dev, 0x1E));
    }
    return DEVIC_OK;
}

devic_err_t devic_ahtxx_measure(devic_ahtxx_t *dev, uint32_t *humidity, int32_t *temperature)
{
    uint8_t buf[6] = {};
    devic_err_return(devic_i2c_transfer(dev->i2c, DEVIC_AHTXX_ADDRESS,
                                        (uint8_t[]){0xAC, 0x33, 0x00}, 3,
                                        NULL, 0));
    devic_time_delay_ms(80);

    do
    {
        devic_err_return(devic_i2c_transfer(dev->i2c, DEVIC_AHTXX_ADDRESS, NULL, 0, buf, 1));
    } while ((buf[0] & 0x80) == 0x80);

    // TODO 7th byte is crc
    devic_err_return(devic_i2c_transfer(dev->i2c, DEVIC_AHTXX_ADDRESS,
                                        NULL, 0,
                                        buf, sizeof(buf)));

    uint32_t hum_raw = (buf[3] >> 4) | (buf[2] << 4) | (buf[1] << 12);
    *humidity = hum_raw * 1000 / 1024 / 1024;

    uint32_t temp_raw = ((uint32_t)(buf[3] & 0x0F) << 16) | ((uint32_t)buf[4] << 8) | buf[5];
    *temperature = temp_raw * 2000 / 1024 / 1024 - 500;

    return DEVIC_OK;
}
