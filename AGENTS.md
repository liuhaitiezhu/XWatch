# XWatch 项目记忆与约束

TouchGFX、屏幕和后续模块的接入记录见 [开发记录索引](docs/development/README.md)。

## CubeMX 配置边界

- 禁止修改 CubeMX 生成的配置，包括 `.ioc`、时钟、电源、GPIO、外设初始化、NVIC、中断配置、HAL 时基及自动生成的构建配置。
- 禁止通过驱动或应用启动代码重新初始化、修改寄存器或调整优先级，暗中覆盖 CubeMX 配置；保持 `.ioc` 不变并不等于遵守这一约束。
- 如任务必须调整 CubeMX 配置，直接告诉用户具体的 CubeMX 选项、当前值、建议值和原因，由用户自行修改并重新生成；不得自行修改或代为生成。
- 应用代码优先放入独立的用户文件。需要接入启动或中断时，只编辑 `USER CODE BEGIN/END` 区域；不得修改区域外的生成代码或 TouchGFX 自动生成文件。
- 顶层 `CMakeLists.txt` 标明可由用户修改，可以在用户源码、头文件和链接区域接入手写代码；不要修改 `cmake/stm32cubemx` 或 `cmake/touchgfx` 中的生成文件。
- 原生 FreeRTOS 的 SysTick/SVC/PendSV 由其移植层接管：本次使用 `stm32u5xx_it.c` 的 `USER CODE PM` 区域将生成的空处理函数设为 weak。移植层要求 PendSV/SysTick 优先级 15、SVC 优先级 0，HAL 继续使用现有 TIM6。如果 CubeMX 记录的优先级不同，必须告知用户并由用户在 CubeMX 修改，不能以移植为由隐瞒运行时差异。用户已在 CubeMX 将 PendSV 从 0 改为 15 并重新生成；已核实 `XWatch.ioc` 和 `Core/Src/stm32u5xx_hal_msp.c` 均为 15，启动入口和 weak 声明均保留。后续工作仍须重新核实当前配置。

## 编写驱动前先查资料

- 如果用户已在项目或指定目录中放置对应器件的数据手册，编写或修改驱动之前必须先找到并阅读该器件的手册，同时检查已有的对应驱动。
- 按当前器件型号、版本、引脚和接口核对资料，不得直接套用其他型号或旧项目的假设。如果缺少必要的手册或型号不明确，先说明缺少的资料。

## TouchGFX Designer 生成边界

- TouchGFX Designer 工程及其自动生成文件由用户维护。Codex 不直接修改 `.touchgfx` 或生成文件，也不代为执行会更新这些文件的生成命令。
- 如任务需要修改 Designer 管理的界面、交互、布局、资源或生成选项，直接告诉用户对应的界面和控件、具体操作、当前值、建议值及原因，由用户在 TouchGFX Designer 修改并重新生成。可独立实现的逻辑继续放在手写用户文件中。

## 修改 TouchGFX 前核对官方架构

- 修改 TouchGFX 相关代码前，必须先到 ST TouchGFX 官网找到与当前版本及本次改动对应的架构推荐。对照 XWatch 的生成代码和实际调用链，确认适用的框架入口、回调及硬件适配职责，并在相关开发记录引用官方章节。
- 当前工程使用 TouchGFX 4.26.1。按改动范围查阅 4.26 的 [适配层架构](https://support.touchgfx.com/4.26/docs/development/touchgfx-hal-development/touchgfx-architecture)、[SPI 显示接入](https://support.touchgfx.com/4.26/docs/development/touchgfx-hal-development/scenarios/scenarios-spi)、[RTOS 与 NoOS 接入](https://support.touchgfx.com/4.26/docs/development/touchgfx-hal-development/scenarios/scenarios-configure-rtos) 或 [GUI 后端通信](https://support.touchgfx.com/4.26/docs/development/ui-development/touchgfx-engine-features/backend-communication)。
- 排查滑动界面时，按 [Scrollable Container](https://support.touchgfx.com/4.26/docs/development/ui-development/ui-components/containers/scrollable-container) 核对图片是否为滚动容器的子控件，以及内容是否超出可滚动区域。启动页的布局和触摸验证见 [TouchGFX 接入记录](docs/development/touchgfx.md#启动页滚动)。

## 当前 FreeRTOS 接入

- `FreeRTOS/` 从 `C:\Users\1\Desktop\Gwatch\Gwatch\FreeRTOS` 复制，使用原生 FreeRTOS API，未引入 CMSIS-RTOS 包装层。
- `Core/Src/main.c` 完成现有初始化后调用 `App_FreeRTOS_Start()`；应用任务位于 `Core/Src/app_freertos.c`。
- `pa6_toggle`：优先级 2，栈 256 个 32 位字（1024 字节）；PA6 保留 CubeMX 的上电高电平，任务启动后首次等待 3000 ms，此后每 3000 ms 翻转一次，完整周期 6 秒。
- `touchgfx`：优先级 1，栈 2048 个 32 位字（8192 字节）。`App_Display_Task()` 初始化 GC9A01，收到 TE 后通知 VSync 并执行 `MX_TouchGFX_Process()`。框架通过 `backPorchExited()` 送出已绘制的区域，再绘制下一帧。
- `cst816d` 使用优先级 1 和 384 个 32 位字的静态栈，负责触摸复位和 I2C1 访问。EXTI7 仅累计触摸事件，TouchGFX 从 `sampleTouch()` 读取坐标快照。详见 [CST816D 接入记录](docs/development/cst816d.md)。
- RTOS tick 为 1 kHz、动态堆为 32 KiB、MPU/TrustZone 关闭、FPU 上下文保存开启，沿用参考项目的 `FreeRTOSConfig.h`。
- 用户已通过 CubeMX 将 PB0 改为初始高电平的 GPIO `LCD_CS`、SPI1 改为软件 NSS、PA5/PB5 改为 Very High、PB15 TE 改为下降沿、EXTI15 优先级改为 5。驱动只使用这些配置，不重新初始化外设。软件 NSS 下的 `NSSPMode` 不会驱动 GPIO 片选，不应单独视为配置错误。
- EXTI15 的 TE 通知使用默认通知槽的 bit 0（`1UL << 0`）。ISR 计数、调用 `HAL::vSync()` 并通知任务，SPI 传输在显示任务中执行。EXTI7 仍为优先级 0，不可调用 FreeRTOS API（包括 `FromISR`）。
- SPI1 的 Master Keep IO State 必须由用户在 CubeMX 开启。驱动检测到关闭时返回错误，禁止自动覆盖。TIM8 的 PSC/ARR 保持生成值，仅启动现有 PWM 并设置 CCR 以控制背光；首帧成功前背光关闭。
- 屏幕初始化参数来源于用户提供的 `40-tft_1_28_showpic.rar` 中 `TFT==128` 分支，编写前已核对本地 GC9A01 芯片手册、T128HC-C16-08-TP 规格书和 XWatch 原理图。不要直接替换成同目录另一份 HSD 初始化参数。
- 编译与链接检查只能证明软件构建一致性；PA6 的实际电平、3 秒间隔、调度运行及硬件稳定性仍需上板验证。
