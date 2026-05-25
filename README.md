# STM32F103C8T6 手持云台追踪系统

## 项目概述

基于 STM32F103C8T6 + MPU6500(兼容MPU6050) + 双舵机的手持式二轴追踪云台。手拿传感器做动作，舵机实时跟随，实现直觉操控。

| 组件 | 型号/参数 |
|------|-----------|
| 主控 | STM32F103C8T6 (Cortex-M3, 72MHz, 64KB Flash, 20KB SRAM) |
| 传感器 | MPU6500 (兼容 MPU6050), I2C 软件模拟 |
| 舵机 | 2x SG90/MG996R, 50Hz PWM |
| RTOS | FreeRTOS V10.4.4, 抢占式, 1ms Tick |
| 工具链 | Keil MDK, ARMCC V5.06 |

## 硬件接线

| 引脚 | 功能 | 连接 |
|------|------|------|
| PA0 | TIM2_CH1 | 1号舵机(Yaw/左右) 信号线 |
| PA1 | TIM2_CH2 | 2号舵机(Pitch/俯仰) 信号线 |
| PB6 | I2C SCL | MPU6500 SCL |
| PB7 | I2C SDA | MPU6500 SDA |
| PB10 | USART3 TX | CH340 RX (接PC串口助手) |
| PB11 | USART3 RX | CH340 TX (预留) |

**电源要求**: 舵机独立5V供电(≥1A)，与STM32必须共地。MPU6500用3.3V。不可从STM32 3.3V引脚给舵机供电。

## 软件架构

```
App/app_task.c/h       — 应用层：启动自检 + 追踪任务(EMA滤波+死区)
User/main.c            — 入口：创建Start_Task → 启动FreeRTOS
User/servo.c/h         — TIM2双路50Hz PWM舵机驱动(PA0/PA1)
User/mpu6050.c/h       — MPU6500传感器驱动(I2C读/写/加速度解算)
User/mpu6050_i2c.c/h   — 软件I2C(PB6/PB7, SDA动态方向切换, ~100kHz)
User/usart_debug.c/h   — USART3调试串口(115200, printf风格输出)
FreeRTOS/              — FreeRTOS V10.4.4内核 + ARM_CM3移植层
```

### FreeRTOS 任务

| 任务 | 优先级 | 栈 | 功能 |
|------|--------|-----|------|
| Start_Task | 2 | 512B | 上电→I2C自检→MPU6500初始化→10秒数据采集→创建追踪任务→自删 |
| Stabilize_Task | 1 | 1KB | 100Hz: 读加速度→EMA滤波→舵机映射→死区→PWM输出 |

## 追踪算法

- **Pitch (2号舵机)**: `90 + AY × 90 / 16384` — 加速度Y轴映射俯仰
- **Yaw (1号舵机)**: `90 - AX × 90 / 16384` — 加速度X轴映射偏航
- **EMA低通**: `filt = filt + (raw - filt)/8` (K=8)
- **死区**: 舵机变化 <2° 不更新

## 启动流程

```
上电 → 串口打印 "=== Yuntai MPU6500 Test ==="
     → I2C总线复位(9个SCL脉冲)
     → WHO_AM_I自检(最多5次重试, 兼容0x68/0x70)
     → 初始化加速度计(±2g, 5Hz低通)
     → 10秒原始数据输出(20行AX/AY/AZ)
     → 舵机归中 → 进入追踪模式
```

## 串口调试

USART3, 115200bps, 8N1。输出格式示例:

```
WHO_AM_I[0]: 0x70
WHO_AM_I final: 0x70 OK
AX= 14000  AY= -6300  AZ= -6400
AY= -6300 AZ= -6400  [f] -6200, -6350  ->  P= 92  Y= 88
```

## 编译

1. Keil MDK 打开 `1.uvprojx`
2. Target: STM32F103C8, ARMCC V5
3. Preprocessor: `USE_STDPERIPH_DRIVER, STM32F10X_MD`
4. Include: `.\User;.\Startup;.\Library;.\FreeRTOS\include;.\App`
5. Rebuild → 下载 (ST-Link/DAP-Link)

## 已知局限

1. 仅加速度计定姿, 动态运动时角度不准
2. 无法测绕Z轴旋转(需陀螺仪)
3. 软件I2C占CPU
4. 舵机精度~1-2°

## 目录

```
Yuntai/
├── 1.uvprojx
├── README.md
├── App/          — 应用任务
├── User/         — 驱动层(main/servo/mpu6050/usart)
├── FreeRTOS/     — RTOS内核
├── Startup/      — CMSIS启动
└── Library/      — STM32标准外设库V3.5.0
```
