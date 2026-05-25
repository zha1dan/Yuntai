#include "app_task.h"
#include "servo.h"
#include "mpu6050.h"
#include "mpu6050_i2c.h"
#include "stm32f10x.h"

/*
 * I2C 原始值诊断: 读 WHO_AM_I, 把返回的字节映射到舵机1的角度
 * 0x68(104°) = 正确  0xFF(180°极限) = 全NACK(从机未响应)  其他值 = 数据错
 * 舵机2保持90°参照
 */
static void I2C_Diagnostic(void)
{
    uint8_t raw;
    uint8_t angle;

    SoftI2C_Init();

    /* 总线复位: 发9个SCL脉冲清从机状态 */
    for (uint8_t i = 0; i < 9; i++)
    {
        GPIOB->BSRR = I2C_SCL_PIN;  /* SCL↑ */
        for (volatile uint32_t d = 0; d < 200; d++) { __NOP(); }
        GPIOB->BRR  = I2C_SCL_PIN;  /* SCL↓ */
        for (volatile uint32_t d = 0; d < 200; d++) { __NOP(); }
    }

    vTaskDelay(100); /* 等 MPU6050 上电稳定 */

    while (1)
    {
        raw   = MPU6050_ReadReg(0x75);           /* 读 WHO_AM_I */
        angle = (raw > 180) ? 180 : raw;         /* 0-180限幅 */
        Servo_SetAngle(SERVO_YAW,   angle);      /* 1号显示读回值 */
        Servo_SetAngle(SERVO_PITCH, 90);         /* 2号参照 */
        vTaskDelay(1000);                        /* 1秒读一次 */
    }
}

/* 启动任务 — 先跑诊断 */
void Start_Task(void *pvParameters)
{
    Servo_Init();
    I2C_Diagnostic(); /* 进入原始值诊断循环, 不再返回 */
    vTaskDelete(NULL);
}

void Stabilize_Task(void *pvParameters)
{
    Attitude_t att;
    uint8_t    yaw_target   = 90; /* 左右期望角度(0-180°) */
    uint8_t    pitch_target = 90; /* 俯仰期望角度 */
    int16_t    yaw_out, pitch_out;

    (void)pvParameters;

    while (1)
    {
        MPU6050_GetAttitude(&att);

        /*
         * 比例控制: 舵机=90° - 姿态角偏差
         * att.pitch/roll 单位为 度*10, 伺服SetAngle单位0-180°
         * 简化: 偏差除以10得到度数, 直接加减
         */
        pitch_out = (int16_t)pitch_target - att.pitch / 10;
        yaw_out   = (int16_t)yaw_target   - att.roll  / 10;

        /* 限幅0-180° */
        if (pitch_out < 0)   pitch_out = 0;
        if (pitch_out > 180) pitch_out = 180;
        if (yaw_out   < 0)   yaw_out   = 0;
        if (yaw_out   > 180) yaw_out   = 180;

        Servo_SetAngle(SERVO_PITCH, (uint8_t)pitch_out);
        Servo_SetAngle(SERVO_YAW,   (uint8_t)yaw_out);

        vTaskDelay(10); /* 10ms控制周期 */
    }
}
