/**
 * 云台追踪应用任务
 * Start_Task: 串口自检→I2C总线复位→WHO_AM_I验证→初始化→创建追踪任务
 * Stabilize_Task: 100Hz主循环(读传感器→EMA滤波→舵机映射→死区→PWM输出)
 * 传感器映射: Pitch(2号)=AY, Yaw(1号)=-AX
 */
#include "app_task.h"
#include "servo.h"
#include "mpu6050.h"
#include "mpu6050_i2c.h"
#include "usart_debug.h"
#include "stm32f10x.h"

/* 启动任务 — 串口诊断→初始化→创建稳定任务 */
void Start_Task(void *pvParameters)
{
    uint8_t whoami;
    int16_t ax, ay, az;

    Servo_Init();
    USART_Debug_Init(115200);
    USART_Debug_SendStr("\r\n=== Yuntai MPU6050 Test ===\r\n");

    /* === 第1步: I2C WHO_AM_I (最多重试5次) === */
    SoftI2C_Init();

    /* 总线复位 */
    for (uint8_t i = 0; i < 9; i++)
    {
        GPIOB->BSRR = I2C_SCL_PIN;
        for (volatile uint32_t d = 0; d < 200; d++) { __NOP(); }
        GPIOB->BRR  = I2C_SCL_PIN;
        for (volatile uint32_t d = 0; d < 200; d++) { __NOP(); }
    }
    vTaskDelay(100);

    whoami = 0;
    for (uint8_t retry = 0; retry < 5; retry++)
    {
        whoami = MPU6050_ReadReg(0x75);
        USART_Debug_Printf("WHO_AM_I[%d]: 0x%02X\r\n", retry, whoami);
        if (whoami == 0x68 || whoami == 0x70) break;
        vTaskDelay(50);
    }

    Servo_SetAngle(SERVO_YAW,   (whoami > 180) ? 180 : whoami);
    Servo_SetAngle(SERVO_PITCH, 90);
    USART_Debug_Printf("WHO_AM_I final: 0x%02X %s\r\n", whoami, (whoami == 0x68 || whoami == 0x70) ? "OK" : "FAIL");

    if ((whoami != 0x68 && whoami != 0x70))
    {
        /* 5次都失败则不断重试, 直到读到正确值 */
        USART_Debug_SendStr("I2C retrying...\r\n");
        while ((whoami != 0x68 && whoami != 0x70))
        {
            vTaskDelay(500);
            whoami = MPU6050_ReadReg(0x75);
            USART_Debug_Printf("WHO_AM_I retry: 0x%02X\r\n", whoami);
        }
        USART_Debug_SendStr("I2C recovered!\r\n");
    }

    /* === 第2步: 初始化 MPU6050 === */
    MPU6050_Init();
    USART_Debug_SendStr("MPU6050 Init OK\r\n");

    /* === 第3步: 打印原始数据10秒 === */
    USART_Debug_SendStr("--- Raw Accel Data ---\r\n");
    for (uint8_t n = 0; n < 20; n++)
    {
        MPU6050_ReadAccel(&ax, &ay, &az);
        USART_Debug_Printf("AX=%6d  AY=%6d  AZ=%6d\r\n", ax, ay, az);
        vTaskDelay(500);
    }

    /* === 第4步: 舵机归中, 创建稳定任务 === */
    Servo_SetAngle(SERVO_YAW,   90);
    Servo_SetAngle(SERVO_PITCH, 90);
    USART_Debug_SendStr("--- Start Stabilize ---\r\n");

    xTaskCreate((TaskFunction_t)Stabilize_Task,
                "Stabilize",
                STABILIZE_TASK_STACK_SIZE,
                NULL,
                STABILIZE_TASK_PRIO,
                NULL);

    vTaskDelete(NULL);
}

/*
 * 追踪任务 — 手拿传感器做动作, 舵机跟随模仿
 * 原始加速度直接映射: 0g→90°(舵机中位), ±1g→0°/180°(极限)
 * 低通滤波 + 死区 消除抖动
 */
void Stabilize_Task(void *pvParameters)
{
    int16_t  ax, ay, az;
    int16_t  pitch_out, yaw_out;
    int16_t  prev_pitch = 90, prev_yaw = 90;
    uint32_t tick = 0;

    /* 滤波累加器: 指数移动平均, K=8(约0.125系数) */
    static int32_t filt_ax = 0, filt_ay = 0;

    (void)pvParameters;

    while (1)
    {
        MPU6050_ReadAccel(&ax, &ay, &az);

        /* 低通滤波: filt = filt + (new - filt) / K */
        filt_ax += (ax - filt_ax) / 8;
        filt_ay += (ay - filt_ay) / 8;

        /* 追踪模式: 舵机跟随滤波后的加速度 */
        pitch_out = 90 + (int32_t)filt_ay * 90 / 16384;
        yaw_out   = 90 - (int32_t)filt_ax * 90 / 16384;

        /* 限幅 */
        if (pitch_out < 0)   pitch_out = 0;
        if (pitch_out > 180) pitch_out = 180;
        if (yaw_out   < 0)   yaw_out   = 0;
        if (yaw_out   > 180) yaw_out   = 180;

        /* 死区: 变化<2度不更新, 避免微小抖动 */
        if (pitch_out < prev_pitch - 1 || pitch_out > prev_pitch + 1)
        {
            Servo_SetAngle(SERVO_PITCH, (uint8_t)pitch_out);
            prev_pitch = pitch_out;
        }
        if (yaw_out < prev_yaw - 1 || yaw_out > prev_yaw + 1)
        {
            Servo_SetAngle(SERVO_YAW,   (uint8_t)yaw_out);
            prev_yaw   = yaw_out;
        }

        /* 每500ms打印 */
        if (tick % 50 == 0)
        {
            USART_Debug_Printf(
                "AX=%6d AY=%6d  [f]%6d,%6d  ->  P=%3d Y=%3d\r\n",
                ax, ay, (int16_t)filt_ax, (int16_t)filt_ay, pitch_out, yaw_out);
        }

        tick++;
        vTaskDelay(10);
    }
}
