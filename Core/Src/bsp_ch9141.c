#include "bsp_ch9141.h"
#include "usart.h"
#include <string.h>

static HAL_StatusTypeDef probe_version(void)
{
    static const uint8_t command[] = "AT+VER\r\n";
    uint8_t byte;
    /* Drain the optional boot greeting, including bytes still held by RTS. */
    __HAL_UART_CLEAR_FLAG(&huart3, UART_CLEAR_OREF);
    uint32_t start = HAL_GetTick();
    while (HAL_GetTick() - start < 50U && HAL_UART_Receive(&huart3, &byte, 1U, 3U) == HAL_OK)
    {
        /* Discard greeting bytes before matching the reply to our command. */
    }

    HAL_StatusTypeDef status = CH9141_Transmit(command, sizeof(command) - 1U, 20U);
    if (status != HAL_OK) { return status; }

    char reply[64];
    start = HAL_GetTick();
    for (size_t used = 0U; used < sizeof(reply) - 1U; ++used)
    {
        uint32_t elapsed = HAL_GetTick() - start;
        if (elapsed >= 200U) { return HAL_TIMEOUT; }
        status = HAL_UART_Receive(&huart3, &byte, 1U, 200U - elapsed);
        if (status != HAL_OK) { return status; }
        reply[used] = (char)byte;
        reply[used + 1U] = '\0';
        if (byte == '\n' && strstr(reply, "\r\nOK\r\n") != NULL)
        {
            const char *version = reply + strspn(reply, "\r\n");
            return strncmp(version, "VER:", 4U) == 0 ? HAL_OK : HAL_ERROR;
        }
    }
    return HAL_ERROR;
}

HAL_StatusTypeDef CH9141_Init(void (*delay_ms)(uint32_t))
{
    HAL_GPIO_WritePin(CH9141_NRST_GPIO_Port, CH9141_NRST_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(CH9141_AT_GPIO_Port, CH9141_AT_Pin, GPIO_PIN_RESET);
    delay_ms(20U);
    HAL_GPIO_WritePin(CH9141_NRST_GPIO_Port, CH9141_NRST_Pin, GPIO_PIN_SET);
    delay_ms(1000U);
    HAL_StatusTypeDef status = probe_version();
    HAL_GPIO_WritePin(CH9141_AT_GPIO_Port, CH9141_AT_Pin, GPIO_PIN_SET);
    delay_ms(20U);
    return status;
}

GPIO_PinState CH9141_ReadCTS(void)
{
    return HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_13);
}

HAL_StatusTypeDef CH9141_Transmit(const uint8_t *data, uint16_t length, uint32_t timeout_ms)
{
    return HAL_UART_Transmit(&huart3, data, length, timeout_ms);
}
