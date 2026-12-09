#pragma once

/** Delays by at least the given amount of time in milliseconds */
void devic_delay_ms(uint32_t ms);

/** Returns the current value of the monotonic system time in milliseconds */
uint32_t devic_get_time_ms(void);
