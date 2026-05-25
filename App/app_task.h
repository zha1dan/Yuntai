#ifndef __APP_TASK_H
#define __APP_TASK_H

#include "FreeRTOS.h"
#include "task.h"

/* 任务优先级定义 */
#define START_TASK_PRIO           2   /* 启动任务优先级 */
#define SERVO_TEST_TASK_PRIO      1   /* 舵机测试任务优先级 */

/* 任务栈大小(字) */
#define START_TASK_STACK_SIZE         128
#define SERVO_TEST_TASK_STACK_SIZE    256

/* 任务函数声明 */
void Start_Task(void *pvParameters);        /* 启动任务: 初始化硬件并创建子任务 */
void Servo_Test_Task(void *pvParameters);   /* 舵机测试: 双舵机循环扫角度 */

#endif /* __APP_TASK_H */
