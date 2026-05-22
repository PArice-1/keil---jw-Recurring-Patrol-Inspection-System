# 桌面挂轨机器人自动往复巡检系统 

## 项目描述

一款基于stm32f107的机器人在两根限位开关定义的轨道区间内自动往复运动。
机器人从起点出发，遇到终点限位开关自动反向，回到起点后停止。
在运动过程中，每隔5秒通过超声波雷达采集一次距离数据，并同步采集温传感器数据。所有数据通过串口连接电脑打印输出。

---

## 资源使用
- GPIO
- TIMER
- USART
- 超声波雷达
- 温度传感器

---

## 项目分解

### 电机
- **使用资源**：GPIO(PA0, PE12, PB11), TIM2
- **描述**：
  - **PA0+TIM2(CH1)**：输出PWM控制电机**停止运行和**
  - **PE12**：输出0，1控制运动方向
  - **PB11**: 控制电机使能
- **重要文件**：`Drivers/Peripheral/gpio.c/.h`、`Drivers/Peripheral/timer.c/.h`、`Drivers/BSP/bsp_motor.c/.h`

### 采集超声波数据和温度数据
- **使用资源**：GPIO, USART
- **描述**：
  - 上层cpu发送modebus协议内容，分组使用usart发送给传感器
  - usart接受中断每次接受一个字节的数据，进入中断之后，处理这个字节，然后状态机进行转移

---

## 当前电机运行逻辑检查结果（2026-05-19）

### 检查结论
- 从当前代码逻辑看，电机控制链路已经打通，可实现基础运行与限位触发后的非阻塞反向。
- 未在本次检查中进行 Keil 完整编译和实机上电联调，结论基于代码静态检查与文件级诊断。

### 当前控制链路
- `main` 初始化顺序：`NVIC_PriorityGroupConfig` -> `util_systick_init` -> `limit_switch_init` -> `motor_init` -> `motor_start`。
- 限位触发流程：
  - EXTI13/14 中断将 `limit_switch_exti_triggered` 置 1。
  - `SysTick_Handler` 进行 1ms 去抖采样，满足阈值后将 `limit_switch_triggered` 置 1。
  - 主循环持续调用 `limit_switch_trrigered_action` 状态机，执行停机、反向、等待释放、重启。

### 关键文件
- `Application/main.c`
- `Core/stm32f10x_it.c`
- `Drivers/BSP/bsp_limit_switch.c`
- `Drivers/BSP/bsp_motor.c`

### 已知注意点
- 限位开关输入为上拉输入，当前按下判定为低电平（0）。若硬件为相反电平逻辑，请同步调整触发条件。

### 建议上板验证步骤
1. 编译并下载固件。
2. 上电后观察电机是否按设定方向和速度运行。
3. 触发右/左限位开关，观察电机是否执行：停机 -> 反向 -> 等待开关释放 -> 重启。
4. 连续多次触发，确认无卡死、无抖动误触发。
5. 若触发敏感度不合适，调整 `Core/stm32f10x_it.c` 中 `DETECTION_NUM` 和 `ACCEPTION_MIN_NUM`。

