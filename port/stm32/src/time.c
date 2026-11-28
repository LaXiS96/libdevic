#include <libopencm3/cm3/systick.h>
#include <libopencm3/stm32/rcc.h>

volatile uint32_t devic_time_ms = 0;

void devic_time_init(void)
{
    systick_set_frequency(1000, rcc_ahb_frequency);
    systick_clear();
    systick_interrupt_enable();
    systick_counter_enable();
}

void sys_tick_handler(void)
{
    devic_time_ms++;
}

void devic_time_delay_ms(uint32_t ms)
{
    uint32_t start = devic_time_ms;
    while (devic_time_ms - start < ms)
        ;
}

void devic_time_delay_us(uint32_t us)
{
    // TODO use timer, for now we do ms
    uint32_t start = devic_time_ms;
    uint32_t ms = us / 1000;
    if (ms == 0)
        ms = 1;
    while (devic_time_ms - start < ms)
        ;
}
