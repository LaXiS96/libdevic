#pragma once

/** Identifies a GPIO and its configuration */
typedef struct devic_gpio devic_gpio_t;

// TODO each device might want to configure/override some gpio options
// typedef enum
// {
//     DEVIC_GPIO_DRIVE_PUSHPULL,
//     DEVIC_GPIO_DRIVE_OPENDRAIN,
// } devic_gpio_drive_t;

// typedef enum
// {
//     DEVIC_GPIO_PULL_NONE,
//     DEVIC_GPIO_PULL_UP,
//     DEVIC_GPIO_PULL_DOWN,
// } devic_gpio_pull_t;

devic_err_t devic_gpio_output(devic_gpio_t *gpio);
// devic_err_t devic_gpio_input(devic_gpio_t *gpio);
// devic_err_t devic_gpio_peripheral(devic_gpio_t *gpio);

bool devic_gpio_get(devic_gpio_t *gpio);
void devic_gpio_set(devic_gpio_t *gpio);
void devic_gpio_clear(devic_gpio_t *gpio);
