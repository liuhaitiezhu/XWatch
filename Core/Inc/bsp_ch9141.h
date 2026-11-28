#ifndef BSP_CH9141_H
#define BSP_CH9141_H

#include "stm32u5xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Resets the chip, queries its version, then selects transparent mode even if
 * the query fails. The return value describes the AT query only. */
HAL_StatusTypeDef CH9141_Init(void (*delay_ms)(uint32_t));

/* Send transparent data over USART3. The timeout and result follow the UART HAL. */
HAL_StatusTypeDef CH9141_Transmit(const uint8_t *data, uint16_t length, uint32_t timeout_ms);
GPIO_PinState CH9141_ReadCTS(void);

#ifdef __cplusplus
}
#endif

#endif
