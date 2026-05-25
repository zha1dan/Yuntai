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
 * 姿态稳定任务 — 每10ms读姿态驱动舵机, 每500ms打印一次
 */
void Stabilize_Task(void *pvParameters)
{
    Attitude_t att;
    uint8_t    yaw_target   = 90;
    uint8_t    pitch_target = 90;
    int16_t    yaw_out, pitch_out;
    uint32_t   tick = 0;

    (void)pvParameters;

    while (1)
    {
        MPU6050_GetAttitude(&att);

        pitch_out = (int16_t)pitch_target - att.pitch / 10;
        yaw_out   = (int16_t)yaw_target   - att.roll  / 10;

        if (pitch_out < 0)   pitch_out = 0;
        if (pitch_out > 180) pitch_out = 180;
        if (yaw_out   < 0)   yaw_out   = 0;
        if (yaw_out   > 180) yaw_out   = 180;

        Servo_SetAngle(SERVO_PITCH, (uint8_t)pitch_out);
        Servo_SetAngle(SERVO_YAW,   (uint8_t)yaw_out);

        /* 每500ms打印一次姿态 */
        if (tick % 50 == 0)
        {
            USART_Debug_Printf(
                "Pitch:%4d.%d  Roll:%4d.%d  ->  ServoP:%3d  ServoY:%3d\r\n",
                att.pitch / 10,  (att.pitch % 10 < 0 ? -(att.pitch % 10) : att.pitch % 10),
                att.roll  / 10,  (att.roll  % 10 < 0 ? -(att.roll  % 10) : att.roll  % 10),
                pitch_out, yaw_out);
        }

        tick++;
        vTaskDelay(10);
    }
}
