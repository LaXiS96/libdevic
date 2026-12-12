#include <FreeRTOS.h>
#include <libdevic/port/stm32f4.h>

static TickType_t timeout_to_ticks(uint32_t timeout_ms)
{
    if (timeout_ms == UINT32_MAX)
        return portMAX_DELAY;

    TickType_t ticks = pdMS_TO_TICKS(timeout_ms);
    return ticks > 0 ? ticks : 1;
}

#pragma region Mutex

devic_err_t devic_mutex_init(devic_mutex_t *mutex)
{
    if (mutex == NULL)
        return DEVIC_ERR_INVALID_ARG;

    mutex->handle = xSemaphoreCreateMutex();
    return mutex->handle != NULL
               ? DEVIC_OK
               : DEVIC_ERR_NO_MEMORY;
}

void devic_mutex_destroy(devic_mutex_t *mutex)
{
    if (mutex == NULL || mutex->handle == NULL)
        return;

    vSemaphoreDelete(mutex->handle);
    mutex->handle = NULL;
}

devic_err_t devic_mutex_lock(devic_mutex_t *mutex, uint32_t timeout_ms)
{
    if (mutex == NULL || mutex->handle == NULL)
        return DEVIC_ERR_INVALID_ARG;

    BaseType_t result = xSemaphoreTake(mutex->handle, timeout_to_ticks(timeout_ms));
    return result == pdTRUE
               ? DEVIC_OK
               : DEVIC_ERR_TIMEOUT;
}

void devic_mutex_unlock(devic_mutex_t *mutex)
{
    if (mutex == NULL || mutex->handle == NULL)
        return;

    xSemaphoreGive(mutex->handle);
}

#pragma endregion Mutex

#pragma region Event

devic_err_t devic_event_init(devic_event_t *event)
{
    if (event == NULL)
        return DEVIC_ERR_INVALID_ARG;

    event->handle = xSemaphoreCreateBinary();
    return event->handle != NULL
               ? DEVIC_OK
               : DEVIC_ERR_NO_MEMORY;
}

void devic_event_destroy(devic_event_t *event)
{
    if (event == NULL || event->handle == NULL)
        return;

    vSemaphoreDelete(event->handle);
    event->handle = NULL;
}

/** @param timeout_ms `UINT32_MAX` to wait indefinitely */
devic_err_t devic_event_wait(devic_event_t *event, uint32_t timeout_ms)
{
    if (event == NULL || event->handle == NULL)
        return DEVIC_ERR_INVALID_ARG;

    BaseType_t result = xSemaphoreTake(event->handle, timeout_to_ticks(timeout_ms));
    return result == pdTRUE
               ? DEVIC_OK
               : DEVIC_ERR_TIMEOUT;
}

bool devic_event_try_wait(devic_event_t *event)
{
    if (event == NULL || event->handle == NULL)
        return false;

    return xSemaphoreTake(event->handle, 0) == pdTRUE;
}

void devic_event_signal(devic_event_t *event)
{
    if (event == NULL || event->handle == NULL)
        return;

    xSemaphoreGive(event->handle);
}

void devic_event_signal_from_isr(devic_event_t *event)
{
    if (event == NULL || event->handle == NULL)
        return;

    BaseType_t higherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(event->handle, &higherPriorityTaskWoken);
    portYIELD_FROM_ISR(higherPriorityTaskWoken);
}

#pragma endregion Event
