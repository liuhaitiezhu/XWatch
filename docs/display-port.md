# XWatch GC9A01 与 TouchGFX 接入

## 资料与边界

- 模组：T128HC-C16-08-TP，240×240，4 线 SPI，GC9A01；CST816D 触摸不在本次 LCD 驱动接入中。
- 初始化电源、gamma 参数来自 `C:\baidunetdiskdownload\单屏-插接16P-T128HC-C16-08-TP\40-tft_1_28_showpic.rar` 的 `40-tft_1_28_showpic/APP/tftlcd/tftlcd.c`，只取 `TFT==128` 分支。未采用同目录 `1.28寸初始化HSD+GC9A01.txt` 的另一套参数。
- 编写前阅读了项目根目录的 `GC9A01芯片手册.pdf`（V1.0、192 页）、`T128HC-C16-08-TP-V1-产品规格书-20260723.pdf`（引脚表第 7 页）及 `XWatch核心板.pdf` 的 MCU/LCD 图页，并只读检查参考项目已有驱动。
- GC9A01 手册重点：29–30 页串行命令/数据协议、33 页字节中断恢复、78/125/161 页 TE 模式与极性、103 页 Sleep Out、127 页 MADCTL、135 页 RGB565、190 页 4 线 SPI 时序。
- 官方接入文档：[SPI Display Interface](https://support.touchgfx.com/docs/development/touchgfx-hal-development/scenarios/scenarios-spi)、[Real Time Operating System](https://support.touchgfx.com/docs/development/touchgfx-hal-development/scenarios/scenarios-configure-rtos)。本地生成器版本为 4.26.1，具体接口以本地头文件和生成代码为准。
- 不修改 `.ioc`、生成的外设初始化、TouchGFX 生成文件或 Designer 内容；配置修改由用户在 CubeMX 完成。保留本次接入前用户已经添加的图片、页面和生成代码。

## 引脚和 CubeMX 条件

| 功能 | MCU 引脚 | 条件 |
| --- | --- | --- |
| LCD CS | PB0 | GPIO 输出、推挽、无上下拉、初始高；标签 `LCD_CS` |
| SCK | PA5 | SPI1 AF5、Very High |
| MOSI | PB5 | SPI1 AF5、Very High |
| D/C | PA4 | 现有 `LCD_DCX` 输出 |
| Reset | PA8 | 现有 `LCD_NRST` 输出 |
| TE | PB15 | 下降沿 EXTI15、抢占优先级 5 |
| 背光使能 | PC8 | 现有 TIM8_CH3，PSC=0、ARR=65535、启动占空比 0 |
| SPI1 TX DMA | GPDMA1 Channel0 | SPI1_TX、Memory to Peripheral、Normal，源递增、目标固定、Byte/Byte、burst=1，源 Port1、目标 Port0 |
| DMA/SPI 中断 | GPDMA1_Channel0 / SPI1 | 均开启，抢占优先级 5、子优先级 0 |

SPI1 使用主机、只发、8 位、Mode 0、MSB first、软件 NSS，保持现有 /2、80 MHz。软件 NSS 下 PB0 不再由 SPI 硬件驱动，因此生成代码里 `NSSPMode=ENABLE` 不会在 PB0 上产生 NSS 脉冲。

**Master Keep IO State 已由用户在 CubeMX 开启。** 命令和参数仍调用阻塞 `HAL_SPI_Transmit()`，像素使用 `HAL_SPI_Transmit_DMA()`；CS 在完整像素流期间保持低。普通 HAL DMA 每块完成后仍会关闭 SPI，Keep IO State 用于保持块间 SCK 等输出状态；DMA 并不表示 SPI 常开。驱动仅检查该配置，不调用 `HAL_SPI_Init()` 或修改 SPI/GPIO 初始化。关闭时 `GC9A01_Init()` 返回 `HAL_ERROR`，显示任务记录状态后删除自身，PA6 任务可以继续运行。

用户生成的 DMA 硬件优先级为 Low priority / Mid weight，当前只有此 DMA 通道时可以保留，不必强行改成 Low weight。`MX_GPDMA1_Init()` 在 `MX_SPI1_Init()` 前执行；生成代码使用 `__HAL_LINKDMA()` 将该通道关联至 `hspi1.hdmatx`。DMA 字节宽度、方向、源递增、目标固定和普通模式由驱动只读检查，未匹配时拒绝初始化。

SPI 最小写周期为芯片手册表 48 的 10 ns；80 MHz 理论周期为 12.5 ns。满屏 115200 字节的纯线速时间为 11.52 ms，不包含 CPU 打包、HAL、命令、TE 等待和抢占开销；这些计算不证明板级信号质量或实测刷新率。

TIM8 的现有理论 PWM 频率为 160 MHz / 65536 ≈ 2441.4 Hz。驱动不修改频率，只启动 PWM，并通过 CCR 控制背光。开启时 CCR=ARR，接近 100% 占空比；避免在 16 位计数器 ARR=65535 时把 ARR+1 写入 CCR 导致回绕。

## 运行流程

1. `main.c` 保持原有初始化，调用 `App_FreeRTOS_Start()`；PA6 每 3 秒翻转任务保持原样。
2. `touchgfx` 任务（优先级 1、2048 个 32 位栈字）只读检查 TE、SPI1、GPDMA1_Channel0 的 IRQ 优先级，调用 `GC9A01_Init()`。
3. 驱动保持背光关闭，按例程的复位时序发送模组参数，设置 `3A=05`（RGB565）及 `36=08`（例程方向/BGR）。省略例程开头多余的 `11h/05h`：11h 没有参数；保留一次 Sleep Out 和例程的 120 ms 延时。
4. 将例程的 `34h`（TE off）改为 `BA=00`、`35=00`，得到垂直消隐正脉冲；下降沿进入扫描。背光关闭时清黑 GRAM，再发送 Display On。
5. TE ISR 调用 `vSync()` 并以通知 bit 0 唤醒显示任务，不执行 SPI、I2C、绘图或等待。现有 EXTI7 优先级 0 不调用 RTOS API。
6. 显示任务清掉积压的 TE 通知，等待一个新边沿，在任务上下文调用 `OSWrappers::signalVSync()` 和 `MX_TouchGFX_Process()`。NoOS 的 VSync 标志只在显示任务中访问。
7. 生成入口调用 `TouchGFXHAL::backPorchExited()` 时，适配层先发送上一轮已绘制的待发区域。驱动设置 2A/2B/2C 窗口，按帧缓冲的实际行跨度读取 RGB565 像素，复制到独立的静态缓冲区，高字节先发。每块最多 20 行、9600 字节，低于 8 位 HAL DMA 接口的 65535 字节上限，尾块按实际长度发送。
8. 发送结束或当前无待发区域时，调用父类的 `backPorchExited()` 让引擎绘制。`flushFrameBuffer(rect)` 调用父类并裁剪、合并待发区域，整屏刷新的无参回调也走这条路径。生成的 `endFrame()` 完成帧收尾。首次 TE 负责绘制，随后每次 TE 可以先送上一帧再画下一帧。
9. 显示任务发起 DMA 后，阻塞等待独立的静态二值信号量，CPU 可调度其他任务或进入 Idle。只有 `HAL_SPI_TxCpltCallback()` 到达后才复用打包缓冲区；这版 HAL 的普通 DMA 完成回调发生在 SPI EOT 之后，而不是 DMA 通道刚填完 FIFO 时。DMA/SPI 错误回调也通过同一信号量报告失败。该信号量不占用 TE 的通知 bit 0。
10. 成功后清除待传输区域并开启背光。TE 等待超过 100 ms 或传输返回失败时保留该区域，下一次有效 TE 可重试。DMA 等待超过 100 ms、启动失败或收到错误回调时，在任务中调用阻塞 `HAL_SPI_Abort()` 并检查 DMA 是否回到 Ready。中止成功后可以复用缓冲区。若不能确认中止完成，锁定缓冲区、将驱动标记为未就绪，后续写入被拒绝，需要复位恢复。

本实现沿用当前的单全帧缓冲、命令轮询和像素普通 DMA；DMA 配置由用户通过 CubeMX 生成。首次清黑同样使用像素 DMA。刷新速度由 TE、绘图、传输共同决定；当前页面为 landscape，和 HAL 的方形屏默认方向一致。后续 Designer 切换方向时，需要重新核对 `nativeDisplayOrientation` 与 `DISPLAY_ROTATION`，不能套用其他项目的 portrait 设置。

## 验证与上板观察

- `py tests/run_display_tests.py` 用主机 HAL、RTOS 和框架替身编译实际驱动与适配层，验证每帧一次阻塞等 TE、同一次 TE 先送屏再绘制、首帧背光、区域合并、RGB565、DMA 完成与异常恢复。
- `cmake --build --preset Debug --parallel 4` 和 Release 构建生成 `build/<配置>/XWatch.elf/.hex/.bin`。构建时须使用 STM32 ARM 工具链，并将其 bin 置于 PATH 前端，避免选到宿主汇编器。
- 调试器可查看 `g_app_display_status` 中的 `initialized`、`te_events`、`te_timeouts`、`frames_transferred`、`spi_errors`、`last_status` 和 `invalid_priority_irq`。 `g_gc9a01_init_stage` 记录驱动最后进入的初始化阶段。
- `initialized=1` 仅表示软件初始化调用完成；`te_events` 持续增长表示收到了 TE 回调；`frames_transferred` 表示 HAL 发送返回成功。以上均不能代替屏幕肉眼结果、SPI/TE 波形、板级连线和长时间运行验证。
- 显示初始化失败时，`invalid_priority_irq` 非零表示该 IRQ 的抢占优先级未通过检查。驱动进入初始化后，可将 `g_gc9a01_init_stage` 与 `last_status` 对照，区分配置检查、PWM、SPI 命令以及启动清屏 DMA 等阶段。
- 显示侧实板波形和撕裂情况待记录。触摸的接入与验证见 [CST816D 开发记录](development/cst816d.md)。
