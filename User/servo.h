#ifndef __SERVO_H
#define __SERVO_H

#include "stm32f10x.h"

/* 舵机通道 */
#define SERVO_YAW    1   /* 1号舵机: 左右 PA0 */
#define SERVO_PITCH  2   /* 2号舵机: 俯仰 PA1 */

/* TIM2 通道对应关系 */
#define SERVO1_TIM_CH  TIM_Channel_1   /* PA0 → TIM2_CH1 */
#define SERVO2_TIM_CH  TIM_Channel_2   /* PA1 → TIM2_CH2 */

void Servo_Init(void);                          /* 初始化TIM2两路PWM, 50Hz */
void Servo_SetAngle(uint8_t ch, uint8_t angle); /* 设置角度 0-180° */

#endif /* __SERVO_H */
