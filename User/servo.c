/* 舵机驱动 — TIM2双通道50Hz PWM, PA0(1号) PA1(2号), 0-180°→500-2500us */
#include "servo.h"

/*
 * 舵机控制原理:
 *   PWM频率: 50Hz (周期20ms)
 *   脉宽范围: 0.5ms(0°) ~ 2.5ms(180°)  中间值1.5ms(90°)
 *   TIM2配置: 72MHz→PSC=71(分频72)→1MHz计数→ARR=19999(20000个tick=20ms)
 *   CCR范围: 500(0°) ~ 2500(180°)
 */
void Servo_Init(void)
{
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
    TIM_OCInitTypeDef        TIM_OCInitStructure;
    GPIO_InitTypeDef         GPIO_InitStructure;

    /* 使能时钟: TIM2在APB1, GPIOA在APB2 */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /* PA0, PA1 配置为复用推挽输出 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* TIM2 时基: 1MHz计数, 50Hz输出 */
    TIM_TimeBaseStructure.TIM_Prescaler         = 72 - 1;      /* 72MHz/72 = 1MHz */
    TIM_TimeBaseStructure.TIM_CounterMode       = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_Period            = 20000 - 1;   /* 1MHz/20000 = 50Hz */
    TIM_TimeBaseStructure.TIM_ClockDivision     = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

    /* PWM输出配置: CH1(PA0) + CH2(PA1) */
    TIM_OCInitStructure.TIM_OCMode      = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity  = TIM_OCPolarity_High;

    /* CH1 — 1号舵机(左右) */
    TIM_OCInitStructure.TIM_Pulse = 1500; /* 初始90° */
    TIM_OC1Init(TIM2, &TIM_OCInitStructure);
    TIM_OC1PreloadConfig(TIM2, TIM_OCPreload_Enable);

    /* CH2 — 2号舵机(俯仰) */
    TIM_OCInitStructure.TIM_Pulse = 1500; /* 初始90° */
    TIM_OC2Init(TIM2, &TIM_OCInitStructure);
    TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);

    /* 使能TIM2 */
    TIM_Cmd(TIM2, ENABLE);
}

/*
 * 设置舵机角度 0°~180°
 * angle映射: 0°→500us, 180°→2500us
 *   CCR = 500 + angle * (2500-500) / 180
 *       = 500 + angle * 2000 / 180
 */
void Servo_SetAngle(uint8_t ch, uint8_t angle)
{
    uint16_t pulse;

    if (angle > 180) angle = 180;

    /* 500 + angle * 2000/180 ≈ 500 + angle * 11.11 */
    pulse = 500 + (uint32_t)angle * 2000 / 180;

    switch (ch)
    {
        case SERVO_YAW:
            TIM_SetCompare1(TIM2, pulse);
            break;
        case SERVO_PITCH:
            TIM_SetCompare2(TIM2, pulse);
            break;
        default:
            break;
    }
}
