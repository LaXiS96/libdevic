#include <libdevic/device/bme680.h>

// TODO should check if intf_rslt is actually an error?
#define bme680_err_return(dev, v)            \
    {                                        \
        (dev)->api_result = (v);             \
        if ((dev)->api_result != BME68X_OK)  \
            return (dev)->api_dev.intf_rslt; \
    }

static BME68X_INTF_RET_TYPE bme68x_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t length, void *intf_ptr)
{
    devic_bme680_t *dev = intf_ptr;
    return devic_i2c_transfer(dev->i2c, dev->address,
                              (uint8_t[]){reg_addr}, 1,
                              reg_data, length);
}

static BME68X_INTF_RET_TYPE bme68x_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t length, void *intf_ptr)
{
    devic_bme680_t *dev = intf_ptr;
    return devic_i2c_transferv(dev->i2c, dev->address,
                               (devic_i2c_buffer_t[]){
                                   {.data = (uint8_t[]){reg_addr}, .length = 1},
                                   {.data = reg_data, .length = length},
                               },
                               2,
                               NULL, 0);
}

static void bme68x_delay_us(uint32_t period, void *intf_ptr)
{
    devic_delay_ms((period + 999) / 1000);
}

devic_err_t devic_bme680_init(devic_bme680_t *dev)
{
    dev->api_dev.intf = BME68X_I2C_INTF;
    dev->api_dev.intf_ptr = dev;
    dev->api_dev.read = bme68x_read;
    dev->api_dev.write = bme68x_write;
    dev->api_dev.delay_us = bme68x_delay_us;
    dev->api_dev.amb_temp = 25; // TODO ???

    bme680_err_return(dev, bme68x_init(&dev->api_dev));

    struct bme68x_conf conf = {
        .odr = BME68X_ODR_NONE,
        .os_hum = BME68X_OS_1X,
        .os_pres = BME68X_OS_1X,
        .filter = BME68X_FILTER_OFF,
        .os_temp = BME68X_OS_1X,
    };
    bme680_err_return(dev, bme68x_set_conf(&conf, &dev->api_dev));
    dev->meas_dur = bme68x_get_meas_dur(BME68X_FORCED_MODE, &conf, &dev->api_dev);

    // struct bme68x_heatr_conf heatr = {
    //     .enable = BME68X_ENABLE,
    //     .heatr_temp = 300,
    //     .heatr_dur = 100,
    // };
    // bme680_err_return(dev, bme68x_set_heatr_conf(BME68X_FORCED_MODE, &heatr, &dev->api_dev));
    // dev->meas_dur += heatr.heatr_dur * 1000;
    return DEVIC_OK;
}

devic_err_t devic_bme680_measure(devic_bme680_t *dev, struct bme68x_data *data, uint8_t *new_fields)
{
    bme680_err_return(dev, bme68x_set_op_mode(BME68X_FORCED_MODE, &dev->api_dev));
    bme68x_delay_us(dev->meas_dur, NULL);
    bme680_err_return(dev, bme68x_get_data(BME68X_FORCED_MODE, data, new_fields, &dev->api_dev));
    return DEVIC_OK;
}
