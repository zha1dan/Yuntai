#include "app_task.h"
#include "servo.h"
#include "mpu6050.h"
#include "stm32f10x.h"

/* 启动任务 — 初始化外设并创建子任务，完成后自删除 */
void Start_Task(void *pvParameters)
{
    /* 硬件初始化 */
    Servo_Init();     /* TIM2 PWM, 两路舵机归中90° */
    MPU6050_Init();   /* 软件I2C + MPU6050唤醒配置 */

    /* 创建姿态稳定任务 */
    xTaskCreate((TaskFunction_t)Stabilize_Task,
                "Stabilize",
                STABILIZE_TASK_STACK_SIZE,
                NULL,
                STABILIZE_TASK_PRIO,
                NULL);

    vTaskDelete(NULL);
}

/*
 * 姿态稳定任务 — 读MPU6050姿态, PID补偿驱动舵机
 * 周期约10ms(100Hz), 当前用纯比例控制验证通路
 */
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
