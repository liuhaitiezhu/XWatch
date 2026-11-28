#include "app_bluetooth.h"
#include "bsp_ch9141.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

static void task_delay_ms(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

static const char *status_text(HAL_StatusTypeDef status)
{
    switch (status)
    {
        case HAL_OK:      return "OK";
        case HAL_BUSY:    return "BUSY";
        case HAL_TIMEOUT: return "TIMEOUT";
        default:          return "ERROR";
    }
}

static void write_log(const char *text)
{
    (void)HAL_UART_Transmit(&huart1, (const uint8_t *)text, (uint16_t)strlen(text), 20U);
}

void App_Bluetooth_Task(void *argument)
{
    static const uint8_t hello[] = "hello\r\n";
    (void)argument;

    HAL_StatusTypeDef probe = CH9141_Init(task_delay_ms);

    for (;;)
    {
        HAL_StatusTypeDef tx = CH9141_Transmit(hello, sizeof(hello) - 1U, 20U);
        GPIO_PinState cts = CH9141_ReadCTS();
        write_log("CH9141 AT=");
        write_log(status_text(probe));
        write_log(" TX=");
        write_log(status_text(tx));
        write_log(cts == GPIO_PIN_SET ? " CTS=1\r\n" : " CTS=0\r\n");
        task_delay_ms(1000U);
    }
}
