#include "app_freertos.h"

#include "main.h"
#include "app_bluetooth.h"
#include "app_display.h"
#include "bsp_cst816d.h"
#include "FreeRTOS.h"
#include "task.h"

#define PA6_TASK_STACK_WORDS       256U
#define TOUCHGFX_TASK_STACK_WORDS  2048U
#define TOUCH_TASK_STACK_WORDS      384U
#define BLUETOOTH_TASK_STACK_WORDS  256U
#define PA6_TOGGLE_PERIOD_MS       3000U

static StackType_t touch_stack[TOUCH_TASK_STACK_WORDS];
static StaticTask_t touch_task;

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

void App_FreeRTOS_Start(void)
{
    /* GPIOA/PA6 is already initialized by MX_GPIO_Init(). No runtime
     * peripheral, clock or GPIO configuration is overridden here. */
    if (xTaskCreate(PA6ToggleTask, "pa6_toggle", PA6_TASK_STACK_WORDS,
                    NULL, tskIDLE_PRIORITY + 2U, NULL) != pdPASS)
    {
        Error_Handler();
    }

    if (xTaskCreate(App_Display_Task, "touchgfx", TOUCHGFX_TASK_STACK_WORDS,
                    NULL, tskIDLE_PRIORITY + 1U, NULL) != pdPASS)
    {
        Error_Handler();
    }

    (void)xTaskCreateStatic(CST816D_Task, "cst816d", TOUCH_TASK_STACK_WORDS,
                            NULL, tskIDLE_PRIORITY + 1U, touch_stack, &touch_task);
    if (xTaskCreate(App_Bluetooth_Task, "ch9141", BLUETOOTH_TASK_STACK_WORDS,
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
