#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* 内核基本配置 */
#define configUSE_PREEMPTION            1       /* 抢占式调度 */
#define configUSE_IDLE_HOOK             0       /* 关闭空闲钩子 */
#define configUSE_TICK_HOOK             0       /* 关闭节拍钩子 */
#define configCPU_CLOCK_HZ              (72000000) /* STM32F103 主频72MHz */
#define configTICK_RATE_HZ              (1000)  /* 节拍频率1kHz，tick=1ms */
#define configMAX_PRIORITIES            (16)    /* 最大优先级数(0-15) */
#define configMINIMAL_STACK_SIZE        (128)   /* 最小任务栈(字，即512字节) */
#define configTOTAL_HEAP_SIZE           ((size_t)(5*1024)) /* 堆大小5KB，STM32F1共20KB SRAM */
#define configMAX_TASK_NAME_LEN         (16)    /* 任务名最大长度 */
#define configUSE_TRACE_FACILITY        0       /* 关闭追踪功能 */
#define configUSE_16_BIT_TICKS          0       /* 使用32位tick计数器 */
#define configIDLE_SHOULD_YIELD         1       /* 空闲任务让出CPU */

/* 中断优先级配置(STM32 NVIC: 4位优先级, 0-15) */
#define configPRIO_BITS                 4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5
#define configKERNEL_INTERRUPT_PRIORITY \
    (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/* FreeRTOS 中断处理函数映射到 CMSIS 向量表名称 */
#define vPortSVCHandler     SVC_Handler
#define xPortPendSVHandler  PendSV_Handler
#define xPortSysTickHandler SysTick_Handler

/* 常用API使能 */
#define INCLUDE_vTaskPrioritySet        1
#define INCLUDE_uxTaskPriorityGet       1
#define INCLUDE_vTaskDelete             1
#define INCLUDE_vTaskCleanUpResources   1
#define INCLUDE_vTaskSuspend            1
#define INCLUDE_vTaskDelayUntil         1
#define INCLUDE_vTaskDelay              1

#endif /* FREERTOS_CONFIG_H */
