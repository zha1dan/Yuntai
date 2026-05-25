#include "LED.h"

/* 初始化LED引脚为推挽输出 */
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin   = LED_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &GPIO_InitStructure);

    LED_OFF(); /* 默认熄灭 */
}

/* 点亮LED(低电平有效时请改为GPIO_ResetBits) */
void LED_ON(void)
{
    GPIO_SetBits(LED_PORT, LED_PIN);
}

/* 熄灭LED */
void LED_OFF(void)
{
    GPIO_ResetBits(LED_PORT, LED_PIN);
}

/* 翻转LED输出电平 */
void LED_Toggle(void)
{
    if (GPIO_ReadOutputDataBit(LED_PORT, LED_PIN) == Bit_RESET)
    {
        GPIO_SetBits(LED_PORT, LED_PIN);
    }
    else
    {
        GPIO_ResetBits(LED_PORT, LED_PIN);
    }
}
