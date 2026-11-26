#include "main.h"
#include "spi.h"
#include "tim.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "bsp_gc9a01.h"
#include "app_display.h"
#include <TouchGFXHAL.hpp>
#include <touchgfx/hal/OSWrappers.hpp>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

GPIO_TypeDef mock_gpio_a = {}, mock_gpio_b = {}, mock_gpio_c = {};
SPI_HandleTypeDef hspi1 = {};
static DMA_HandleTypeDef mock_dma = {};
TIM_HandleTypeDef htim8 = {65535, 0, 0};
uint16_t mock_framebuffer[240 * 240];
touchgfx::HAL *touchgfx::HAL::instance = NULL;
bool touchgfx::OSWrappers::vsync_pending = false;
struct Packet { bool data; std::vector<uint8_t> bytes; };
static std::vector<Packet> packets;
static std::vector<TickType_t> delays;
static uint32_t ipsr, irq_priority = 5, pending_te;
static int scheduler = taskSCHEDULER_RUNNING, fail_at = -1, notify_calls;
static unsigned te_waits, render_passes;
static bool omit_next_te, exercise_display_task;
static void *current_task;
enum DmaMode { COMPLETE, EARLY_COMPLETE, DMA_ERROR, MISSING_CALLBACK };
static DmaMode dma_mode = COMPLETE;
static const uint8_t *dma_pending;
static uint16_t dma_length;
static std::vector<uint8_t> dma_snapshot;
static std::vector<uint16_t> dma_sizes;
static unsigned abort_calls, semaphore_creations;
static bool abort_fails;
static HAL_StatusTypeDef dma_start_status = HAL_OK;
static SemaphoreHandle_t completion_sem;
struct StopTask {};
struct FatalError {};
struct DeletedTask {};

static void finish_dma() {
    assert(dma_pending && std::equal(dma_snapshot.begin(),dma_snapshot.end(),dma_pending));
    assert((GPIOB->ODR & LCD_CS_Pin) == 0 && (GPIOA->ODR & LCD_DCX_Pin));
    if (dma_mode != DMA_ERROR) {
        packets.push_back({true,std::vector<uint8_t>(dma_pending,dma_pending+dma_length)});
    }
    dma_pending=NULL; mock_dma.State=HAL_DMA_STATE_READY;
    const uint32_t old_ipsr=ipsr; ipsr=1;
    if (dma_mode == DMA_ERROR) { HAL_SPI_ErrorCallback(&hspi1); }
    else { HAL_SPI_TxCpltCallback(&hspi1); }
    ipsr=old_ipsr;
}

extern "C" void HAL_GPIO_EXTI_Falling_Callback(uint16_t);

static void raise_te()
{
    assert(ipsr == 0);
    ipsr = 1;
    HAL_GPIO_EXTI_Falling_Callback(LCD_TE_Pin);
    ipsr = 0;
}

