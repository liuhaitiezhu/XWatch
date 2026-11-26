#include "bsp_gc9a01.h"
#include "main.h"
#include "spi.h"
#include "tim.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <stddef.h>
#include <string.h>

#define LCD_TIMEOUT_MS 100U
#define LCD_DMA_ROWS 20U

typedef struct
{
    uint8_t command;
    uint8_t length;
    uint8_t data[12];
} LCD_InitCommand;

/* Panel-specific power/gamma values: TFT==128 branch of the user's
 * 40-tft_1_28_showpic.rar/APP/tftlcd/tftlcd.c, not the separate HSD init file.
 * The redundant early 11h/05h is omitted: 11h has no parameter; Sleep Out
 * is issued once below with the reference example's 120 ms settling delay.
 * The reference's 34h (TE off) is replaced by 35h/00h (vertical TE on). */
static const LCD_InitCommand init_commands[] =
{
    {0xEF, 0, {0}}, {0xEB, 1, {0x14}},
    {0xFE, 0, {0}}, {0xEF, 0, {0}}, {0xEB, 1, {0x14}},
    {0x84, 1, {0x40}}, {0x85, 1, {0xFF}}, {0x86, 1, {0xFF}},
    {0x87, 1, {0xFF}}, {0x88, 1, {0x0A}}, {0x89, 1, {0x21}},
    {0x8A, 1, {0x00}}, {0x8B, 1, {0x80}}, {0x8C, 1, {0x01}},
    {0x8D, 1, {0x01}}, {0x8E, 1, {0xFF}}, {0x8F, 1, {0xFF}},
    {0xB6, 2, {0x00, 0x20}},
    {0x36, 1, {0x08}}, /* Reference scan direction and BGR panel order. */
    {0x3A, 1, {0x05}}, /* MCU interface: RGB565; unused RGB DPI bits ignored. */
    {0x90, 4, {0x08, 0x08, 0x08, 0x08}},
    {0xBD, 1, {0x06}}, {0xBC, 1, {0x00}},
    {0xFF, 3, {0x60, 0x01, 0x04}},
    {0xC3, 1, {0x13}}, {0xC4, 1, {0x13}}, {0xC9, 1, {0x22}},
    {0xBE, 1, {0x11}}, {0xE1, 2, {0x10, 0x0E}},
    {0xDF, 3, {0x21, 0x0C, 0x02}},
    {0xF0, 6, {0x45, 0x09, 0x08, 0x08, 0x26, 0x2A}},
    {0xF1, 6, {0x43, 0x70, 0x72, 0x36, 0x37, 0x6F}},
    {0xF2, 6, {0x45, 0x09, 0x08, 0x08, 0x26, 0x2A}},
    {0xF3, 6, {0x43, 0x70, 0x72, 0x36, 0x37, 0x6F}},
    {0xED, 2, {0x1B, 0x0B}}, {0xAE, 1, {0x77}}, {0xCD, 1, {0x63}},
    {0x70, 9, {0x07, 0x07, 0x04, 0x0E, 0x0F, 0x09, 0x07, 0x08, 0x03}},
    {0xE8, 1, {0x34}},
    {0x62, 12, {0x18, 0x0D, 0x71, 0xED, 0x70, 0x70,
                0x18, 0x0F, 0x71, 0xEF, 0x70, 0x70}},
    {0x63, 12, {0x18, 0x11, 0x71, 0xF1, 0x70, 0x70,
                0x18, 0x13, 0x71, 0xF3, 0x70, 0x70}},
    {0x64, 7, {0x28, 0x29, 0xF1, 0x01, 0xF1, 0x00, 0x07}},
    {0x66, 10, {0x3C, 0x00, 0xCD, 0x67, 0x45, 0x45, 0x10, 0x00, 0x00, 0x00}},
    {0x67, 10, {0x00, 0x3C, 0x00, 0x00, 0x00, 0x01, 0x54, 0x10, 0x32, 0x98}},
    {0x74, 7, {0x10, 0x85, 0x80, 0x00, 0x00, 0x4E, 0x00}},
    {0x98, 2, {0x3E, 0x07}},
    {0xBA, 1, {0x00}}, /* Positive TE pulse: falling edge starts active scan. */
    {0x35, 1, {0x00}},
    {0x21, 0, {0}}
};

