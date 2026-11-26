# CST816D 触摸

## 硬件

| 信号 | T128HC-C16-08-TP 引脚 | XWatch |
| --- | --- | --- |
| TP-VDD | FPC2 第 12 脚 | 3.3 V |
| TP-RST | 第 13 脚 | PC9，低有效 |
| TP-SCL | 第 14 脚 | PB6 / I2C1_SCL |
| TP-SDA | 第 15 脚 | PB7 / I2C1_SDA |
| TP-INT | 第 16 脚 | PC7 / EXTI7，上升沿，优先级 0 |

I2C1 使用 CubeMX 的 Fast 模式，CST816D 采用 7 位地址 `0x15`，STM32 HAL 入口使用 `0x2A`。手册给出的 I2C 时钟范围为 10–400 kHz，复位释放后应等至少 100 ms。驱动在触摸任务中将 PC9 拉低约 10 ms，释放后等待 120 ms。[CST816D 手册第 4–9 页](../../CST816D数据手册V1.0.pdf) · [模组规格书第 7 页](../../T128HC-C16-08-TP-V1-产品规格书-20260723.pdf) · [XWatch 原理图](../../XWatch核心板.pdf)

## 软件接入

- EXTI7 回调只更新事件计数。触摸任务以优先级 1 和 384 字静态栈运行，每 5 ms 检查是否有新边沿，并保留 20 ms 补扫，覆盖丢失边沿和松手。当前触摸任务独占 I2C1。新增同总线器件时需明确 I2C1 的访问仲裁。[驱动](../../Core/Src/bsp_cst816d.c) · [任务创建](../../Core/Src/app_freertos.c)
- 连读 `0x02–0x06` 得到指头数、按下/移动/松手状态和 12 位坐标。只上报 0–239 范围内的单点。I2C 读失败时保留上次有效状态。已有按压且距上次有效采样达到 60 ms 时释放触点，再等到读到实际松手才允许新的触点。有效的松手立即上报。引脚和复位来自模组与芯片手册，触点寄存器和事件位对照 Zephyr 的 CST8xx 驱动。[驱动](../../Core/Src/bsp_cst816d.c) · [Zephyr CST8xx](https://github.com/zephyrproject-rtos/zephyr/blob/main/drivers/input/input_cst8xx.c)
- 识别到 `0xA7 = 0xB6` 后尝试开启 `0xFA` 的触摸与变化中断位，并设 `0xFE` 的禁止自动待机位，以支持 I2C 补扫。读回确认后才置 `configured`。控制寄存器未确认时继续尝试读取触点，空闲时每秒重试配置。触摸控制器的空闲功耗需要在实板确认。[Zephyr CST8xx](https://github.com/zephyrproject-rtos/zephyr/blob/main/drivers/input/input_cst8xx.c)
- TouchGFX 的 `sampleTouch(x,y)` 只读取同一份原子快照。当前按原始 X/Y 上报，四角对应方向和跨两次 GUI 采样间隔的快速点击需要实板验证。[TouchGFX 4.26 Touch Coordinates](https://support.touchgfx.com/4.26/docs/development/touchgfx-hal-development/touchgfx-architecture#touch-coordinates) · [触摸适配](../../TouchGFX/target/STM32TouchController.cpp)

调试器可查看 `g_cst816d_status` 的 `chip_id`、`configured`、`irq_events`、`io_errors` 和 `last_status`。上板时比对点按、拖动、松手及上下左右的坐标。若触点读取成功而中断计数不起，先测 PC7 脉冲和形状，再决定是否需要用户在 CubeMX 调整。
