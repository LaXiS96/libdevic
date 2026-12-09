#include <libopencm3/cm3/systick.h>
#include <libopencm3/stm32/rcc.h>

static volatile uint32_t time_ms = 0;

void devic_time_init(void)
{
    systick_set_frequency(1000, rcc_ahb_frequency);
    systick_clear();
    systick_interrupt_enable();
    systick_counter_enable();
}

void sys_tick_handler(void)
{
    time_ms++;
}

void devic_delay_ms(uint32_t ms)
{
    uint32_t start = time_ms;
    while (time_ms - start < ms)
        ;
}

uint32_t devic_get_time_ms(void)
{
    return time_ms;
}