volatile GC9A01_InitStage g_gc9a01_init_stage = GC9A01_INIT_NOT_STARTED;
static bool lcd_ready;
static bool backlight_enabled;
static uint8_t backlight_percent = 100U;
/* One staging buffer. It is not reused until SPI's EOT completion callback,
 * or a successful blocking abort, has ended the DMA read of this memory. */
static uint8_t pixel_bytes[GC9A01_WIDTH * 2U * LCD_DMA_ROWS];
static StaticSemaphore_t dma_completion_storage;
static SemaphoreHandle_t dma_completion;
static volatile bool dma_inflight;
static volatile HAL_StatusTypeDef dma_result;
static bool dma_stop_failed;

static void lcd_dma_signal(SPI_HandleTypeDef *spi, HAL_StatusTypeDef status)
{
    if (spi == &hspi1 && dma_inflight)
    {
        /* An error cannot be overwritten by a subsequent completion. */
        if (status != HAL_OK || dma_result != HAL_ERROR) { dma_result = status; }
        BaseType_t wake = pdFALSE;
        (void)xSemaphoreGiveFromISR(dma_completion, &wake);
        portYIELD_FROM_ISR(wake);
    }
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *spi)
{
    /* In this HAL's normal DMA mode this runs after SPI EOT, not merely after
     * the DMA channel has moved the last byte into the SPI FIFO. */
    lcd_dma_signal(spi, HAL_OK);
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *spi)
{
    lcd_dma_signal(spi, HAL_ERROR);
}

static HAL_StatusTypeDef lcd_dma_transmit(const uint8_t *data, uint16_t length)
{
    while (xSemaphoreTake(dma_completion, 0U) == pdTRUE) {}
    dma_result = HAL_BUSY;
    dma_inflight = true; /* The completion IRQ may precede the HAL call's return. */
    HAL_StatusTypeDef status = HAL_SPI_Transmit_DMA(&hspi1, data, length);
    if (status == HAL_OK)
    {
        status = xSemaphoreTake(dma_completion, pdMS_TO_TICKS(LCD_TIMEOUT_MS)) == pdTRUE
                 ? dma_result : HAL_TIMEOUT;
    }
    dma_inflight = false;
    if (status != HAL_OK)
    {
        /* Finish cancellation in task context before releasing CS or reusing
         * pixel_bytes. A failed cancellation poisons the buffer until reset. */
        if (HAL_SPI_Abort(&hspi1) != HAL_OK ||
            HAL_DMA_GetState(hspi1.hdmatx) != HAL_DMA_STATE_READY)
        {
            dma_stop_failed = true;
            lcd_ready = false;
            return HAL_ERROR;
        }
    }
    return status;
}

static void lcd_release(void)
{
    HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(LCD_DCX_GPIO_Port, LCD_DCX_Pin, GPIO_PIN_SET);
}

static HAL_StatusTypeDef lcd_command(uint8_t command,
                                   const uint8_t *data, uint16_t length)
{
    HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_DCX_GPIO_Port, LCD_DCX_Pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef status = HAL_SPI_Transmit(&hspi1, &command, 1U, LCD_TIMEOUT_MS);
    HAL_GPIO_WritePin(LCD_DCX_GPIO_Port, LCD_DCX_Pin, GPIO_PIN_SET);
    if (status == HAL_OK && length != 0U)
    {
        status = HAL_SPI_Transmit(&hspi1, data, length, LCD_TIMEOUT_MS);
    }
    lcd_release();
    return status;
}

static HAL_StatusTypeDef lcd_begin_pixels(uint16_t x, uint16_t y,
                                        uint16_t width, uint16_t height)
{
    const uint16_t last_x = (uint16_t)(x + width - 1U);
    const uint16_t last_y = (uint16_t)(y + height - 1U);
    const uint8_t columns[] = {(uint8_t)(x >> 8), (uint8_t)x,
                              (uint8_t)(last_x >> 8), (uint8_t)last_x};
    const uint8_t rows[] = {(uint8_t)(y >> 8), (uint8_t)y,
                           (uint8_t)(last_y >> 8), (uint8_t)last_y};
    HAL_StatusTypeDef status = lcd_command(0x2A, columns, sizeof(columns));
    if (status != HAL_OK) { return status; }
    status = lcd_command(0x2B, rows, sizeof(rows));
    if (status != HAL_OK) { return status; }

    const uint8_t write_memory = 0x2C;
    HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_DCX_GPIO_Port, LCD_DCX_Pin, GPIO_PIN_RESET);
    status = HAL_SPI_Transmit(&hspi1, &write_memory, 1U, LCD_TIMEOUT_MS);
    HAL_GPIO_WritePin(LCD_DCX_GPIO_Port, LCD_DCX_Pin, GPIO_PIN_SET);
    if (status != HAL_OK) { lcd_release(); }
    /* CS remains low until the complete pixel stream has finished. */
    return status;
}

