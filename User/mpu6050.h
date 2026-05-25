#ifndef __MPU6050_H
#define __MPU6050_H

#include "stm32f10x.h"

/* MPU6050 I2C 7位地址=0x68, 8位写地址=0xD0 */
#define MPU6050_ADDR  0xD0

/* 姿态角结构体(度) */
typedef struct
{
    int16_t pitch; /* 俯仰角 * 10, e.g. -450 = -45.0° */
    int16_t roll;  /* 横滚角 * 10 */
} Attitude_t;

void MPU6050_Init(void);                        /* 初始化MPU6050(唤醒+配置) */
uint8_t MPU6050_Test(void);                     /* I2C自检: 读WHO_AM_I, 返回1=通过 */
uint8_t MPU6050_ReadReg(uint8_t reg);           /* 读单寄存器(诊断用) */
void MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az); /* 读原始加速度 */
void MPU6050_GetAttitude(Attitude_t *att);       /* 获取姿态角(已校准) */
void MPU6050_Calibrate(void);                   /* 开机校准: 记录当前姿态为零点 */

#endif /* __MPU6050_H */
