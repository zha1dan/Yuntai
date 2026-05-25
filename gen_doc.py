#!/usr/bin/env python3
"""Generate Word document for Yuntai project technical documentation."""

from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH

doc = Document()

style = doc.styles['Normal']
style.font.size = Pt(11)
style.paragraph_format.space_after = Pt(6)

# ===== Cover =====
doc.add_paragraph()
doc.add_paragraph()
title = doc.add_paragraph()
title.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = title.add_run('STM32F103C8T6 手持云台追踪系统')
run.bold = True
run.font.size = Pt(22)

subtitle = doc.add_paragraph()
subtitle.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = subtitle.add_run('技术文档')
run.font.size = Pt(16)
run.font.color.rgb = RGBColor(0x44, 0x44, 0x44)

doc.add_paragraph()
info = doc.add_paragraph()
info.alignment = WD_ALIGN_PARAGRAPH.CENTER
info.add_run('STM32F103C8T6 | MPU6500 | FreeRTOS V10.4.4\n').font.size = Pt(11)
info.add_run('Keil MDK ARMCC V5 | 2x Servo 50Hz PWM\n').font.size = Pt(11)
info.add_run('2026-05-25').font.size = Pt(11)

doc.add_page_break()

# ===== 1. Overview =====
doc.add_heading('1. 项目概述', level=1)
doc.add_paragraph(
    '本项目实现了一个基于 STM32F103C8T6 微控制器、'
    'MPU6500 六轴传感器和双舵机的手持式二轴追踪云台。'
    '用户手持传感器模块做姿态动作，舵机实时跟随模仿，'
    '实现“手转舵跟”的直觉操控体验。'
)

specs = [
    ('主控芯片', 'STM32F103C8T6 (Cortex-M3, 72MHz)'),
    ('存储', '64KB Flash / 20KB SRAM'),
    ('姿态传感器', 'MPU6500 (兼容 MPU6050), 软件 I2C ~100kHz'),
    ('执行器', '2x 舵机, 50Hz PWM, 0-180°'),
    ('实时系统', 'FreeRTOS V10.4.4, 抢占式调度, 1ms Tick'),
    ('控制频率', '100Hz (10ms 周期)'),
    ('调试接口', 'USART3, 115200bps, CH340 USB-TTL'),
    ('工具链', 'Keil MDK V5, ARMCC V5.06'),
    ('标准库', 'STM32F10x StdPeriph Library V3.5.0'),
]
for name, value in specs:
    p = doc.add_paragraph()
    p.add_run(f'{name}: ').bold = True
    p.add_run(value)

# ===== 2. Hardware =====
doc.add_heading('2. 硬件设计', level=1)

doc.add_heading('2.1 引脚分配', level=2)
table = doc.add_table(rows=8, cols=4, style='Light Grid Accent 1')
cells = [
    ['引脚', '外设', '功能', '说明'],
    ['PA0', 'TIM2_CH1', '1号舵机 PWM', 'Yaw / 左右旋转'],
    ['PA1', 'TIM2_CH2', '2号舵机 PWM', 'Pitch / 俯仰旋转'],
    ['PB6', 'GPIO', 'I2C SCL', '软件模拟, 开漏输出'],
    ['PB7', 'GPIO', 'I2C SDA', '方向动态切换'],
    ['PB10', 'USART3_TX', '调试串口', 'CH340 连 PC'],
    ['PB11', 'USART3_RX', '调试串口', '预留'],
]
for i, row_cells in enumerate(cells):
    for j, text in enumerate(row_cells):
        table.rows[i].cells[j].text = text
        if i == 0:
            for run in table.rows[i].cells[j].paragraphs[0].runs:
                run.bold = True

doc.add_heading('2.2 电源', level=2)
doc.add_paragraph('• 舵机: 独立 5V 电源 (充电宝 USB 口直出), 电流 >= 1A')
doc.add_paragraph('• STM32: 3.3V (板载 LDO 或 ST-Link 供电)')
doc.add_paragraph('• MPU6500: 3.3V (GY-521 模块板载 LDO)')
doc.add_paragraph('• 共地: 舵机电源地 + STM32 GND + MPU6500 GND 必须连接')
doc.add_paragraph('• 关键: 不可从 STM32 3.3V 给舵机供电')

