#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

/* LED引脚定义 — PA0 */
#define LED_PORT       GPIOA
#define LED_PIN        GPIO_Pin_0

void LED_Init(void);     /* 初始化LED引脚 */
void LED_ON(void);       /* 点亮LED */
void LED_OFF(void);      /* 熄灭LED */
void LED_Toggle(void);   /* 翻转LED状态 */

#endif /* __LED_H */
