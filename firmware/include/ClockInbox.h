#ifndef CLOCK_INBOX_H
#define CLOCK_INBOX_H

// The clock's one Inbox (see Inbox.h), locked with a FreeRTOS mutex. Defined in main.cpp.

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "Inbox.h"

class TaskLock {
public:
    TaskLock() { handle = xSemaphoreCreateMutexStatic(&memory); }
    void lock() { xSemaphoreTake(handle, portMAX_DELAY); }
    void unlock() { xSemaphoreGive(handle); }

private:
    StaticSemaphore_t memory;
    SemaphoreHandle_t handle;
};

extern Inbox<TaskLock> inbox;

#endif
