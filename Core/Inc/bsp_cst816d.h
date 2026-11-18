#ifndef BSP_CST816D_H
#define BSP_CST816D_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32u5xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint32_t irq_events;
    uint32_t io_errors;
    HAL_StatusTypeDef last_status;
    uint8_t chip_id;
    bool configured;
} CST816D_Status;

extern volatile CST816D_Status g_cst816d_status;
void CST816D_Task(void *argument);
bool CST816D_GetTouch(int32_t *x, int32_t *y);

#ifdef __cplusplus
}
#endif

#endif
