#include <libdevic/port/stm32f4.h>
#include <libopencm3/stm32/gpio.h>

devic_err_t devic_gpio_output(devic_gpio_t *gpio)
{
    devic_periph_enable(gpio->port);
    // TODO how to let application AND devices to set pullup/down and drive mode?
    gpio_mode_setup(gpio->port, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, gpio->pin);
    gpio_set_output_options(gpio->port, GPIO_OTYPE_PP, GPIO_OSPEED_100MHZ, gpio->pin);
    return DEVIC_OK;
}

bool devic_gpio_get(devic_gpio_t *gpio)
{
    return gpio_get(gpio->port, gpio->pin) != 0;
}

void devic_gpio_set(devic_gpio_t *gpio)
{
    gpio_set(gpio->port, gpio->pin);
}

void devic_gpio_clear(devic_gpio_t *gpio)
{
    gpio_clear(gpio->port, gpio->pin);
}