static void lcd_apply_backlight(void)
{
    uint32_t compare = 0U;
    if (backlight_enabled && lcd_ready)
    {
        const uint32_t reload = __HAL_TIM_GET_AUTORELOAD(&htim8);
        const uint32_t ticks = ((reload + 1U) * backlight_percent + 50U) / 100U;
        /* CCR3 is 16-bit. Preserve the existing full-brightness setting. */
        compare = ticks > reload ? reload : ticks;
    }
    __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_3, compare);
}

void GC9A01_SetBacklight(bool enabled)
{
    backlight_enabled = enabled;
    lcd_apply_backlight();
}

void GC9A01_SetBacklightPercent(uint8_t percent)
{
    /* Keep the controls visible at the minimum setting. */
    if (percent < 5U) { percent = 5U; }
    if (percent > 100U) { percent = 100U; }
    backlight_percent = percent;
    lcd_apply_backlight();
}

bool GC9A01_IsReady(void)
{
    return lcd_ready;
}

HAL_StatusTypeDef GC9A01_Init(void)
{
    lcd_ready = false;
    g_gc9a01_init_stage = GC9A01_INIT_VALIDATE_CONFIG;
    /* Refuse conflicting CubeMX settings; never silently fix them here.
     * NSSPMode is irrelevant with software NSS and GPIO-controlled CS. */
    if (__get_IPSR() != 0U || xTaskGetSchedulerState() != taskSCHEDULER_RUNNING ||
        hspi1.Init.Mode != SPI_MODE_MASTER ||
        hspi1.Init.Direction != SPI_DIRECTION_2LINES_TXONLY ||
        hspi1.Init.DataSize != SPI_DATASIZE_8BIT ||
        hspi1.Init.CLKPolarity != SPI_POLARITY_LOW ||
        hspi1.Init.CLKPhase != SPI_PHASE_1EDGE ||
        hspi1.Init.FirstBit != SPI_FIRSTBIT_MSB ||
        hspi1.Init.NSS != SPI_NSS_SOFT ||
        hspi1.Init.MasterKeepIOState != SPI_MASTER_KEEP_IO_STATE_ENABLE ||
        hspi1.hdmatx == NULL || hspi1.hdmatx->Init.Request != GPDMA1_REQUEST_SPI1_TX ||
        hspi1.hdmatx->Init.Direction != DMA_MEMORY_TO_PERIPH ||
        hspi1.hdmatx->Init.SrcInc != DMA_SINC_INCREMENTED ||
        hspi1.hdmatx->Init.DestInc != DMA_DINC_FIXED ||
        hspi1.hdmatx->Init.SrcDataWidth != DMA_SRC_DATAWIDTH_BYTE ||
        hspi1.hdmatx->Init.DestDataWidth != DMA_DEST_DATAWIDTH_BYTE ||
        hspi1.hdmatx->Mode != DMA_NORMAL || dma_inflight || dma_stop_failed)
    {
        return HAL_ERROR;
    }
    if (dma_completion == NULL)
    {
        g_gc9a01_init_stage = GC9A01_INIT_CREATE_DMA_SEMAPHORE;
        dma_completion = xSemaphoreCreateBinaryStatic(&dma_completion_storage);
        if (dma_completion == NULL) { return HAL_ERROR; }
    }

    g_gc9a01_init_stage = GC9A01_INIT_START_PWM;
    GC9A01_SetBacklight(false);
    HAL_StatusTypeDef status = HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_3);
    if (status != HAL_OK) { return status; }
    g_gc9a01_init_stage = GC9A01_INIT_RESET_PANEL;
    lcd_release();
    HAL_GPIO_WritePin(LCD_NRST_GPIO_Port, LCD_NRST_Pin, GPIO_PIN_SET);
    vTaskDelay(pdMS_TO_TICKS(100U));
    HAL_GPIO_WritePin(LCD_NRST_GPIO_Port, LCD_NRST_Pin, GPIO_PIN_RESET);
    vTaskDelay(pdMS_TO_TICKS(100U));
    HAL_GPIO_WritePin(LCD_NRST_GPIO_Port, LCD_NRST_Pin, GPIO_PIN_SET);
    vTaskDelay(pdMS_TO_TICKS(100U));

    g_gc9a01_init_stage = GC9A01_INIT_SEND_COMMANDS;
    for (size_t i = 0; i < sizeof(init_commands) / sizeof(init_commands[0]); ++i)
    {
        status = lcd_command(init_commands[i].command, init_commands[i].data,
                             init_commands[i].length);
        if (status != HAL_OK) { return status; }
    }
    status = lcd_command(0x11, NULL, 0U);
    if (status != HAL_OK) { return status; }
    vTaskDelay(pdMS_TO_TICKS(120U));

    /* Clear GRAM while the display/backlight are off, avoiding random startup pixels. */
    g_gc9a01_init_stage = GC9A01_INIT_SET_CLEAR_WINDOW;
    status = lcd_begin_pixels(0U, 0U, GC9A01_WIDTH, GC9A01_HEIGHT);
    if (status != HAL_OK) { return status; }
    g_gc9a01_init_stage = GC9A01_INIT_CLEAR_DMA;
    memset(pixel_bytes, 0, sizeof(pixel_bytes));
    for (uint16_t row = 0; row < GC9A01_HEIGHT && status == HAL_OK; row += LCD_DMA_ROWS)
    {
        const uint16_t rows = (GC9A01_HEIGHT - row < LCD_DMA_ROWS)
                              ? (uint16_t)(GC9A01_HEIGHT - row) : LCD_DMA_ROWS;
        status = lcd_dma_transmit(pixel_bytes, (uint16_t)(GC9A01_WIDTH * 2U * rows));
    }
    lcd_release();
    if (status != HAL_OK) { return status; }

    g_gc9a01_init_stage = GC9A01_INIT_DISPLAY_ON;
    status = lcd_command(0x29, NULL, 0U);
    if (status != HAL_OK) { return status; }
    vTaskDelay(pdMS_TO_TICKS(20U));
    lcd_ready = true;
    g_gc9a01_init_stage = GC9A01_INIT_READY;
    /* First successful TouchGFX frame turns the backlight on. */
    return HAL_OK;
}

