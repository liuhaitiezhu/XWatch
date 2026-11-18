#ifndef APP_DISPLAY_H
#define APP_DISPLAY_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32u5xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint32_t initialized;
    uint32_t te_events;
    uint32_t te_timeouts;
    uint32_t frames_transferred;
    uint32_t spi_errors;
    HAL_StatusTypeDef last_status;
} App_DisplayStatus;

/* Debugger-visible diagnostics. initialized does not prove physical display output. */
extern volatile App_DisplayStatus g_app_display_status;
void App_Display_Task(void *argument);

/* Display task only. Discards an old TE notification before waiting for a new one. */
bool App_Display_WaitForTE(uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