doc.add_heading('2.3 舵机 PWM', level=2)
doc.add_paragraph('TIM2, 72MHz → PSC=71 → 1MHz → ARR=19999 → 50Hz')
doc.add_paragraph('CCR = 500 + angle * 2000 / 180')
doc.add_paragraph('0°→500us | 90°→1500us | 180°→2500us')

doc.add_heading('2.4 MPU6500 I2C', level=2)
doc.add_paragraph('软件模拟 I2C, PB6(SCL)+PB7(SDA), 开漏输出+4.7kΩ上拉, ~100kHz')
doc.add_paragraph('SDA 读前切输入+上拉, 写前切回开漏输出')
doc.add_paragraph('兼容: MPU6050(0x68) + MPU6500(0x70), 地址 0xD0(写)/0xD1(读)')

doc.add_page_break()

# ===== 3. Software Architecture =====
doc.add_heading('3. 软件架构', level=1)

doc.add_heading('3.1 分层', level=2)
layers = [
    ('App/', 'app_task.c/h — FreeRTOS 任务: 启动自检 + 追踪控制循环'),
    ('User/', 'main + servo + mpu6050 + mpu6050_i2c + usart_debug'),
    ('FreeRTOS/', 'V10.4.4 内核 + ARM_CM3(RVDS) 移植层'),
    ('Library/', 'STM32F10x StdPeriph Library V3.5.0'),
    ('Startup/', 'startup_stm32f10x_md.s + system_stm32f10x.c + core_cm3'),
]
for name, desc in layers:
    p = doc.add_paragraph()
    p.add_run(f'{name} ').bold = True
    p.add_run(desc)

doc.add_heading('3.2 FreeRTOS 任务', level=2)
table = doc.add_table(rows=3, cols=4, style='Light Grid Accent 1')
cells = [
    ['任务', '优先级', '栈', '功能'],
    ['Start_Task', '2', '512B', '串口→I2C自检→MPU6500配置→10s采集→创建追踪任务→自删'],
    ['Stabilize_Task', '1', '1KB', '100Hz: 读传感器→EMA滤波→角度映射→死区→PWM'],
]
for i, row_cells in enumerate(cells):
    for j, text in enumerate(row_cells):
        table.rows[i].cells[j].text = text
        if i == 0:
            for run in table.rows[i].cells[j].paragraphs[0].runs:
                run.bold = True

doc.add_heading('3.3 启动流程', level=2)
steps = [
    'main() → xTaskCreate(Start_Task) → vTaskStartScheduler()',
    'Servo_Init() + USART_Debug_Init(115200) + SoftI2C_Init()',
    'I2C 总线复位 (9个 SCL 脉冲)',
    'WHO_AM_I 自检 (最多5次重试, 兼容 0x68/0x70)',
    'MPU6050_Init() (唤醒 + 加速度 ±2g + DLPF 5Hz)',
    '10秒原始数据输出 (20行, 500ms间隔)',
    '舵机归中 → xTaskCreate(Stabilize_Task) → vTaskDelete(NULL)',
]
for i, step in enumerate(steps, 1):
    doc.add_paragraph(f'{i}. {step}')

doc.add_heading('3.4 中断向量表映射', level=2)
doc.add_paragraph('#define vPortSVCHandler     SVC_Handler   — 启动第一个任务')
doc.add_paragraph('#define xPortPendSVHandler  PendSV_Handler — 上下文切换')
doc.add_paragraph('#define xPortSysTickHandler SysTick_Handler — 系统节拍(1ms)')

doc.add_page_break()

# ===== 4. Algorithms =====
doc.add_heading('4. 核心算法', level=1)

doc.add_heading('4.1 数据流', level=2)
doc.add_paragraph('MPU6500 —I2C→ ReadAccel(6B) → int16×3 → EMA滤波 → 角度映射 → 死区 → Servo_SetAngle → TIM2 PWM')

doc.add_heading('4.2 EMA低通滤波', level=2)
doc.add_paragraph('公式: filt[n] = filt[n-1] + (raw[n] - filt[n-1]) / K')
doc.add_paragraph('参数 K=8, 约 0.125 平滑系数')
doc.add_paragraph('效果: 抑制传感器高频噪声, K越大越平滑但响应越慢')

doc.add_heading('4.3 加速度→舵机映射', level=2)
doc.add_paragraph('Pitch (2号): angle = 90 + AY * 90 / 16384')
doc.add_paragraph('Yaw (1号):   angle = 90 - AX * 90 / 16384')
doc.add_paragraph('原理: ±1g(±16384) 线性映射到舵机±90°行程')

