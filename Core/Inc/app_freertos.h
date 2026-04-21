#ifndef APP_FREERTOS_H
#define APP_FREERTOS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "../../Middlewares/Third_Party/FreeRTOS/Source/include/FreeRTOS.h"
#include "cmsis_os.h"

void MX_FREERTOS_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_FREERTOS_H */
