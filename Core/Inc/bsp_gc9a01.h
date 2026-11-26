#ifndef BSP_GC9A01_H
#define BSP_GC9A01_H

#include <stdbool.h>
#include "stm32u5xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GC9A01_WIDTH  240U
#define GC9A01_HEIGHT 240U

typedef enum
{
    GC9A01_INIT_NOT_STARTED,
    GC9A01_INIT_VALIDATE_CONFIG,
    GC9A01_INIT_CREATE_DMA_SEMAPHORE,
    GC9A01_INIT_START_PWM,
    GC9A01_INIT_RESET_PANEL,
    GC9A01_INIT_SEND_COMMANDS,
    GC9A01_INIT_SET_CLEAR_WINDOW,
    GC9A01_INIT_CLEAR_DMA,
    GC9A01_INIT_DISPLAY_ON,
    GC9A01_INIT_READY
} GC9A01_InitStage;

/* The last stage entered, retained if initialization fails. */
extern volatile GC9A01_InitStage g_gc9a01_init_stage;

/* One owner: the running TouchGFX task. Does not reconfigure CubeMX settings.
 * SPI1: 8-bit, mode 0, MSB first, software NSS, Keep IO State enabled.
 * SPI1_TX: normal GPDMA, byte/byte, source incremented, destination fixed.
 * PB0=CS, PA4=D/C, PA8=reset, TIM8_CH3/PC8=backlight. */
HAL_StatusTypeDef GC9A01_Init(void);
bool GC9A01_IsReady(void);

/* pixels points to the first source pixel of this rectangle.
 * stride is in uint16_t pixels. Source data is never modified.
 * Pixels use DMA. The caller sleeps until SPI completion before returning;
 * commands/parameters use polling. A failed DMA abort requires a reset. */
HAL_StatusTypeDef GC9A01_WriteRectRGB565(uint16_t x, uint16_t y,
                                      uint16_t width, uint16_t height,
                                      const uint16_t *pixels, uint16_t stride);

/* Operational brightness control only: keeps the generated TIM8 PSC/ARR. */
void GC9A01_SetBacklight(bool enabled);
/* Set the duty when enabled. Keep the output off while the backlight is disabled. */
void GC9A01_SetBacklightPercent(uint8_t percent);

#ifdef __cplusplus
}
#endif

#endif
