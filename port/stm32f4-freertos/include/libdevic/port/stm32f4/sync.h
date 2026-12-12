#pragma once

#include <FreeRTOS.h>
#include <semphr.h>

struct devic_mutex
{
    SemaphoreHandle_t handle;
};

struct devic_event
{
    SemaphoreHandle_t handle;
};
