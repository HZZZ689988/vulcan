#include "FreeRTOS.h"
#include "task.h"

#if (configSUPPORT_STATIC_ALLOCATION == 1)
static StaticTask_t s_idle_tcb;
static StackType_t s_idle_stack[configMINIMAL_STACK_SIZE];

void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize)
{
  if (ppxIdleTaskTCBBuffer != NULL)
  {
    *ppxIdleTaskTCBBuffer = &s_idle_tcb;
  }

  if (ppxIdleTaskStackBuffer != NULL)
  {
    *ppxIdleTaskStackBuffer = s_idle_stack;
  }

  if (pulIdleTaskStackSize != NULL)
  {
    *pulIdleTaskStackSize = (uint32_t)configMINIMAL_STACK_SIZE;
  }
}
#endif