extern "C" {
uint32_t __get_IPSR(void) { return ipsr; }
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state) {
    if (port==LCD_CS_GPIO_Port && pin==LCD_CS_Pin && state==GPIO_PIN_SET) { assert(!dma_pending || abort_fails); }
    if (state == GPIO_PIN_SET) { port->ODR |= pin; } else { port->ODR &= ~pin; }
}
HAL_StatusTypeDef HAL_SPI_Transmit(SPI_HandleTypeDef *spi, const uint8_t *data,
                                 uint16_t size, uint32_t timeout) {
    assert(spi == &hspi1 && size > 0 && timeout == 100 && ipsr == 0);
    assert(!dma_pending);
    assert((GPIOB->ODR & LCD_CS_Pin) == 0);
    if (fail_at == static_cast<int>(packets.size())) { return HAL_TIMEOUT; }
    packets.push_back({(GPIOA->ODR & LCD_DCX_Pin) != 0, std::vector<uint8_t>(data, data+size)});
    return HAL_OK;
}
HAL_StatusTypeDef HAL_SPI_Transmit_DMA(SPI_HandleTypeDef *spi, const uint8_t *data, uint16_t size) {
    assert(spi==&hspi1 && size>0 && size<=9600 && ipsr==0 && !dma_pending);
    assert((GPIOB->ODR & LCD_CS_Pin)==0 && (GPIOA->ODR & LCD_DCX_Pin));
    if (dma_start_status!=HAL_OK) { return dma_start_status; }
    if (fail_at==static_cast<int>(packets.size())) { return HAL_TIMEOUT; }
    dma_pending=data; dma_length=size; mock_dma.State=HAL_DMA_STATE_BUSY;
    dma_snapshot.assign(data,data+size); dma_sizes.push_back(size);
    if (dma_mode==EARLY_COMPLETE) { finish_dma(); }
    return HAL_OK;
}
HAL_StatusTypeDef HAL_SPI_Abort(SPI_HandleTypeDef *spi) {
    assert(spi==&hspi1 && ipsr==0); ++abort_calls;
    if (dma_pending) { assert(std::equal(dma_snapshot.begin(),dma_snapshot.end(),dma_pending)); }
    if (abort_fails) { return HAL_ERROR; }
    dma_pending=NULL; mock_dma.State=HAL_DMA_STATE_READY; return HAL_OK;
}
HAL_DMA_StateTypeDef HAL_DMA_GetState(const DMA_HandleTypeDef *dma) { assert(dma==&mock_dma); return dma->State; }
SemaphoreHandle_t xSemaphoreCreateBinaryStatic(StaticSemaphore_t *storage) {
    assert(ipsr==0); storage->count=0; ++semaphore_creations; completion_sem=storage; return storage;
}
BaseType_t xSemaphoreTake(SemaphoreHandle_t semaphore, TickType_t ticks) {
    assert(ipsr==0 && semaphore==completion_sem);
    if (semaphore->count==0 && ticks!=0 && dma_pending && dma_mode!=MISSING_CALLBACK) { finish_dma(); }
    if (semaphore->count!=0) { --semaphore->count; return pdTRUE; }
    return pdFALSE;
}
BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t semaphore, BaseType_t *wake) {
    assert(ipsr!=0 && semaphore==completion_sem); *wake=pdTRUE;
    if (semaphore->count) { return pdFALSE; }
    semaphore->count=1; return pdTRUE;
}
HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *timer, uint32_t channel) {
    assert(timer == &htim8 && channel == TIM_CHANNEL_3 && timer->CCR == 0);
    return HAL_OK;
}
uint32_t HAL_NVIC_GetPriorityGrouping(void) { return 4; }
void HAL_NVIC_GetPriority(int irq, uint32_t, uint32_t *priority, uint32_t *sub) {
    assert(irq == LCD_TE_EXTI_IRQn || irq==SPI1_IRQn || irq==GPDMA1_Channel0_IRQn);
    *priority=irq_priority; *sub=0;
}
void Error_Handler(void) { throw FatalError(); }
void vTaskDelete(TaskHandle_t task) { assert(task == NULL); throw DeletedTask(); }
BaseType_t xTaskGetSchedulerState(void) { return scheduler; }
void vTaskDelay(TickType_t ticks) { delays.push_back(ticks); }
TaskHandle_t xTaskGetCurrentTaskHandle(void) { return current_task; }
BaseType_t xTaskNotifyWait(uint32_t clear_entry, uint32_t clear_exit, uint32_t *value, TickType_t wait) {
    assert(ipsr == 0 && clear_entry == 0 && clear_exit == 1);
    assert(!touchgfx::OSWrappers::isVSyncAvailable());
    ++notify_calls;
    if (wait != 0) {
        assert(wait == 100);
        ++te_waits;
        if (pending_te == 0) {
            if (omit_next_te) { omit_next_te = false; }
            else { raise_te(); }
        }
    }
    *value=pending_te; pending_te &= ~clear_exit;
    return (*value != 0) ? pdTRUE : pdFALSE;
}
BaseType_t xTaskNotifyFromISR(TaskHandle_t task, uint32_t bits, eNotifyAction action, BaseType_t *wake) {
    assert(task == current_task && irq_priority >= 5 && bits == 1 && action == eSetBits);
    pending_te |= bits; *wake=pdTRUE; return pdTRUE;
}
}

static void configure_spi() {
    hspi1.Init = {SPI_MODE_MASTER, SPI_DIRECTION_2LINES_TXONLY, SPI_DATASIZE_8BIT,
        SPI_POLARITY_LOW, SPI_PHASE_1EDGE, SPI_FIRSTBIT_MSB, SPI_NSS_SOFT, SPI_MASTER_KEEP_IO_STATE_ENABLE};
    mock_dma.Init={GPDMA1_REQUEST_SPI1_TX,DMA_MEMORY_TO_PERIPH,DMA_SINC_INCREMENTED,
                   DMA_DINC_FIXED,DMA_SRC_DATAWIDTH_BYTE,DMA_DEST_DATAWIDTH_BYTE};
    mock_dma.Mode=DMA_NORMAL; mock_dma.State=HAL_DMA_STATE_READY; hspi1.hdmatx=&mock_dma;
}
static void reset_trace() {
    assert(!dma_pending); packets.clear(); dma_sizes.clear(); fail_at=-1;
    dma_mode=COMPLETE; dma_start_status=HAL_OK;
}

