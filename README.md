# 桌面挂轨机器人 — 往复巡检系统

## 概述
- 本项目实现一台基于 STM32F107 的小型挂轨机器人，在两端限位开关之间自动往返巡检；周期性读取挂载在 RS485 总线上的传感器（先读距离，再读温度），并通过调试串口输出运行信息。

## 项目功能
- 电机 PWM 驱动
- 限位开关中断+去抖、限位状态机
- 传感器轮询（距离→温度）
- USART（调试输出）
- DMA 接收处理


## 硬件要求（概览）
- MCU：STM32F107
- 电机驱动：PWM（TIM2），方向/使能由 GPIO 控制。关键引脚（对应代码）示例：
  - PWM 输出：`MOTOR_PWM_GPIO_PIN`（`PA0`，在 `Drivers/Peripheral/timer.h` 定义）
  - 方向：`PE12`（`Drivers/BSP/bsp_motor.h`）
  - 使能：`PB11`（`Drivers/BSP/bsp_motor.h`）
- 限位开关：两个开关连接到 `PC13` / `PC14`（外部中断 EXTI13/14）。
- 传感器（RS485）：接在 `USART1`（`PA9/PA10` TX/RX），RS485 方向由 `PA12` 控制（代码中 `SENSOR_RS485_EN` 宏）。
- 调试输出：`USART3`（用于 `printf` 输出，已在代码中重定向）。

快速上手（编译与上板）
1. 打开 Keil 工程（工程文件在仓库根目录）。
2. 编译并下载固件到目标板。
3. 连接调试串口（`USART3`），串口参数：`115200, N, 8, 1`。
   - Windows: 使用 Tera Term / PuTTY
   - Linux 示例：

```bash
# 替换为你的串口设备名
socat -d -d FILE:/dev/ttyUSB0,raw,echo=0,b115200 STDOUT
```

运行与预期行为
- 上电后：电机按照初始方向和设定速度开始运行。
- 限位行为：当触碰到任一限位开关，系统应执行：停止 → 反向 → 等待限位释放 → 恢复运行。
- 传感器采集：系统每个周期（代码默认 5 秒）进行一次采集轮：先发距离请求并等待回包，再发温度请求并等待回包。调试串口会输出采集结果。

关键串口输出（调试信息示例）
- `Distance: <value>, Temperature: <value>` —— 每 5 秒打印一次缓存的距离和温度（在 `main.c` 中打印）。
- 若启用了时间戳跟踪（代码中已加入），会出现：
  - `APP_SENSOR: send_distance @<ms> ms`
  - `APP_SENSOR: recv_distance @<ms> ms, dist=<value>`
  - `APP_SENSOR: send_temperature @<ms> ms`
  - `APP_SENSOR: recv_temperature @<ms> ms, temp=<value>`

如何测试（建议测试步骤）
1. 上电并观察串口，确认每 5 秒能看到 `Distance/Temperature` 的打印。
2. 人为触发限位开关，观察电机反向与恢复流程（同时观察串口无异常错误）。
3. 若要测传感器延时，观察 `APP_SENSOR` 的时间戳序列，计算发送到接收的延迟：
   - 距离延时 = `recv_distance_time - send_distance_time`
   - 温度延时 = `recv_temperature_time - send_temperature_time`
   - 单轮总耗时 = `recv_temperature_time - send_distance_time`

常见问题与排查要点
- 若长时间没有 `recv_*` 输出：检查 RS485 方向控制、TX/RX 物理连线、传感器供电。
- 若收到回包但 CRC 校验失败：检查 Modbus 帧格式和线缆干扰。
- 若限位触发后不能恢复：检查 EXTI 中断是否触发（可在 `Core/stm32f10x_it.c` 打点或加额外串口输出调试）。

当前已知限制与改进建议
- 当前实现没有为单次传感器请求设置超时重试机制（可能在传感器不响应时导致本轮挂起）。建议增加超时（200–500 ms）与 1–2 次重试策略。
- 建议后续改进：传感器响应统计（平均/最大/失败率）以及可配置的采样周期。

代码位置速查
- 主程序入口：`Application/main.c`
- 传感器逻辑：`Application/app_sensor.c`
- 限位/中断：`Drivers/BSP/bsp_limit_switch.c`、`Core/stm32f10x_it.c`
- 电机驱动：`Drivers/BSP/bsp_motor.c`

如何贡献
- 如果你想让我实现超时重试或统计功能，回复 "实现超时" 或 "加统计"，我会提交对应补丁。

联系方式
- 在仓库中直接发 issue 或把串口日志片段粘贴到对话里，我会协助分析。

