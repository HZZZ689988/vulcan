#ifndef APP_LEGACY_RTOS_H
#define APP_LEGACY_RTOS_H

#include "app_freertos.h"

void app_legacy_rtos_task(void *argument);
void app_legacy_rtos_set_task_handle(osThreadId_t task_handle);

#endif /* APP_LEGACY_RTOS_H */
