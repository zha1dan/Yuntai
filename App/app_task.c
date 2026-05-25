#include "app_task.h"
#include "LED.h"
#include "stm32f10x.h"

/* 启动任务 — 初始化外设并创建其他任务，完成后自删除 */
void Start_Task(void *pvParameters)
{
    /* 初始化LED引脚(已在main中完成GPIO时钟使能，此处可补充其他外设) */
    LED_Init();

    /* 创建LED点灯任务 */
    xTaskCreate((TaskFunction_t)LED_Task,
                "LED_Task",
                LED_TASK_STACK_SIZE,
                NULL,
                LED_TASK_PRIO,
                NULL);

    /* 创建其他云台任务可在此处添加 */

    /* 启动任务完成后删除自身 */
    vTaskDelete(NULL);
}

/* LED点灯任务 — 1Hz频率闪烁(500ms亮, 500ms灭) */
void LED_Task(void *pvParameters)
{
    (void)pvParameters; /* 未使用参数 */

    while (1)
    {
        LED_Toggle();           /* 翻转LED状态 */
        vTaskDelay(500);        /* 延时500ms → 周期1秒 = 1Hz */
    }
}
