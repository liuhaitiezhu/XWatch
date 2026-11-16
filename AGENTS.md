# XWatch 项目记忆与约束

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

## 当前 FreeRTOS 接入

- `FreeRTOS/` 从 `C:\Users\1\Desktop\Gwatch\Gwatch\FreeRTOS` 复制，使用原生 FreeRTOS API，未引入 CMSIS-RTOS 包装层。
- `Core/Src/main.c` 完成现有初始化后调用 `App_FreeRTOS_Start()`；应用任务位于 `Core/Src/app_freertos.c`。
- `pa6_toggle`：优先级 2，栈 256 个 32 位字（1024 字节）；PA6 保留 CubeMX 的上电高电平，任务启动后首次等待 3000 ms，此后每 3000 ms 翻转一次，完整周期 6 秒。
- `touchgfx`：优先级 1，栈 2048 个 32 位字（8192 字节）；执行现有 `MX_TouchGFX_Process()`，每轮延时 1 ms。屏幕、触摸和器件驱动不属于本次移植范围。
- RTOS tick 为 1 kHz、动态堆为 32 KiB、MPU/TrustZone 关闭、FPU 上下文保存开启，沿用参考项目的 `FreeRTOSConfig.h`。
- 现有 EXTI7/EXTI15 优先级仍为 0，不可调用 FreeRTOS API（包括 `FromISR`）。需要中断通知等功能时，先向用户说明并由用户在 CubeMX 中调整相关配置。
- 编译与链接检查只能证明软件构建一致性；PA6 的实际电平、3 秒间隔、调度运行及硬件稳定性仍需上板验证。
