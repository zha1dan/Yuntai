#include "app_task.h"
#include "servo.h"
#include "mpu6050.h"
#include "mpu6050_i2c.h"
#include "stm32f10x.h"

/*
 * I2C 诊断: 反复读 WHO_AM_I, 用舵机1显示原始字节值
 * 读到 0x68(104°) 即通过, 舵机归中后退出
 * 超时~5秒未读到则持续显示
 */
static uint8_t I2C_Diagnostic(void)
{
    uint8_t raw, angle, tries = 0;

    SoftI2C_Init();

    /* 总线复位 + 等MPU6050上电 */
    for (uint8_t i = 0; i < 9; i++)
    {
        GPIOB->BSRR = I2C_SCL_PIN;
        for (volatile uint32_t d = 0; d < 200; d++) { __NOP(); }
        GPIOB->BRR  = I2C_SCL_PIN;
        for (volatile uint32_t d = 0; d < 200; d++) { __NOP(); }
    }

    vTaskDelay(100);

    while (tries < 50) /* 最多试50次(50秒) */
    {
        raw   = MPU6050_ReadReg(0x75);
        angle = (raw > 180) ? 180 : raw;
        Servo_SetAngle(SERVO_YAW,   angle);
        Servo_SetAngle(SERVO_PITCH, 90);

        if (raw == 0x68)
        {
            /* 通过! 舵机归中 */
            Servo_SetAngle(SERVO_YAW,   90);
            Servo_SetAngle(SERVO_PITCH, 90);
            return 1;
        }
        vTaskDelay(1000);
        tries++;
    }
    return 0; /* 超时失败 */
}

/* 启动任务 — 诊断→初始化→ 稳定 */
void Start_Task(void *pvParameters)
{
    Servo_Init();

    if (!I2C_Diagnostic())
    {
        /* 超时: 舵机摆极限告警 */
        while (1)
        {
            Servo_SetAngle(SERVO_YAW,   0);
            Servo_SetAngle(SERVO_PITCH, 0);
            vTaskDelay(500);
            Servo_SetAngle(SERVO_YAW,   180);
            Servo_SetAngle(SERVO_PITCH, 180);
            vTaskDelay(500);
        }
    }

    /* I2C自检通过 */
    MPU6050_Init();

    xTaskCreate((TaskFunction_t)Stabilize_Task,
                "Stabilize",
                STABILIZE_TASK_STACK_SIZE,
                NULL,
                STABILIZE_TASK_PRIO,
                NULL);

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
