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

// Note: event is currently implemented using task notifications

devic_err_t devic_event_init(devic_event_t *event)
{
    if (event == NULL)
        return DEVIC_ERR_INVALID_ARG;

    event->owner = xTaskGetCurrentTaskHandle();
    // TODO notification index
    event->notification_index = 0;
    // Discard stale notification
    ulTaskNotifyTakeIndexed(event->notification_index, pdTRUE, 0);
    return DEVIC_OK;
}

void devic_event_destroy(devic_event_t *event)
{
    if (event == NULL)
        return;

    event->owner = NULL;
}

/** @param timeout_ms `UINT32_MAX` to wait indefinitely */
devic_err_t devic_event_wait(devic_event_t *event, uint32_t timeout_ms)
{
    if (event == NULL)
        return DEVIC_ERR_INVALID_ARG;
    if (event->owner != xTaskGetCurrentTaskHandle())
        return DEVIC_ERR_INVALID_STATE;

    uint32_t result = ulTaskNotifyTakeIndexed(event->notification_index, pdTRUE, timeout_to_ticks(timeout_ms));
    return result != 0
               ? DEVIC_OK
               : DEVIC_ERR_TIMEOUT;
}

bool devic_event_try_wait(devic_event_t *event)
{
    if (event == NULL || event->owner != xTaskGetCurrentTaskHandle())
        return false;

    return ulTaskNotifyTakeIndexed(event->notification_index, pdTRUE, 0) != 0;
}

void devic_event_signal(devic_event_t *event)
{
    if (event == NULL || event->owner == NULL)
        return;

    xTaskNotifyGiveIndexed(event->owner, event->notification_index);
}

void devic_event_signal_from_isr(devic_event_t *event)
{
    if (event == NULL || event->owner == NULL)
        return;

    BaseType_t higherPriorityTaskWoken = pdFALSE;
    vTaskNotifyGiveIndexedFromISR(event->owner, event->notification_index, &higherPriorityTaskWoken);
    portYIELD_FROM_ISR(higherPriorityTaskWoken);
}

#pragma endregion Event
