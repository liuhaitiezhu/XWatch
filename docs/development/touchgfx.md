# TouchGFX 接入

TouchGFX 负责界面状态、绘制和帧回调。XWatch 的手写代码负责初始化屏幕、把物理 TE 边沿接给框架的 VSync 接口，以及把已绘制的像素送进屏幕显存。GUI 帧循环沿用框架的标准入口。

## ST 官方接口

| 官方接口或职责 | XWatch 接入位置 |
| --- | --- |
| **Custom Display Interface** 由应用实现屏幕驱动和帧缓冲传输。 | `TouchGFXHAL` 提供帧缓冲适配，GC9A01 驱动提供窗口和 SPI DMA 传输。[SPI Display Interface](https://support.touchgfx.com/4.26/docs/development/touchgfx-hal-development/scenarios/scenarios-spi#user-code) |
| `HAL::vSync()` 记录垂直同步，`OSWrappers::signalVSync()` 让引擎获得待处理的同步事件。 | 物理来源是屏幕 TE。当前 EXTI15 回调记录同步并通知任务，任务在调用框架入口前执行 `signalVSync()`。[Abstraction Layer Architecture](https://support.touchgfx.com/4.26/docs/development/touchgfx-hal-development/touchgfx-architecture#synchronize-touchgfx-engine-main-loop-with-display-transfer) |
| `MX_TouchGFX_Process()` 进入生成的 `touchgfx_taskEntry()`。`No OS` 入口在 VSync 标志有效时推进一轮 GUI。 | 生成器的 `tgfx_oswrapper` 为 `NoOS`，工程在原生 FreeRTOS 的 `touchgfx` 任务调用该入口。ST 文档中的 FreeRTOS CMSIS 示例适用于相应的 OSAL 生成方式。[Real Time Operating System](https://support.touchgfx.com/4.26/docs/development/touchgfx-hal-development/scenarios/scenarios-configure-rtos#no-os) |
| `flushFrameBuffer(rect)` 报告绘制完成的区域。帧缓冲的读写同步由适配层与引擎配合。 | `flushFrameBuffer(rect)` 合并待发矩形，`backPorchExited()` 按行跨度发送已完成的绘制。生成父类负责 `endFrame()` 的帧收尾。[Abstraction Layer Architecture](https://support.touchgfx.com/4.26/docs/development/touchgfx-hal-development/touchgfx-architecture#handle-framebuffer-transfer-to-display) |

## 当前代码路径

1. `main()` 初始化外设和 TouchGFX，再进入 `App_FreeRTOS_Start()`。`touchgfx` 任务以优先级 1、2048 个 32 位字的栈启动。任务先执行 `GC9A01_Init()`，成功后发布供 TE ISR 使用的任务句柄。[main.c](../../Core/Src/main.c) · [app_freertos.c](../../Core/Src/app_freertos.c) · [AppDisplay.cpp](../../TouchGFX/target/AppDisplay.cpp)
2. PB15 下降沿触发 EXTI15。回调增加 `te_events`，调用 `HAL::vSync()`，并设置任务默认通知槽的 bit 0。显示任务先以零等待清掉发送或绘制期间积压的边沿，再最多阻塞 100 ms 等新 TE。收到后设置 NoOS VSync 标志并调用 `MX_TouchGFX_Process()`。FreeRTOS 的 1 ms SysTick 提供任务延时，HAL 的时基由 TIM6 提供。[AppDisplay.cpp](../../TouchGFX/target/AppDisplay.cpp) · [FreeRTOSConfig.h](../../FreeRTOS/include/FreeRTOSConfig.h) · [HAL 时基](../../Core/Src/stm32u5xx_hal_timebase_tim.c)
3. 生成的 `touchgfx_taskEntry()` 通过框架入口调用 `TouchGFXHAL::backPorchExited()`。有待发区域时，适配层按 `lcd().framebufferStride()` 计算像素位置，通过 `GC9A01_WriteRectRGB565()` 完成发送。成功后清除待发区域并开启背光。TE 超时和发送失败时保留待发区域，后续 TE 到来时可重试。[生成入口](../../TouchGFX/target/generated/TouchGFXConfiguration.cpp) · [TouchGFXHAL.cpp](../../TouchGFX/target/TouchGFXHAL.cpp)
4. 适配层调用生成父类的 `backPorchExited()`，由 `HAL::tick()` 处理下一帧。引擎绘制到一个 240 × 240 RGB565 帧缓冲，共 115200 字节。`flushFrameBuffer(rect)` 将变化区域裁剪并合并到 `pending_area`。帧末 `TouchGFXHAL::endFrame()` 转交生成父类收尾并清除 NoOS VSync 标志。[生成 HAL](../../TouchGFX/target/generated/TouchGFXGeneratedHAL.cpp) · [HAL.hpp](../../Middlewares/ST/touchgfx/framework/include/touchgfx/hal/HAL.hpp) · [OSWrappers.cpp](../../TouchGFX/target/generated/OSWrappers.cpp)

## TE 同步与帧缓冲区

**2026-11-18。** 将过去的两次 TE 等待收敛为一次。首个 TE 让引擎画 A，第二个 TE 送 A 再画 B，第三个 TE 就可以送 B。静止画面仍按 VSync 处理引擎事件，有待发区域时才产生 SPI 像素传输。ST 的 SPI 示例使用同一个 TE 下降沿通知引擎，并启动已有待发区域的传输。[ST SPI 单帧缓冲示例](https://support.touchgfx.com/4.26/docs/development/touchgfx-hal-development/scenarios/scenarios-spi#user-code)

- 上一帧发送与下一帧绘制都在显示任务内串行执行。上一帧 SPI 完成后，框架才写入下一帧的像素。连续刷新能否达到每个 TE 送一次，取决于 SPI 发送加下一帧绘制是否能在一个 TE 周期内完成。[TouchGFXHAL.cpp](../../TouchGFX/target/TouchGFXHAL.cpp) · [屏幕驱动](../../Core/Src/bsp_gc9a01.c)
- 主机回归覆盖同一个边沿先传输再绘制、连续相邻边沿送屏、丢弃旧通知、超时后保留区域、空区域和首帧背光。实板用持续变化画面对照 `te_events`、`frames_transferred`，并测量 PB15 下降沿到首个 SPI 时钟的延迟和画面是否撕裂。[显示回归测试](../../tests/display/test_display.cpp)
- Debug 与 Release 的目标 ELF 均通过 CPU 仿真检查。使用模拟 TE 与 SPI 完成事件时，第一个 TE 执行引擎绘制，第二个 TE 在下一次引擎绘制前完成 12 块首帧像素发送，生成的 `endFrame()` 正常收尾。

华清 `25-1_STM32U575_TouchGFX_Display` 的 `Core/Src/main.c` 用 TIM16 每 20 ms 通知 VSync，随后由 `MX_TouchGFX_Process()` 驱动界面。`TouchGFX/target/TouchGFXHAL.cpp` 的原生绘制回调负责 ILI9341 像素传输。参考的是框架入口和板级传输的分工。XWatch 使用本板的 PB15 硬件 TE、GC9A01 及现有 SPI1 DMA 配置。

启动页的 `Slide East` 在 `TouchGFXHAL::initialize()` 中注册独立的 240 × 240 RGB565 动画缓冲，占用 115200 字节 RAM。手写链接脚本把主帧缓冲和两个绘图临时缓冲放到启动代码清零的 `NOLOAD` 段，烧录镜像省去这些缓冲的全零副本。[HAL](../../TouchGFX/target/TouchGFXHAL.cpp) · [链接脚本](../../cmake/touchgfx-buffers.ld) · [ST Animation Storage](https://support.touchgfx.com/4.24/docs/development/ui-development/touchgfx-engine-features/animation-storage) · [ST 4.26 HAL API](https://support.touchgfx.com/4.26/docs/api/classes/classtouchgfx_1_1_h_a_l#setanimationstorage)

## 启动页滚动

Designer 生成的启动页把 `image1` 和 `scrollableContainer1` 并列放在页面根容器。此时滚动容器为空，拖动事件没有可移动的内容。[生成页面](../../TouchGFX/generated/gui_generated/src/screen_screen/screenViewBase.cpp) · [ST Scrollable Container](https://support.touchgfx.com/4.26/docs/development/ui-development/ui-components/containers/scrollable-container)

手写 `screenView` 构造时将图片加入滚动容器，并把容器视口设为屏幕背景的 240 × 240。图片仍从 `Y=70` 开始，高度为 240，因此内容向下超出视口 70 像素。上滑可露出图片底部，垂直拖动和边界由 TouchGFX 自己处理。若后续在 Designer 中已将图片设为滚动容器的子控件，构造函数会跳过这段接入。[screenView.cpp](../../TouchGFX/gui/src/screen_screen/screenView.cpp)

## 菜单列表项图像切换

`Screen1` 中的 `scrollList1` 包含 9 个逻辑条目（`50` 高、`5` 边距），由 Designer 分配 6 个复用的 `MenuItem` 槽位。框架在 `Screen1ViewBase::setupScreen()` 调用 `scrollList1.initialize()` 及滚动复用槽位时，经 `updateItemCallbackHandler` 分发到虚函数 `scrollList1UpdateItem()`。[生成基类](../../TouchGFX/generated/gui_generated/src/screen1_screen/Screen1ViewBase.cpp) · [ST Scroll List](https://support.touchgfx.com/4.26/docs/development/ui-development/ui-components/containers/scroll-list)

`Screen1View` 用同一张表按 `itemIndex`（`0`~`8`）查找 160 × 50 图标和目标页面。`scrollList1UpdateItem()` 调用 `MenuItem::setBitmap()` 更新复用控件。`setItemSelectedCallback()` 接收列表点选，`FrontendApplication` 通过共用的延迟切屏逻辑进入子页。各子页由 Designer 生成的 `flexButton1` 返回 `Screen1`。[MenuItem](../../TouchGFX/gui/src/containers/MenuItem.cpp) · [Screen1View](../../TouchGFX/gui/src/screen1_screen/Screen1View.cpp) · [FrontendApplication](../../TouchGFX/gui/src/common/FrontendApplication.cpp) · [ST Scroll List](https://support.touchgfx.com/4.26/docs/development/ui-development/ui-components/containers/scroll-list)

`Screen1View` 根据复用控件的屏幕矩形和 `ScrollList::getItem()` 确认按下、松手与选中回调对应同一个逻辑项。点到间距或按下后松在另一个表项上时留在菜单。点击与拖动事件仍由基类分发。[视图实现](../../TouchGFX/gui/src/screen1_screen/Screen1View.cpp) · [ST ScrollList API](https://support.touchgfx.com/4.26/docs/api/classes/classtouchgfx_1_1_scroll_list)

## 屏幕亮度调节

`setting_btnView` 进入时从 `Model` 恢复 `slider1` 的位置，随后注册数值变化回调。滑动时，回调经 `setting_btnPresenter` 更新 `Model`，STM32 固件再调用 `GC9A01_SetBacklightPercent()`。滑块范围沿用 Designer 的 0～100，驱动把低于 5 的值按 5% 输出。开机默认满亮，亮度值在切页后保留到本次关机或复位。[亮度页](../../TouchGFX/gui/src/setting_btn_screen/setting_btnView.cpp) · [ST Slider 回调](https://support.touchgfx.com/4.26/docs/development/ui-development/ui-components/miscellaneous/slider#user-code) · [ST GUI 后端通信](https://support.touchgfx.com/4.26/docs/development/ui-development/touchgfx-engine-features/backend-communication)

背光占空比由 `TIM8_CH3` 的比较值 `CCR3` 控制。首帧成功前和写屏出错时保持关背光，恢复成功时使用已选的占空比。滑块和送屏状态均在同一显示任务中更新。[背光驱动](../../Core/Src/bsp_gc9a01.c) · [屏幕接入](gc9a01-display.md)

## 后续传感器接入 GUI

需要周期采样或总线等待的传感器可由独立任务处理，再通过原生 FreeRTOS 消息通道发布读数。GUI 在 [Model::tick()](../../TouchGFX/gui/src/model/Model.cpp) 中以零等待读取新数据，经 Model 和 Presenter 更新界面。每个传感器的记录补充采样周期、数据单位、有效状态、通信接口及并发规则。[Backend Communication](https://support.touchgfx.com/4.26/docs/development/ui-development/touchgfx-engine-features/backend-communication#sampling-from-secondary-task)

CST816D 通过 TouchGFX 标准输入接口接入。`STM32TouchController::sampleTouch()` 读取触摸任务发布的单点坐标快照，引擎处理点击、拖动和松手。[CST816D 接入](cst816d.md) · [Touch Coordinates](https://support.touchgfx.com/4.26/docs/development/touchgfx-hal-development/touchgfx-architecture#touch-coordinates)