HAL_StatusTypeDef GC9A01_WriteRectRGB565(uint16_t x, uint16_t y,
                                      uint16_t width, uint16_t height,
                                      const uint16_t *pixels, uint16_t stride)
{
    if (__get_IPSR() != 0U || !lcd_ready || pixels == NULL ||
        width == 0U || height == 0U || stride < width ||
        (uint32_t)x + width > GC9A01_WIDTH ||
        (uint32_t)y + height > GC9A01_HEIGHT)
    {
        return HAL_ERROR;
    }
    HAL_StatusTypeDef status = lcd_begin_pixels(x, y, width, height);
    if (status != HAL_OK) { return status; }
    for (uint16_t row = 0; row < height && status == HAL_OK; row += LCD_DMA_ROWS)
    {
        const uint32_t remaining = (uint32_t)height - row;
        const uint16_t rows = (remaining < LCD_DMA_ROWS) ? (uint16_t)remaining : LCD_DMA_ROWS;
        for (uint16_t local_row = 0; local_row < rows; ++local_row)
        {
            const uint16_t *source = pixels + (size_t)(row + local_row) * stride;
            for (uint16_t col = 0; col < width; ++col)
            {
                const size_t offset = ((size_t)local_row * width + col) * 2U;
                /* Framebuffer is little-endian; the panel needs MSB first. */
                pixel_bytes[offset] = (uint8_t)(source[col] >> 8);
                pixel_bytes[offset + 1U] = (uint8_t)source[col];
            }
        }
        status = lcd_dma_transmit(pixel_bytes, (uint16_t)(width * 2U * rows));
    }
    lcd_release();
    return status;
}
