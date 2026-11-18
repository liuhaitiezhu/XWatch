#ifndef MOCK_HAL_H
#define MOCK_HAL_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { HAL_OK, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT } HAL_StatusTypeDef;
typedef enum { GPIO_PIN_RESET, GPIO_PIN_SET } GPIO_PinState;
typedef struct { uint32_t ODR; } GPIO_TypeDef;
extern GPIO_TypeDef mock_gpio_a, mock_gpio_b, mock_gpio_c;
#define GPIOA (&mock_gpio_a)
#define GPIOB (&mock_gpio_b)
#define GPIOC (&mock_gpio_c)
#define GPIO_PIN_0 1U
#define GPIO_PIN_4 (1U << 4)
#define GPIO_PIN_8 (1U << 8)
#define GPIO_PIN_15 (1U << 15)
typedef struct {
    uint32_t Mode, Direction, DataSize, CLKPolarity, CLKPhase, FirstBit, NSS, MasterKeepIOState;
} SPI_InitTypeDef;
typedef enum { HAL_DMA_STATE_READY=1, HAL_DMA_STATE_BUSY=2 } HAL_DMA_StateTypeDef;
typedef struct { uint32_t Request, Direction, SrcInc, DestInc, SrcDataWidth, DestDataWidth; } DMA_InitTypeDef;
typedef struct { DMA_InitTypeDef Init; uint32_t Mode; HAL_DMA_StateTypeDef State; } DMA_HandleTypeDef;
typedef struct { SPI_InitTypeDef Init; DMA_HandleTypeDef *hdmatx; } SPI_HandleTypeDef;
typedef struct { uint32_t ARR, CCR, PSC; } TIM_HandleTypeDef;
typedef int IRQn_Type;
#define SPI1_IRQn 35
#define GPDMA1_Channel0_IRQn 29
#define GPDMA1_REQUEST_SPI1_TX 7U
#define DMA_MEMORY_TO_PERIPH 1U
#define DMA_SINC_INCREMENTED 1U
#define DMA_DINC_FIXED 0U
#define DMA_SRC_DATAWIDTH_BYTE 0U
#define DMA_DEST_DATAWIDTH_BYTE 0U
#define DMA_NORMAL 0U
#define SPI_MODE_MASTER 1U
#define SPI_DIRECTION_2LINES_TXONLY 2U
#define SPI_DATASIZE_8BIT 8U
#define SPI_POLARITY_LOW 0U
#define SPI_PHASE_1EDGE 0U
#define SPI_FIRSTBIT_MSB 0U
#define SPI_NSS_SOFT 1U
#define SPI_MASTER_KEEP_IO_STATE_ENABLE 1U
#define TIM_CHANNEL_3 3U
#define __HAL_TIM_GET_AUTORELOAD(h) ((h)->ARR)
#define __HAL_TIM_SET_COMPARE(h, channel, value) ((h)->CCR = (value))
uint32_t __get_IPSR(void);
void HAL_GPIO_WritePin(GPIO_TypeDef *, uint16_t, GPIO_PinState);
HAL_StatusTypeDef HAL_SPI_Transmit(SPI_HandleTypeDef *, const uint8_t *, uint16_t, uint32_t);
HAL_StatusTypeDef HAL_SPI_Transmit_DMA(SPI_HandleTypeDef *, const uint8_t *, uint16_t);
HAL_StatusTypeDef HAL_SPI_Abort(SPI_HandleTypeDef *);
HAL_DMA_StateTypeDef HAL_DMA_GetState(const DMA_HandleTypeDef *);
void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *);
void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *);
HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *, uint32_t);
uint32_t HAL_NVIC_GetPriorityGrouping(void);
void HAL_NVIC_GetPriority(int, uint32_t, uint32_t *, uint32_t *);
#ifdef __cplusplus
}
#endif
#endif