static size_t command_index(uint8_t command) {
    for (size_t i=0;i<packets.size();++i) {
        if (!packets[i].data && packets[i].bytes == std::vector<uint8_t>{command}) { return i; }
    }
    assert(false); return 0;
}
static void expect_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    assert(packets.size() >= 5 && !packets[0].data && packets[0].bytes[0] == 0x2A);
    assert((packets[1].bytes == std::vector<uint8_t>{uint8_t(x0>>8),uint8_t(x0),uint8_t(x1>>8),uint8_t(x1)}));
    assert(!packets[2].data && packets[2].bytes[0] == 0x2B);
    assert((packets[3].bytes == std::vector<uint8_t>{uint8_t(y0>>8),uint8_t(y0),uint8_t(y1>>8),uint8_t(y1)}));
    assert(!packets[4].data && packets[4].bytes[0] == 0x2C);
}

void TouchGFXGeneratedHAL::backPorchExited()
{
    assert(!dma_pending && beginFrame());
    if (exercise_display_task) {
        switch (++render_passes) {
        case 1:
            reset_trace(); // Discard the black pixels sent by GC9A01_Init().
            assert(g_app_display_status.frames_transferred == 0 && htim8.CCR == 0);
            mock_framebuffer[0] = 0xF81F;
            mock_framebuffer[GC9A01_WIDTH * GC9A01_HEIGHT - 1] = 0x07E0;
            flushFrameBuffer();
            assert(packets.empty());
            raise_te(); // An edge during drawing must not start a late transfer.
            omit_next_te = true;
            break;
        case 2: {
            assert(g_app_display_status.te_timeouts == 1);
            assert(g_app_display_status.frames_transferred == 1 && htim8.CCR == 65535);
            expect_window(0, 0, 239, 239);
            assert(dma_sizes == std::vector<uint16_t>(12, 9600));
            assert(packets[5].bytes[0] == 0xF8 && packets[5].bytes[1] == 0x1F);
            const auto& last_block = packets.back().bytes;
            assert(last_block[last_block.size() - 2] == 0x07 && last_block.back() == 0xE0);
            reset_trace();
            mock_framebuffer[0] = 0x001F;
            flushFrameBuffer(touchgfx::Rect(0, 0, 1, 1));
            break;
        }
        case 3:
            assert(g_app_display_status.frames_transferred == 2);
            expect_window(0, 0, 0, 0);
            assert((packets[5].bytes == std::vector<uint8_t>{0x00, 0x1F}));
            break;
        default:
            assert(false);
        }
    }
    endFrame();
}

extern "C" void MX_TouchGFX_Process(void)
{
    auto& hal = *static_cast<TouchGFXGeneratedHAL*>(touchgfx::HAL::getInstance());
    assert(touchgfx::OSWrappers::isVSyncAvailable());
    hal.backPorchExited();
    assert(!touchgfx::OSWrappers::isVSyncAvailable());
    if (render_passes == 3) { throw StopTask(); }
}

