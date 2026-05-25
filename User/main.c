#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "app_task.h"
#include "LED.h"

int main(void)
{
    /* 初始化PA0引脚，先直接点亮LED确认硬件正常 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    LED_Init();
    LED_ON(); /* 此阶段应常亮 — 确认GPIO和LED硬件无问题 */

    /* 创建启动任务 */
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
