#pragma once

struct devic_gpio
{
    uint32_t port;
    uint16_t pin;
    /** `GPIO_AF*` */
    uint8_t af;
};