int main() {
    configure_spi();
    irq_priority = 4;
    try { App_Display_Task(NULL); assert(false); } catch (const DeletedTask &) {}
    assert(g_app_display_status.invalid_priority_irq == LCD_TE_EXTI_IRQn);
    assert(g_app_display_status.last_status == HAL_ERROR);
    assert(g_app_display_status.initialized == 0 && g_gc9a01_init_stage == GC9A01_INIT_NOT_STARTED);
    assert(packets.empty() && htim8.CCR == 0);

    irq_priority = 5;
    dma_mode = MISSING_CALLBACK;
    try { App_Display_Task(NULL); assert(false); } catch (const DeletedTask &) {}
    assert(g_app_display_status.invalid_priority_irq == 0);
    assert(g_app_display_status.last_status == HAL_TIMEOUT);
    assert(g_app_display_status.initialized == 0 && g_gc9a01_init_stage == GC9A01_INIT_CLEAR_DMA);
    assert(htim8.CCR == 0 && !dma_pending);
    reset_trace();
    delays.clear();

    const SPI_InitTypeDef generated = hspi1.Init;
    hspi1.Init.MasterKeepIOState=0;
    assert(GC9A01_Init() == HAL_ERROR && packets.empty() && delays.empty());
    assert(hspi1.Init.MasterKeepIOState == 0); // The driver did not repair CubeMX settings.
    configure_spi(); scheduler=0;
    assert(GC9A01_Init() == HAL_ERROR && packets.empty());
    scheduler=taskSCHEDULER_RUNNING;
    hspi1.hdmatx=NULL;
    assert(GC9A01_Init()==HAL_ERROR && packets.empty());
    configure_spi(); mock_dma.Init.SrcDataWidth=4;
    assert(GC9A01_Init()==HAL_ERROR && mock_dma.Init.SrcDataWidth==4 && packets.empty());
    configure_spi(); const DMA_InitTypeDef generated_dma=mock_dma.Init;
    assert(GC9A01_Init() == HAL_OK && GC9A01_IsReady());
    assert(g_gc9a01_init_stage == GC9A01_INIT_READY);
    assert(std::memcmp(&generated,&hspi1.Init,sizeof(generated)) == 0);
    assert(htim8.PSC == 0 && htim8.ARR == 65535 && htim8.CCR == 0);
    assert((delays == std::vector<TickType_t>{100,100,100,120,20}));
    assert(packets[command_index(0x36)+1].bytes == std::vector<uint8_t>{0x08});
    assert(packets[command_index(0x3A)+1].bytes == std::vector<uint8_t>{0x05});
    assert(packets[command_index(0x35)+1].bytes == std::vector<uint8_t>{0x00});
    assert(packets[command_index(0xC3)+1].bytes == std::vector<uint8_t>{0x13});
    const size_t sleep_out=command_index(0x11);
    assert(!packets[sleep_out+1].data); // Sleep Out has no spurious 05h parameter.
    const size_t memory=command_index(0x2C);
    assert(command_index(0x29) > memory);
    assert(dma_sizes.size()==12 && semaphore_creations==1);
    for (size_t block=1;block<=12;++block) {
        assert(packets[memory+block].data && packets[memory+block].bytes.size() == 9600);
        assert(std::all_of(packets[memory+block].bytes.begin(),packets[memory+block].bytes.end(),[](uint8_t b){return b==0;}));
    }

    reset_trace();
    const uint16_t pixels[] = {0xF800,0x07E0,0xDEAD,0x001F,0xFFFF,0xBEEF};
    assert(GC9A01_WriteRectRGB565(5,7,2,2,pixels,3) == HAL_OK);
    expect_window(5,7,6,8);
    assert((packets[5].bytes == std::vector<uint8_t>{0xF8,0x00,0x07,0xE0,0x00,0x1F,0xFF,0xFF}));
    assert(pixels[0] == 0xF800 && pixels[2] == 0xDEAD && (GPIOB->ODR & LCD_CS_Pin));
    reset_trace();
    assert(GC9A01_WriteRectRGB565(239,239,2,1,pixels,3) == HAL_ERROR);
    assert(GC9A01_WriteRectRGB565(0,0,0,1,pixels,3) == HAL_ERROR);
    assert(GC9A01_WriteRectRGB565(0,0,2,1,pixels,1) == HAL_ERROR);
    ipsr=1;
    assert(GC9A01_WriteRectRGB565(0,0,1,1,pixels,1) == HAL_ERROR && packets.empty());
    ipsr=0;
    for (int failure : {0,1,2,3,4,5}) {
        reset_trace(); fail_at=failure;
        assert(GC9A01_WriteRectRGB565(5,7,2,2,pixels,3) == HAL_TIMEOUT);
        assert(GPIOB->ODR & LCD_CS_Pin);
    }
    reset_trace();
    std::vector<uint16_t> tall(21*3);
    for (size_t i=0;i<tall.size();++i) { tall[i]=uint16_t(0x1200+i); }
    assert(GC9A01_WriteRectRGB565(10,10,2,21,tall.data(),3)==HAL_OK);
    assert((dma_sizes==std::vector<uint16_t>{80,4}));
    assert((packets[6].bytes==std::vector<uint8_t>{0x12,0x3C,0x12,0x3D}));
    reset_trace(); dma_mode=EARLY_COMPLETE;
    assert(GC9A01_WriteRectRGB565(0,0,2,2,pixels,3)==HAL_OK);
    reset_trace(); dma_mode=DMA_ERROR;
    unsigned old_aborts=abort_calls;
    assert(GC9A01_WriteRectRGB565(0,0,2,2,pixels,3)==HAL_ERROR && abort_calls==old_aborts+1 && !dma_pending);
    reset_trace(); dma_mode=MISSING_CALLBACK; completion_sem->count=1;
    old_aborts=abort_calls;
    assert(GC9A01_WriteRectRGB565(0,0,2,2,pixels,3)==HAL_TIMEOUT && abort_calls==old_aborts+1 && !dma_pending);
    reset_trace(); dma_start_status=HAL_BUSY;
    assert(GC9A01_WriteRectRGB565(0,0,2,2,pixels,3)==HAL_BUSY && !dma_pending);
    reset_trace(); pending_te=1;
    const int old_notifies=notify_calls;
    assert(GC9A01_WriteRectRGB565(0,0,2,2,pixels,3)==HAL_OK && pending_te==1 && notify_calls==old_notifies);
    touchgfx::DMA_Interface dma; touchgfx::LCD lcd; touchgfx::TouchController touch;
    TouchGFXHAL hal(dma,lcd,touch,240,240); hal.initialize();
    assert(hal.animationStorage != nullptr && hal.animationStorage != mock_framebuffer);
    int task_marker=0; current_task=&task_marker;
    exercise_display_task = true;
    try { App_Display_Task(NULL); assert(false); } catch (const StopTask &) {}
    exercise_display_task = false;
    assert(te_waits == 4 && render_passes == 3); // Three edges and one timeout.
    reset_trace();
    const uint32_t old_te=g_app_display_status.te_events;
    const uint32_t old_vsyncs = hal.vsyncs;
    raise_te();
    assert(g_app_display_status.te_events == old_te+1 && packets.empty() && hal.vsyncs == old_vsyncs+1);
    for (uint32_t i=0;i<240U*240U;++i) { mock_framebuffer[i]=uint16_t(i); }
    hal.flushFrameBuffer(touchgfx::Rect(-5,-6,8,10));
    hal.flushFrameBuffer(touchgfx::Rect(3,4,2,2));
    assert(packets.empty()); // Drawing callbacks defer all physical transfers.
    hal.backPorchExited();
    expect_window(0,0,4,5);
    assert(packets[5].bytes[10] == uint8_t(mock_framebuffer[240]>>8));
    assert(packets[5].bytes[11] == uint8_t(mock_framebuffer[240]));
    assert(htim8.CCR == 65535 && htim8.ARR == 65535 && htim8.PSC == 0);
    GC9A01_SetBacklightPercent(0U);
    assert(htim8.CCR == 3277);
    GC9A01_SetBacklightPercent(50U);
    assert(htim8.CCR == 32768);
    reset_trace();
    const int waits_before_empty_frame = notify_calls;
    touchgfx::OSWrappers::signalVSync();
    hal.backPorchExited();
    assert(!touchgfx::OSWrappers::isVSyncAvailable());
    assert(notify_calls == waits_before_empty_frame && packets.empty());

    hal.flushFrameBuffer(touchgfx::Rect(239,239,20,20));
    fail_at=5; hal.backPorchExited();
    assert(htim8.CCR == 0 && g_app_display_status.spi_errors == 1);
    GC9A01_SetBacklightPercent(25U);
    assert(htim8.CCR == 0);
    reset_trace(); hal.backPorchExited();
    expect_window(239,239,239,239);
    assert(packets[5].bytes.size() == 2 && htim8.CCR == 16384);
    reset_trace(); hal.flushFrameBuffer(touchgfx::Rect(300,300,10,10));
    hal.backPorchExited(); assert(packets.empty());
    lcd.stride=479; hal.flushFrameBuffer(touchgfx::Rect(0,0,1,1));
    hal.backPorchExited(); assert(packets.empty() && g_app_display_status.last_status == HAL_ERROR);
    lcd.stride=480; hal.backPorchExited(); assert(!packets.empty());
    assert(std::memcmp(&generated,&hspi1.Init,sizeof(generated)) == 0);
    assert(std::memcmp(&generated_dma,&mock_dma.Init,sizeof(generated_dma))==0);
    reset_trace(); dma_mode=MISSING_CALLBACK; abort_fails=true;
    assert(GC9A01_WriteRectRGB565(0,0,2,2,pixels,3)==HAL_ERROR && !GC9A01_IsReady());
    const size_t old_packets=packets.size();
    assert(GC9A01_WriteRectRGB565(0,0,2,2,pixels,3)==HAL_ERROR && packets.size()==old_packets);
    assert(GC9A01_Init()==HAL_ERROR && packets.size()==old_packets);
    assert(std::equal(dma_snapshot.begin(),dma_snapshot.end(),dma_pending));
    std::puts("PASS: one TE wait per frame, send before drawing, timeout and retry, region merging, RGB565, and DMA recovery.");
}
