#include <libdevic/port/stm32.h>

// TODO error handling and timeout

// TODO remap support, default to PB6 SCL, PB7 SDA
devic_err_t devic_i2c_init(devic_i2c_t *dev, enum i2c_speeds speed, bool remap)
{
    enum rcc_periph_clken clk = 0;
    enum rcc_periph_rst rst = 0;
    switch (dev->i2c)
    {
    case I2C1:
        clk = RCC_I2C1;
        rst = RST_I2C1;
        break;
    case I2C2:
        clk = RCC_I2C2;
        rst = RST_I2C2;
        break;
#ifdef I2C3
    case I2C3:
        clk = RCC_I2C3;
        rst = RST_I2C3;
        break;
#endif
    default:
        return DEVIC_ERR_INVALID_ARG;
    }

    // TODO remap works only on stm32f1
    rcc_periph_clock_enable(RCC_GPIOB);
    if (remap && dev->i2c == I2C1)
    {
        rcc_periph_clock_enable(RCC_AFIO);
        gpio_set_mode(GPIOB, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_ALTFN_OPENDRAIN, GPIO_I2C1_RE_SCL | GPIO_I2C1_RE_SDA);
        gpio_primary_remap(0, AFIO_MAPR_I2C1_REMAP);
    }
    else
        gpio_set_mode(GPIOB, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_ALTFN_OPENDRAIN, GPIO_I2C1_SCL | GPIO_I2C1_SDA);

    rcc_periph_reset_pulse(rst);
    rcc_periph_clock_enable(clk);

    i2c_peripheral_disable(dev->i2c);
    i2c_set_speed(dev->i2c, speed, rcc_apb1_frequency / 1000000);
    i2c_peripheral_enable(dev->i2c);
    return DEVIC_OK;
}

devic_err_t devic_i2c_transfer(devic_i2c_t *dev, uint8_t address, const uint8_t *write_buf, size_t write_len, uint8_t *read_buf, size_t read_len)
{
    // TODO make transferv check the buffers instead of doing this
    if (write_buf != NULL && write_len > 0)
        return devic_i2c_transferv(dev, address,
                                   (devic_i2c_buffer_t[]){{.data = write_buf, .length = write_len}}, 1,
                                   read_buf, read_len);
    else
        return devic_i2c_transferv(dev, address, NULL, 0, read_buf, read_len);
}

devic_err_t devic_i2c_transferv(devic_i2c_t *dev, uint8_t address, const devic_i2c_buffer_t *write_bufs, size_t write_len, uint8_t *read_buf, size_t read_len)
{
    while ((I2C_SR2(dev->i2c) & I2C_SR2_BUSY))
        ;

    if (write_bufs != NULL && write_len != 0)
    {
        i2c_send_start(dev->i2c);
        while (!((I2C_SR1(dev->i2c) & I2C_SR1_SB) && (I2C_SR2(dev->i2c) & I2C_SR2_MSL) && (I2C_SR2(dev->i2c) & I2C_SR2_BUSY)))
            ;

        i2c_send_7bit_address(dev->i2c, address, I2C_WRITE);
        while (!(I2C_SR1(dev->i2c) & I2C_SR1_ADDR))
            ;
        (void)I2C_SR2(dev->i2c);

        for (size_t n = 0; n < write_len; n++)
        {
            const devic_i2c_buffer_t *buf = write_bufs + n;
            for (size_t i = 0; i < buf->length; i++)
            {
                i2c_send_data(dev->i2c, buf->data[i]);
                while (!(I2C_SR1(dev->i2c) & I2C_SR1_TxE))
                    ;
            }
        }
    }

    if (read_buf == NULL || read_len == 0)
    {
        i2c_send_stop(dev->i2c);
        return DEVIC_OK;
    }

    i2c_send_start(dev->i2c);
    i2c_enable_ack(dev->i2c);
    while (!((I2C_SR1(dev->i2c) & I2C_SR1_SB) && (I2C_SR2(dev->i2c) & I2C_SR2_MSL) && (I2C_SR2(dev->i2c) & I2C_SR2_BUSY)))
        ;

    i2c_send_7bit_address(dev->i2c, address, I2C_READ);
    while (!(I2C_SR1(dev->i2c) & I2C_SR1_ADDR))
        ;
    (void)I2C_SR2(dev->i2c);

    for (size_t i = 0; i < read_len; i++)
    {
        if (i == read_len - 1)
        {
            i2c_disable_ack(dev->i2c);
            i2c_send_stop(dev->i2c);
        }

        while (!(I2C_SR1(dev->i2c) & I2C_SR1_RxNE))
            ;
        read_buf[i] = i2c_get_data(dev->i2c);
    }

    return DEVIC_OK;
}
