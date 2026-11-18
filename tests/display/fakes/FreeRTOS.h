#ifndef MOCK_FREERTOS_H
#define MOCK_FREERTOS_H
#include <assert.h>
#include <stdint.h>
typedef int BaseType_t;
typedef uint32_t TickType_t;
typedef void *TaskHandle_t;
typedef enum { eSetBits } eNotifyAction;
#define pdTRUE 1
#define pdFALSE 0
#define pdMS_TO_TICKS(ms) (ms)
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5U
#define configASSERT(x) assert(x)
#define portYIELD_FROM_ISR(x) ((void)(x))
#endif
