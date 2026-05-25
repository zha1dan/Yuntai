#include "app_task.h"
#include "servo.h"
#include "stm32f10x.h"

/* 启动任务 — 初始化外设并创建子任务，完成后自删除 */
void Start_Task(void *pvParameters)
{
    /* 硬件初始化: 两路舵机PWM, 归中90° */
    Servo_Init();

    /* 创建舵机测试任务 */
    xTaskCreate((TaskFunction_t)Servo_Test_Task,
                "Servo_Test",
                SERVO_TEST_TASK_STACK_SIZE,
                NULL,
                SERVO_TEST_TASK_PRIO,
                NULL);

    /* 创建其他云台任务可在此处添加 */

    /* 启动任务完成后删除自身 */
    vTaskDelete(NULL);
}

/* 舵机测试 — 双舵机循环扫角度, 验证硬件正常 */
void Servo_Test_Task(void *pvParameters)
{
    uint8_t angle = 0;
    int8_t  dir   = 1; /* 1=递增, -1=递减 */

    (void)pvParameters;

    while (1)
    {
        /* 两舵机同步摆动: 0°→180°→0° 循环 */
        Servo_SetAngle(SERVO_YAW,   angle);
        Servo_SetAngle(SERVO_PITCH, angle);

        angle += dir;
        if (angle >= 180) { angle = 180; dir = -1; }
        if (angle == 0)   { dir = 1; }

        vTaskDelay(10); /* 10ms一步, 180步=1.8秒扫完一个方向 */
    }
}
