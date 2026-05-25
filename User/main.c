/* 系统入口 — 创建Start_Task, 启动FreeRTOS调度器 */
#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "app_task.h"

int main(void)
{
    /* 创建启动任务(硬件初始化在任务中完成) */
    xTaskCreate((TaskFunction_t)Start_Task,
                "Start_Task",
                START_TASK_STACK_SIZE,
                NULL,
                START_TASK_PRIO,
                NULL);

    /* 启动FreeRTOS调度器(此后不再返回) */
    vTaskStartScheduler();

    /* 调度器启动失败才会到达此处 */
    while (1)
    {
    }
}
