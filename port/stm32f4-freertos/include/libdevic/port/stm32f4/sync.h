#pragma once

#include <semphr.h>

struct devic_mutex
{
    SemaphoreHandle_t handle;
};

struct devic_event
{
    TaskHandle_t owner;
    UBaseType_t notification_index;
};
