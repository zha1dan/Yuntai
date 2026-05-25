#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "app_task.h"
#include "LED.h"

int main(void)
{
    /* 阶段0: 使能GPIO时钟并点亮LED，验证硬件 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    LED_Init();
    LED_ON(); /* 如果LED亮起→硬件和GPIO配置正确 */

    /* 阶段1: 创建启动任务 */
    xTaskCreate((TaskFunction_t)Start_Task,
                "Start_Task",
                START_TASK_STACK_SIZE,
                NULL,
                START_TASK_PRIO,
                NULL);

    /* 阶段2: 启动调度器 */
    vTaskStartScheduler();
    /* 若调度器成功，此后 FreeRTOS 接管，Start_Task 会调用 LED_Init(LED_OFF)再创建 LED_Task 闪烁 */

    /* 调度器启动失败才会到达此处 — LED 将保持常亮 */
    while (1)
    {
    }
}
