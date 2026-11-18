#ifndef MOCK_MAIN_H
#define MOCK_MAIN_H
#include "stm32u5xx_hal.h"
#define LCD_CS_GPIO_Port GPIOB
#define LCD_CS_Pin GPIO_PIN_0
#define LCD_DCX_GPIO_Port GPIOA
#define LCD_DCX_Pin GPIO_PIN_4
#define LCD_NRST_GPIO_Port GPIOA
#define LCD_NRST_Pin GPIO_PIN_8
#define LCD_TE_Pin GPIO_PIN_15
#define LCD_TE_EXTI_IRQn 15
#ifdef __cplusplus
extern "C" {
#endif
void Error_Handler(void);
#ifdef __cplusplus
}
#endif
#endif
