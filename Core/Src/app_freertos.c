#include "app_freertos.h"

#include "main.h"
#include "app_touchgfx.h"
#include "FreeRTOS.h"
#include "task.h"

#define PA6_TASK_STACK_WORDS       256U
#define TOUCHGFX_TASK_STACK_WORDS  2048U
#define PA6_TOGGLE_PERIOD_MS       3000U

static void PA6ToggleTask(void *argument)
{
    const TickType_t period = pdMS_TO_TICKS(PA6_TOGGLE_PERIOD_MS);
    TickType_t last_wake = xTaskGetTickCount();

    (void)argument;

    for (;;)
    {
        /* Preserve CubeMX's initial high level for the first three seconds.
         * Absolute wake times avoid accumulating the GPIO call's run time. */
        (void)xTaskDelayUntil(&last_wake, period);
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_6);
    }
}

static void TouchGFXTask(void *argument)
{
    (void)argument;

    for (;;)
    {
        /* The currently generated bare-metal entry processes a pending frame
         * and returns. Keep that behavior without editing generated wrappers. */
        MX_TouchGFX_Process();
        vTaskDelay(pdMS_TO_TICKS(1U));
    }
}

void App_FreeRTOS_Start(void)
{
    /* GPIOA/PA6 is already initialized by MX_GPIO_Init(). No runtime
     * peripheral, clock or GPIO configuration is overridden here. */
    if (xTaskCreate(PA6ToggleTask, "pa6_toggle", PA6_TASK_STACK_WORDS,
                    NULL, tskIDLE_PRIORITY + 2U, NULL) != pdPASS)
    {
        Error_Handler();
    }

    if (xTaskCreate(TouchGFXTask, "touchgfx", TOUCHGFX_TASK_STACK_WORDS,
                    NULL, tskIDLE_PRIORITY + 1U, NULL) != pdPASS)
    {
        Error_Handler();
    }

    vTaskStartScheduler();

    /* Scheduler startup can return if the Idle/Timer task cannot be created. */
    Error_Handler();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    (void)name;
    Error_Handler();
}

void vApplicationMallocFailedHook(void)
{
    Error_Handler();
}
