#include "app_task.h"
#include "servo.h"
#include "mpu6050.h"
#include "stm32f10x.h"

/* 启动任务 — 初始化外设并创建子任务，完成后自删除 */
void Start_Task(void *pvParameters)
{
    uint8_t i2c_ok;

    Servo_Init(); /* TIM2 PWM, 两路舵机归中90° */

    /* I2C自检: 读MPU6050 WHO_AM_I */
    i2c_ok = MPU6050_Test();
    if (!i2c_ok)
    {
        /*
         * I2C失败! 舵机摆到极限再回中, 反复3次作为错误指示
         * 如果舵机不动 → 供电源问题; 舵机动但MPU6050无响应 → I2C故障
         */
        uint8_t n;
        for (n = 0; n < 3; n++)
        {
            Servo_SetAngle(SERVO_YAW,   0);   /* 1号左极限 */
            Servo_SetAngle(SERVO_PITCH, 0);   /* 2号下极限 */
            vTaskDelay(500);
            Servo_SetAngle(SERVO_YAW,   180); /* 1号右极限 */
            Servo_SetAngle(SERVO_PITCH, 180); /* 2号上极限 */
            vTaskDelay(500);
        }
        Servo_SetAngle(SERVO_YAW,   90); /* 归中 */
        Servo_SetAngle(SERVO_PITCH, 90);
        vTaskDelete(NULL); /* 自删, 不再进入稳定任务 */
        return;
    }

    /* I2C自检通过, 继续初始化 */
    MPU6050_Init();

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
