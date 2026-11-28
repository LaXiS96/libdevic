#include <stdio.h>
#include <libdevic/port/stm32.h>
#include <libdevic/hal/time.h>
#include <libopencm3/stm32/f1/gpio.h>
#include <libopencm3/stm32/f1/rcc.h>
#include <libdevic/device/ahtxx.h>
#include <libdevic/device/bme280.h>
#include <libdevic/device/bme680.h>

int main(void)
{
    rcc_clock_setup_pll(&rcc_hse_configs[RCC_CLOCK_HSE8_72MHZ]);

    devic_time_init();

    rcc_periph_clock_enable(RCC_GPIOC);
    gpio_set_mode(GPIOC, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, GPIO13);

    devic_i2c_t i2c = {
        .i2c = I2C1,
    };
    devic_err_return(devic_i2c_init(&i2c, i2c_speed_fm_400k, false));

    devic_ahtxx_t aht = {
        .i2c = &i2c,
    };
    devic_err_return(devic_ahtxx_init(&aht));

    devic_bme280_t bme280 = {
        .i2c = &i2c,
        .address = BME280_I2C_ADDR_PRIM,
    };
    devic_err_return(devic_bme280_init(&bme280));

    devic_bme680_t bme680 = {
        .i2c = &i2c,
        .address = BME68X_I2C_ADDR_HIGH,
    };
    devic_err_return(devic_bme680_init(&bme680));

    uint32_t humidity = 0;
    int32_t temperature = 0;
    struct bme280_data bme280_data = {};
    struct bme68x_data bme680_data = {};
    devic_gpio_pin_t led_pin = devic_gpio_pin(GPIOC, GPIO13);
    while (1)
    {
        devic_gpio_clear(NULL, led_pin);

        devic_ahtxx_measure(&aht, &humidity, &temperature);
        printf("AHTxx  %ld %lu\n", temperature * 10, humidity * 100);

        devic_bme280_measure(&bme280, &bme280_data);
        printf("BME280 %ld %lu %lu\n", bme280_data.temperature, bme280_data.humidity, bme280_data.pressure);

        uint8_t new_fields = 0;
        devic_bme680_measure(&bme680, &bme680_data, &new_fields);
        printf("BME680 %d %lu %lu\n", bme680_data.temperature, bme680_data.humidity, bme680_data.pressure);

        printf("\n");

        devic_gpio_set(NULL, led_pin);
        devic_time_delay_ms(5000);
    }
}
