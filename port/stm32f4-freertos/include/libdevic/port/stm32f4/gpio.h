#pragma once

#define devic_gpio_pin(port, pin) ((devic_gpio_pin_t)(((port) << 16) | ((pin) & 0xFFFF)))
#define devic_gpio_get_port(gpio_pin) ((uint32_t)(PERIPH_BASE_APB2 + ((gpio_pin) >> 16)))
#define devic_gpio_get_pin(gpio_pin) ((uint16_t)((gpio_pin) & 0xFFFF))
