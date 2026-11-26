#pragma once

#include <libdevic.h>
#include <libopencm3/stm32/gpio.h>

devic_gpio_pin_t devic_gpio_pin(uint32_t port, uint16_t pin);
