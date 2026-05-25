#ifndef __MPU6050_I2C_H
#define __MPU6050_I2C_H

#include "stm32f10x.h"

/* 软件 I2C 引脚: PB6=SCL, PB7=SDA */
#define I2C_SCL_PORT    GPIOB
#define I2C_SDA_PORT    GPIOB
#define I2C_SCL_PIN     GPIO_Pin_6
#define I2C_SDA_PIN     GPIO_Pin_7

void I2C_Init(void);                    /* 初始化 I2C 引脚 */
void I2C_Start(void);                   /* 起始信号 */
void I2C_Stop(void);                    /* 停止信号 */
void I2C_SendByte(uint8_t data);        /* 发送一字节 */
uint8_t I2C_ReceiveByte(void);          /* 接收一字节(主机ACK) */
uint8_t I2C_ReceiveByte_NAck(void);     /* 接收一字节(主机NACK,最后一个字节) */
uint8_t I2C_WaitAck(void);              /* 等待从机应答, 返回0=ACK, 1=NACK */

#endif /* __MPU6050_I2C_H */
