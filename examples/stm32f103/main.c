#include <libdevic/port/stm32.h>
#include <libdevic/hal/time.h>
#include <libopencm3/stm32/f1/gpio.h>
#include <libopencm3/stm32/f1/rcc.h>

int main(void)
{
    rcc_clock_setup_pll(&rcc_hse_configs[RCC_CLOCK_HSE8_72MHZ]);

    rcc_periph_clock_enable(RCC_GPIOC);
    gpio_set_mode(GPIOC, GPIO_MODE_OUTPUT_2_MHZ, GPIO_CNF_OUTPUT_PUSHPULL, GPIO13);

    devic_gpio_pin_t led_pin = devic_gpio_pin(GPIOC, GPIO13);
    while (1)
    {
        devic_gpio_set(NULL, led_pin);
        // devic_time_delay_ms(500);
        uint32_t i = 0;
        while (i++ < 5000000)
            ;

        devic_gpio_clear(NULL, led_pin);
        // devic_time_delay_ms(500);
        i = 0;
        while (i++ < 5000000)
            ;
    }
}
