#include <FreeRTOS.h>
#include <task.h>

void devic_delay_ms(uint32_t ms)
{
    TickType_t ticks = pdMS_TO_TICKS(ms);
    vTaskDelay(ticks > 0 ? ticks : 1);
}

uint32_t devic_get_time_ms(void)
{
    return pdTICKS_TO_MS(xTaskGetTickCount());
}
