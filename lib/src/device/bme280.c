#include <libdevic/device/bme280.h>

#define bme280_err_return(dev, v)            \
    {                                        \
        (dev)->api_result = (v);             \
        if ((dev)->api_result != BME280_OK)  \
            return (dev)->api_dev.intf_rslt; \
    }

static BME280_INTF_RET_TYPE bme280_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    devic_bme280_t *dev = intf_ptr;
    return devic_i2c_transfer(dev->i2c, dev->address,
                              (uint8_t[]){reg_addr}, 1,
                              reg_data, len);
}

static BME280_INTF_RET_TYPE bme280_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    devic_bme280_t *dev = intf_ptr;
    return devic_i2c_transferv(dev->i2c, dev->address,
                               (devic_i2c_buffer_t[]){
                                   {.data = (uint8_t[]){reg_addr}, .length = 1},
                                   {.data = reg_data, .length = len},
                               },
                               2,
                               NULL, 0);
}

static void bme280_delay_us(uint32_t period, void *intf_ptr)
{
    devic_delay_ms((period + 999) / 1000);
}

devic_err_t devic_bme280_init(devic_bme280_t *dev)
{
    dev->api_dev.intf = BME280_I2C_INTF;
    dev->api_dev.intf_ptr = dev;
    dev->api_dev.read = bme280_read;
    dev->api_dev.write = bme280_write;
    dev->api_dev.delay_us = bme280_delay_us;

    bme280_err_return(dev, bme280_init(&dev->api_dev));

    struct bme280_settings settings = {};
    bme280_err_return(dev, bme280_get_sensor_settings(&settings, &dev->api_dev));
    settings.osr_h = BME280_OVERSAMPLING_1X;
    settings.osr_p = BME280_OVERSAMPLING_1X;
    settings.osr_t = BME280_OVERSAMPLING_1X;
    settings.filter = BME280_FILTER_COEFF_OFF;
    // settings.standby_time = BME280_STANDBY_TIME_0_5_MS;
    bme280_err_return(dev, bme280_set_sensor_settings(BME280_SEL_ALL_SETTINGS, &settings, &dev->api_dev));

    bme280_err_return(dev, bme280_cal_meas_delay(&dev->meas_dur, &settings));
    return DEVIC_OK;
}

devic_err_t devic_bme280_measure(devic_bme280_t *dev, struct bme280_data *data)
{
    bme280_err_return(dev, bme280_set_sensor_mode(BME280_POWERMODE_FORCED, &dev->api_dev));
    bme280_delay_us(dev->meas_dur, NULL);
    bme280_err_return(dev, bme280_get_sensor_data(BME280_ALL, data, &dev->api_dev));
    return DEVIC_OK;
}
