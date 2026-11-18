# GC9A01 屏幕

XWatch 使用 T128HC-C16-08-TP 模组，分辨率为 240 × 240，屏幕控制器为 GC9A01，采用 4 线 SPI。触摸芯片 CST816D 使用模组的独立触摸接口。帧循环和 GUI 接口见 [TouchGFX 接入](touchgfx.md)。

## 引脚与外设

| 功能 | XWatch 配置 |
| --- | --- |
| CS | PB0，GPIO 推挽，初始高 |
| SCK、MOSI | PA5、PB5，SPI1 AF5、Very High |
| D/C、屏幕复位 | PA4、PA8，GPIO 输出 |
| TE | 模组第 5 脚 → PB15，下降沿 EXTI15 |
| 背光使能 | PC8，TIM8_CH3，接背光驱动 U6 的 EN |
| SPI1 | 主机只发、8 位、Mode 0、MSB first、软件 NSS、80 MHz，Master Keep IO State 已开启 |
| SPI1 TX DMA | GPDMA1 Channel0，Normal，内存到外设，Byte/Byte，源递增、目标固定 |
| TE、SPI、DMA 中断 | EXTI15、SPI1、GPDMA1_Channel0 抢占优先级均为 5 |

引脚和外设以当前生成配置为准。FreeRTOS 可调用 `FromISR` 的中断优先级数值下限为 5。当前触摸 EXTI7 的优先级数值为 0，接入触摸时需要核对中断处理方式。[XWatch.ioc](../../XWatch.ioc) · [SPI1 和 DMA](../../Core/Src/spi.c) · [TIM8](../../Core/Src/tim.c) · [XWatch 原理图](../../XWatch核心板.pdf)

## 初始化与传输

- 初始化参数来自用户提供的 `40-tft_1_28_showpic.rar` 中 `APP/tftlcd/tftlcd.c` 的 `TFT==128` 分支。当前接入写入 `3A=05`（RGB565）、`36=08`（扫描方向和 BGR）及 `BA=00`、`35=00`（垂直消隐正脉冲）。GC9A01 每帧输出一次 TE。手册第 79 页列出的 20–40 Hz 是 TE 时序表的工况，这块板的实际频率需测 PB15 周期或读取 `te_events` 的增量。[初始化命令表](../../Core/Src/bsp_gc9a01.c) · [GC9A01 芯片手册](../../GC9A01芯片手册.pdf) · [模组规格书](../../T128HC-C16-08-TP-V1-产品规格书-20260723.pdf)
- `GC9A01_Init()` 先把背光占空比设为 0 并启动已有 PWM，再复位屏幕、发送命令、退出休眠、用 DMA 清黑显存，最后发送 `Display On (29h)`。后续第一个 TouchGFX 区域成功发送才开背光。运行时写屏出错会关闭背光，发送恢复成功后重新点亮。TIM8 当前 `PSC=0`、`ARR=65535`，驱动通过 `CCR3` 控制亮度。[屏幕驱动](../../Core/Src/bsp_gc9a01.c) · [首帧开背光](../../TouchGFX/target/TouchGFXHAL.cpp)
- `GC9A01_WriteRectRGB565()` 以 `2A/2B/2C` 设置窗口，按源图的行跨度取像素，RGB565 高字节先发送。SPI 命令使用轮询，像素用 DMA，每块最多 20 行或 9600 字节。CS 在整段像素流期间保持低。满屏 115200 字节在 80 MHz 下的纯线速时间为 11.52 ms，实际耗时还包括命令、打包和调度。[窗口与传输实现](../../Core/Src/bsp_gc9a01.c)
- 当前 STM32 HAL 的普通 SPI DMA 传输通过 SPI EOT 后的 `HAL_SPI_TxCpltCallback()` 确认完成。任务在完成信号量返回后复用发送缓冲。出错时尝试中止 SPI 并检查 DMA 状态。中止失败会锁定缓冲并将驱动标记为未就绪，复位后恢复。[屏幕 DMA 等待与中止](../../Core/Src/bsp_gc9a01.c) · [STM32 HAL SPI](../../Drivers/STM32U5xx_HAL_Driver/Src/stm32u5xx_hal_spi.c)

## 开发记录与验证

**2026-11-18。** 在 CPU 仿真中让旧版 ELF 的开机清屏 DMA 完成通知缺失，复现了 `GC9A01_Init()` 失败后进入 `Error_Handler()` 的路径。旧版关闭全局中断后，PA6 也无法等到第一次翻转。新版记录初始化失败并退出显示任务，主机测试和故障注入覆盖了这条路径。用户反馈新版可以运行，原先实板故障的触发点和当前 TE 波形待记录。[显示任务](../../TouchGFX/target/AppDisplay.cpp) · [回归测试](../../tests/display/test_display.cpp)

| 观察项 | 含义 |
| --- | --- |
| `g_gc9a01_init_stage` | 初始化最后进入的阶段，如配置检查、发命令、清屏 DMA 或就绪 |
| `g_app_display_status.initialized`、`last_status` | 显示任务是否已完成初始化，以及最近一次初始化、等待或传输的状态 |
| `invalid_priority_irq` | 初始化前优先级检查被拒绝时记录的 IRQ 编号 |
| `te_events`、`te_timeouts` | 收到的 TE 边沿数与等待超时次数 |
| `frames_transferred`、`spi_errors` | 成功送出的刷新区域数与运行时传输出错次数 |

软件回归使用 `py tests/run_display_tests.py`，目标编译使用 `cmake --build --preset Debug --parallel 4` 或对应的 Release 预设，使用 STM32 ARM 工具链。上板记录 TE 周期、TE 到 SPI 首时钟的延迟、连续更新速率、首次亮屏和背光行为。计数和构建结果记录的是软件路径，屏幕效果以实板波形和画面观察为准。[验证命令与用例](../display-port.md#验证与上板观察)
