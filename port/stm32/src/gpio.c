#include <libdevic/port/stm32.h>

bool devic_gpio_get(devic_gpio_t *dev, devic_gpio_pin_t pin)
{
    uint16_t io = pin & 0xFFFF;
    return gpio_get(PERIPH_BASE_APB2 + (pin >> 16), io) & io;
}

void devic_gpio_set(devic_gpio_t *dev, devic_gpio_pin_t pin)
{
    gpio_set(PERIPH_BASE_APB2 + (pin >> 16), pin & 0xFFFF);
}

void devic_gpio_clear(devic_gpio_t *dev, devic_gpio_pin_t pin)
{
    gpio_clear(PERIPH_BASE_APB2 + (pin >> 16), pin & 0xFFFF);
}

devic_gpio_pin_t devic_gpio_pin(uint32_t port, uint16_t pin)
{
    return ((devic_gpio_pin_t)port << 16) | pin;
}
