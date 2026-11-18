#include "FreeRTOS.h"
#define taskSCHEDULER_RUNNING 2
#ifdef __cplusplus
extern "C" {
#endif
BaseType_t xTaskGetSchedulerState(void);
void vTaskDelay(TickType_t);
void vTaskDelete(TaskHandle_t);
TaskHandle_t xTaskGetCurrentTaskHandle(void);
BaseType_t xTaskNotifyWait(uint32_t, uint32_t, uint32_t *, TickType_t);
BaseType_t xTaskNotifyFromISR(TaskHandle_t, uint32_t, eNotifyAction, BaseType_t *);
#ifdef __cplusplus
}
#endif
