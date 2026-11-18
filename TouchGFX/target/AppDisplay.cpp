#include "app_display.h"
#include "app_touchgfx.h"
#include "bsp_gc9a01.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <touchgfx/hal/HAL.hpp>
#include <touchgfx/hal/OSWrappers.hpp>

namespace
{
const uint32_t TE_EVENT = 1UL << 0;
TaskHandle_t volatile display_task;
}

extern "C"
{
volatile App_DisplayStatus g_app_display_status = {};

void App_Display_Task(void *argument)
{
    (void)argument;
    g_app_display_status.invalid_priority_irq = 0;
    const IRQn_Type irqs[] = {LCD_TE_EXTI_IRQn, SPI1_IRQn, GPDMA1_Channel0_IRQn};
    for (size_t i = 0; i < sizeof(irqs) / sizeof(irqs[0]); ++i)
    {
        uint32_t priority = 0U, subpriority = 0U;
        HAL_NVIC_GetPriority(irqs[i], HAL_NVIC_GetPriorityGrouping(), &priority, &subpriority);
        /* Read-only check: all three can signal FreeRTOS objects from an ISR. */
        if (priority < configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY)
        {
            g_app_display_status.invalid_priority_irq = irqs[i];
            g_app_display_status.last_status = HAL_ERROR;
            vTaskDelete(NULL);
            return;
        }
    }

    g_app_display_status.last_status = GC9A01_Init();
    if (g_app_display_status.last_status != HAL_OK)
    {
        // Keep other tasks running and leave the failure available to the debugger.
        vTaskDelete(NULL);
        return;
    }
    display_task = xTaskGetCurrentTaskHandle();
    g_app_display_status.initialized = 1U;

    for (;;)
    {
        uint32_t events = 0U;
        // Discard TE edges from time spent sending or drawing before waiting for a fresh edge.
        (void)xTaskNotifyWait(0U, TE_EVENT, &events, 0U);
        if (xTaskNotifyWait(0U, TE_EVENT, &events, pdMS_TO_TICKS(100U)) != pdTRUE ||
            (events & TE_EVENT) == 0U)
        {
            ++g_app_display_status.te_timeouts;
            g_app_display_status.last_status = HAL_TIMEOUT;
            continue;
        }
        /* Generator stays NoOS. Its pending-VSync flag is accessed only here
         * in one task; the ISR uses a native FreeRTOS notification instead. */
        touchgfx::OSWrappers::signalVSync();
        MX_TouchGFX_Process();
    }
}

void HAL_GPIO_EXTI_Falling_Callback(uint16_t pin)
{
    if (pin == LCD_TE_Pin && display_task != NULL)
    {
        ++g_app_display_status.te_events;
        touchgfx::HAL::getInstance()->vSync();
        BaseType_t wake = pdFALSE;
        (void)xTaskNotifyFromISR(display_task, TE_EVENT, eSetBits, &wake);
        portYIELD_FROM_ISR(wake);
    }
}
}
