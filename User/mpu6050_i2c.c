/* 软件I2C — PB6(SCL)+PB7(SDA) ~100kHz, SDA读前切输入/写前切输出 */
#include "mpu6050_i2c.h"

/*
 * PB7(SDA)动态方向切换 — STM32F1开漏输出下读IDR不稳定,
 * 读SDA前切换到输入模式(带上拉), 写SDA时切回开漏输出
 */
#define SDA_IN()  do { \
    GPIOB->CRL &= 0x0FFFFFFF; \
    GPIOB->CRL |= 0x80000000;  /* CNF=10 MODE=00: 输入+上拉 */ \
    GPIOB->BSRR = I2C_SDA_PIN; /* ODR=1 → 上拉使能 */ \
} while(0)

#define SDA_OUT() do { \
    GPIOB->CRL &= 0x0FFFFFFF; \
    GPIOB->CRL |= 0x30000000;  /* CNF=01 MODE=11: 开漏输出 50MHz */ \
} while(0)

/* SDA输出电平控制 */
#define SDA_H()    GPIOB->BSRR = I2C_SDA_PIN
#define SDA_L()    GPIOB->BRR  = I2C_SDA_PIN
#define SCL_H()    GPIOB->BSRR = I2C_SCL_PIN
#define SCL_L()    GPIOB->BRR  = I2C_SCL_PIN

/* 读SDA电平(需先SDA_IN()) */
#define SDA_READ() (GPIOB->IDR & I2C_SDA_PIN)

/*
 * I2C延时: 标准模式100kHz, 半周期≈5μs
 * 72MHz时 200轮×~2.5周期/轮≈500周期≈7μs (留有余量)
 */
static void I2C_Delay(void)
{
    volatile uint32_t i;
    for (i = 0; i < 200; i++) { __NOP(); }
}

void SoftI2C_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* PB6(SCL), PB7(SDA) 初始化为开漏输出 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Pin   = I2C_SCL_PIN | I2C_SDA_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* 总线空闲: SCL=H, SDA=H */
    SCL_H();
    SDA_H();
}

/*
 * 起始信号: SDA↓ 当 SCL=H
 * 输入: 总线空闲(SDA=H, SCL=H)
 * 预处理: 确保SDA出模式
 */
void I2C_Start(void)
{
    SDA_OUT();
    SDA_H();
    SCL_H();
    I2C_Delay();
    SDA_L();          /* SDA↓ → START */
    I2C_Delay();
    SCL_L();
}

/*
 * 停止信号: SDA↑ 当 SCL=H
 * 预处理: SDA=L, SCL=L → SCL=H → SDA=H(停止)
 */
void I2C_Stop(void)
{
    SDA_OUT();
    SDA_L();
    SCL_H();
    I2C_Delay();
    SDA_H();          /* SDA↑ while SCL=H → STOP */
    I2C_Delay();
}

/*
 * 等待从机ACK: 主机释放SDA, 发SCL第9个脉冲, 读SDA
 * 返回: 0=ACK, 1=NACK
 */
uint8_t I2C_WaitAck(void)
{
    uint8_t ack;

    SDA_IN();         /* 切输入模式准备读 */
    I2C_Delay();
    SCL_H();          /* 第9个SCL上升沿 */
    I2C_Delay();

    if (SDA_READ() == 0)
        ack = 0;      /* 从机拉低 → ACK */
    else
        ack = 1;      /* 从机未响应 → NACK */

    SCL_L();
    SDA_OUT();        /* 切回输出 */
    return ack;
}

/*
 * 发送一字节(MSB先)
 * SCL上升沿从机采样, SCL下降沿主机切换数据
 */
void I2C_SendByte(uint8_t data)
{
    uint8_t i;

    SDA_OUT();
    for (i = 0; i < 8; i++)
    {
        if (data & 0x80)
            SDA_H();
        else
            SDA_L();

        I2C_Delay();
        SCL_H();        /* 从机采样 */
        I2C_Delay();
        SCL_L();

        data <<= 1;
    }
    I2C_WaitAck();
}

/*
 * 接收一字节, 主机应答ACK(SDA↓)
 */
uint8_t I2C_ReceiveByte(void)
{
    uint8_t i, data = 0;

    SDA_IN();         /* 释放SDA, 准备读 */
    for (i = 0; i < 8; i++)
    {
        data <<= 1;
        SCL_H();
        I2C_Delay();

        if (SDA_READ())
            data |= 0x01;

        SCL_L();
        I2C_Delay();
    }

    /* 主机ACK: 切输出, SDA拉低 */
    SDA_OUT();
    SDA_L();
    I2C_Delay();
    SCL_H();
    I2C_Delay();
    SCL_L();

    return data;
}

/*
 * 接收最后一字节, 主机应答NACK(SDA保持高)
 */
uint8_t I2C_ReceiveByte_NAck(void)
{
    uint8_t i, data = 0;

    SDA_IN();
    for (i = 0; i < 8; i++)
    {
        data <<= 1;
        SCL_H();
        I2C_Delay();

        if (SDA_READ())
            data |= 0x01;

        SCL_L();
        I2C_Delay();
    }

    /* 主机NACK: SDA保持高 */
    SDA_OUT();
    SDA_H();
    I2C_Delay();
    SCL_H();
    I2C_Delay();
    SCL_L();

    return data;
}