doc.add_heading('4.4 死区过滤', level=2)
doc.add_paragraph('条件: |目标 - 上次输出| <= 1° → 不更新舵机')
doc.add_paragraph('效果: 消除微小噪声导致的舵机高频抖动')

doc.add_page_break()

# ===== 5. Key Issues =====
doc.add_heading('5. 关键问题与解决方案', level=1)

problems = [
    ('SVC/PendSV/SysTick 空函数导致 FreeRTOS 不运行',
     '在 FreeRTOSConfig.h 中用宏映射将移植层函数直接挂到向量表'),
    ('软件 I2C 无法通信',
     'SDA 动态方向切换 + 时序 0.4μs→7μs + 总线复位'),
    ('WHO_AM_I 返回 0x70',
     '国产模块用 MPU6500 替代 MPU6050, 同时接受 0x68/0x70'),
    ('舵机高频抖动',
     'EMA低通滤波(K=8) + 2°死区'),
    ('31个编译错误',
     '删除 UTF-8 BOM(EF BB BF), ARMCC5 不兼容'),
    ('Keil 首次打开闪退',
     '删除空文件组 + 清除 .uvoptx/.uvguix.lll'),
    ('舵机供电不足',
     '充电宝 USB 5V直供, 去掉 DC-DC, 确保共地'),
]

for problem, solution in problems:
    doc.add_heading(problem, level=2)
    doc.add_paragraph(f'解决: {solution}')

doc.add_page_break()

# ===== 6. Build =====
doc.add_heading('6. 编译与烧录', level=1)
steps = [
    'Keil MDK V5 打开 1.uvprojx',
    'Target: STM32F103C8, ARMCC V5.06',
    'Defines: USE_STDPERIPH_DRIVER, STM32F10X_MD',
    'Include: .\\User;.\\Startup;.\\Library;.\\FreeRTOS\\include;.\\App',
    '-O1, C99 Mode',
    'Rebuild → Download via ST-Link/DAP-Link',
]
for i, step in enumerate(steps, 1):
    doc.add_paragraph(f'{i}. {step}')

# ===== 7. Git History =====
doc.add_heading('7. Git 提交历史 (16 key commits)', level=1)

commits = [
    ('533ffb5', '文档：README + 关键文件头部注释'),
    ('e960d68', 'Pitch取反 + Yaw改用AZ'),
    ('c2981eb', '防抖：EMA低通滤波+ 死区'),
    ('c7946f8', '从稳定模式切换到追踪模式'),
    ('ae07aa3', '串口调试：USART3 + printf'),
    ('22938a6', 'I2C重写：SDA动态方向切换'),
    ('20f6fd6', '兼容MPU6500 WHO_AM_I=0x70'),
    ('bfd5c51', '移除UTF-8 BOM (31个错误)'),
    ('ef309f8', '宏映射替代C包装函数'),
    ('75dd1f8', '补充stack_macros.h'),
    ('70b8296', '移除空文件组解决Keil闪退'),
    ('f09416d', '舵机驱动：TIM2双通道50Hz PWM'),
    ('c79f6e1', '初始化：搭建FreeRTOS环境'),
]
for sha, msg in commits:
    p = doc.add_paragraph()
    p.add_run(f'{sha}  ').font.size = Pt(8)
    p.add_run(msg).font.size = Pt(9)

doc.add_page_break()

# ===== 8. Future =====
doc.add_heading('8. 后续扩展方向', level=1)
items = [
    '陀螺仪 Z轴积分: MPU6500角速度数据积分得到真偏航角',
    'PID控制器: 替代纯比例控制, 提高响应速度和平滑度',
    '互补滤波/Mahony: 融合加速度计+陀螺仪, 提高动态精度',
    'DMP: 利用 MPU6500 内置 DMP 直接输出四元数/欧拉角',
    '三轴云台: 增加第三路舵机实现横滚(Roll)自由度',
    'OLED显示: I2C OLED实时显示角度/状态',
    '无线控制: NRF24L01实现传感器端与云台端分离',
    '参数在线调整: 串口命令动态修改 EMA系数/死区/行程',
]
for i, item in enumerate(items, 1):
    doc.add_paragraph(f'{i}. {item}')

# ===== Save =====
output = 'E:/stm/yuntai/Yuntai/云台项目技术文档.docx'
doc.save(output)
print(f'Done: {output}')
