#include "bsp_cst816d.h"
#include "i2c.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdatomic.h>

#define CST816D_ADDRESS            (0x15U << 1)
#define CST816D_CHIP_ID            0xB6U
#define CST816D_REG_TOUCH          0x02U
#define CST816D_REG_CHIP_ID        0xA7U
#define CST816D_REG_IRQ_CTL        0xFAU
#define CST816D_REG_NO_AUTO_SLEEP  0xFEU
#define CST816D_IRQ_TOUCH_CHANGE   0x60U
#define CST816D_TIMEOUT_MS         5U
#define CST816D_SERVICE_MS         5U
#define CST816D_POLL_MS            20U
#define CST816D_RELEASE_TIMEOUT_MS 60U
#define CST816D_CONFIG_RETRY_MS    1000U
#define CST816D_COORD_LIMIT        240U
#define CST816D_COORD_MASK         0xFFFU
#define CST816D_SAMPLE_PRESSED    (1UL << 31)

volatile CST816D_Status g_cst816d_status;
/* A single word publishes the contact state and both coordinates together. */
static _Atomic uint32_t touch_sample;
static bool ignore_until_release;

void HAL_GPIO_EXTI_Rising_Callback(uint16_t pin)
{
    if (pin == TP_INT_Pin)
    {
        /* EXTI7 is priority 0. The only writer of this counter is this ISR. */
        ++g_cst816d_status.irq_events;
    }
}

static HAL_StatusTypeDef read_register(uint8_t reg, uint8_t *data, uint16_t size)
{
    const HAL_StatusTypeDef status = HAL_I2C_Mem_Read(&hi2c1, CST816D_ADDRESS,
        reg, I2C_MEMADD_SIZE_8BIT, data, size, CST816D_TIMEOUT_MS);
    g_cst816d_status.last_status = status;
    if (status != HAL_OK) { ++g_cst816d_status.io_errors; }
    return status;
}

static bool enable_register_bits(uint8_t reg, uint8_t bits)
{
    uint8_t value;
    if (read_register(reg, &value, 1U) != HAL_OK) { return false; }
    if ((value & bits) == bits) { return true; }
    value |= bits;
    const HAL_StatusTypeDef status = HAL_I2C_Mem_Write(&hi2c1, CST816D_ADDRESS,
        reg, I2C_MEMADD_SIZE_8BIT, &value, 1U, CST816D_TIMEOUT_MS);
    g_cst816d_status.last_status = status;
    if (status != HAL_OK)
    {
        ++g_cst816d_status.io_errors;
        return false;
    }
    if (read_register(reg, &value, 1U) != HAL_OK) { return false; }
    if ((value & bits) != bits)
    {
        g_cst816d_status.last_status = HAL_ERROR;
        return false;
    }
    return true;
}

static void configure_touch(void)
{
    uint8_t chip_id;
    if (read_register(CST816D_REG_CHIP_ID, &chip_id, 1U) != HAL_OK) { return; }
    g_cst816d_status.chip_id = chip_id;
    if (chip_id != CST816D_CHIP_ID)
    {
        g_cst816d_status.last_status = HAL_ERROR;
        return;
    }
    const bool awake = enable_register_bits(CST816D_REG_NO_AUTO_SLEEP, 1U);
    const bool irq = enable_register_bits(CST816D_REG_IRQ_CTL, CST816D_IRQ_TOUCH_CHANGE);
    g_cst816d_status.configured = awake && irq;
}

static bool read_touch(uint32_t *sample)
{
    uint8_t data[5];
    if (read_register(CST816D_REG_TOUCH, data, sizeof(data)) != HAL_OK) { return false; }

    *sample = 0U;
    const uint8_t fingers = data[0] & 0x0FU;
    const uint8_t event = data[1] >> 6;
    if (fingers == 0U || event == 1U)
    {
        ignore_until_release = false;
        return true;
    }

    const uint32_t x = ((uint32_t)(data[1] & 0x0FU) << 8) | data[2];
    const uint32_t y = ((uint32_t)(data[3] & 0x0FU) << 8) | data[4];
    if (fingers != 1U || event == 3U || x >= CST816D_COORD_LIMIT || y >= CST816D_COORD_LIMIT)
    {
        ignore_until_release = true;
    }
    if (!ignore_until_release)
    {
        *sample = CST816D_SAMPLE_PRESSED | (y << 12) | x;
    }
    return true;
}

void CST816D_Task(void *argument)
{
    (void)argument;
    HAL_GPIO_WritePin(TP_NRST_GPIO_Port, TP_NRST_Pin, GPIO_PIN_RESET);
    vTaskDelay(pdMS_TO_TICKS(10U));
    HAL_GPIO_WritePin(TP_NRST_GPIO_Port, TP_NRST_Pin, GPIO_PIN_SET);
    vTaskDelay(pdMS_TO_TICKS(120U));

    configure_touch();
    uint32_t last_config = HAL_GetTick();
    uint32_t last_read = last_config - CST816D_POLL_MS;
    uint32_t last_valid_read = last_config;
    uint32_t last_irq = g_cst816d_status.irq_events;
    uint32_t sample = 0U;
    for (;;)
    {
        const uint32_t now = HAL_GetTick();
        const uint32_t irq = g_cst816d_status.irq_events;
        if (irq != last_irq || now - last_read >= CST816D_POLL_MS)
        {
            last_irq = irq;
            last_read = now;
            if (read_touch(&sample))
            {
                last_valid_read = now;
                atomic_store_explicit(&touch_sample, sample, memory_order_relaxed);
            }
            else if (sample != 0U && now - last_valid_read >= CST816D_RELEASE_TIMEOUT_MS)
            {
                /* A bus fault must not leave a finger down indefinitely. */
                sample = 0U;
                ignore_until_release = true;
                atomic_store_explicit(&touch_sample, sample, memory_order_relaxed);
            }
        }
        if (!g_cst816d_status.configured && now - last_config >= CST816D_CONFIG_RETRY_MS &&
            sample == 0U)
        {
            last_config = now;
            configure_touch();
        }
        vTaskDelay(pdMS_TO_TICKS(CST816D_SERVICE_MS));
    }
}

bool CST816D_GetTouch(int32_t *x, int32_t *y)
{
    const uint32_t sample = atomic_load_explicit(&touch_sample, memory_order_relaxed);
    if ((sample & CST816D_SAMPLE_PRESSED) == 0U) { return false; }
    *x = (int32_t)(sample & CST816D_COORD_MASK);
    *y = (int32_t)((sample >> 12) & CST816D_COORD_MASK);
    return true;
}
