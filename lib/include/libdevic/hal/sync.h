#pragma once

typedef struct devic_mutex devic_mutex_t;
typedef struct devic_event devic_event_t;

devic_err_t devic_mutex_init(devic_mutex_t *mutex);
void devic_mutex_destroy(devic_mutex_t *mutex);
devic_err_t devic_mutex_lock(devic_mutex_t *mutex, uint32_t timeout_ms);
void devic_mutex_unlock(devic_mutex_t *mutex);

devic_err_t devic_event_init(devic_event_t *event);
void devic_event_destroy(devic_event_t *event);
devic_err_t devic_event_wait(devic_event_t *event, uint32_t timeout_ms);
bool devic_event_try_wait(devic_event_t *event);
void devic_event_signal(devic_event_t *event);
void devic_event_signal_from_isr(devic_event_t *event);
