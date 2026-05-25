#include "mpu6050_i2c.h"

/*
 * I2C 标准模式(100kHz)延时: 半个SCL周期≈5μs
 * 72MHz时5μs=360周期, 每轮循环约7周期, 50轮≈350周期≈4.9μs
 */
static void I2C_Delay(void)
{
    volatile uint32_t i;
    for (i = 0; i < 50; i++) { __NOP(); }
}

/* 设置为准双向模式(开漏输出+上拉, 模拟I2C) */
void SoftI2C_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* PB6(SCL), PB7(SDA) — 推挽输出, 靠外部上拉电阻实现线与 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_OD; /* 开漏, 配合外部上拉 */
    GPIO_InitStructure.GPIO_Pin   = I2C_SCL_PIN | I2C_SDA_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(I2C_SCL_PORT, &GPIO_InitStructure);

    /* 初始状态: 总线空闲(SCL=H, SDA=H) */
    GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN);
    GPIO_SetBits(I2C_SDA_PORT, I2C_SDA_PIN);
}

/* SDA高→低时SCL高: 起始信号 */
void I2C_Start(void)
{
    I2C_Delay();
    GPIO_SetBits(I2C_SDA_PORT, I2C_SDA_PIN);
    GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN);
    I2C_Delay();
    GPIO_ResetBits(I2C_SDA_PORT, I2C_SDA_PIN); /* SDA↓ while SCL高 */
    I2C_Delay();
    GPIO_ResetBits(I2C_SCL_PORT, I2C_SCL_PIN);
}

/* SDA低→高时SCL高: 停止信号 */
void I2C_Stop(void)
{
    GPIO_ResetBits(I2C_SDA_PORT, I2C_SDA_PIN);
    GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN);
    I2C_Delay();
    GPIO_SetBits(I2C_SDA_PORT, I2C_SDA_PIN); /* SDA↑ while SCL高 */
    I2C_Delay();
}

/* 从机应答: 主机释放SDA, 发第9个SCL脉冲, 读SDA */
uint8_t I2C_WaitAck(void)
{
    uint8_t ack;

    GPIO_SetBits(I2C_SDA_PORT, I2C_SDA_PIN); /* 释放SDA */
    I2C_Delay();
    GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN); /* SCL↑ */
    I2C_Delay();

    if (GPIO_ReadInputDataBit(I2C_SDA_PORT, I2C_SDA_PIN) == Bit_RESET)
        ack = 0; /* ACK */
    else
        ack = 1; /* NACK */

    GPIO_ResetBits(I2C_SCL_PORT, I2C_SCL_PIN);
    return ack;
}

/* 发送一字节(高位先发), SCL下降沿数据变化, SCL上升沿被采样 */
void I2C_SendByte(uint8_t data)
{
    uint8_t i;

    for (i = 0; i < 8; i++)
    {
        if (data & 0x80)
            GPIO_SetBits(I2C_SDA_PORT, I2C_SDA_PIN);
        else
            GPIO_ResetBits(I2C_SDA_PORT, I2C_SDA_PIN);

        I2C_Delay();
        GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN); /* SCL↑, 从机采样 */
        I2C_Delay();
        GPIO_ResetBits(I2C_SCL_PORT, I2C_SCL_PIN);

        data <<= 1;
    }
    I2C_WaitAck(); /* 等第9位ACK */
}

/* 接收一字节, 主机发ACK */
uint8_t I2C_ReceiveByte(void)
{
    uint8_t i, data = 0;

    GPIO_SetBits(I2C_SDA_PORT, I2C_SDA_PIN); /* 释放SDA */

    for (i = 0; i < 8; i++)
    {
        data <<= 1;
        GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN); /* SCL↑ */
        I2C_Delay();

        if (GPIO_ReadInputDataBit(I2C_SDA_PORT, I2C_SDA_PIN) != Bit_RESET)
            data |= 0x01;

        GPIO_ResetBits(I2C_SCL_PORT, I2C_SCL_PIN);
        I2C_Delay();
    }

    /* 主机发ACK: SDA拉低 */
    GPIO_ResetBits(I2C_SDA_PORT, I2C_SDA_PIN);
    I2C_Delay();
    GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN);
    I2C_Delay();
    GPIO_ResetBits(I2C_SCL_PORT, I2C_SCL_PIN);

    return data;
}

/* 接收最后一个字节, 主机发NACK */
uint8_t I2C_ReceiveByte_NAck(void)
{
    uint8_t i, data = 0;

    GPIO_SetBits(I2C_SDA_PORT, I2C_SDA_PIN);

    for (i = 0; i < 8; i++)
    {
        data <<= 1;
        GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN);
        I2C_Delay();

        if (GPIO_ReadInputDataBit(I2C_SDA_PORT, I2C_SDA_PIN) != Bit_RESET)
            data |= 0x01;

        GPIO_ResetBits(I2C_SCL_PORT, I2C_SCL_PIN);
        I2C_Delay();
    }

    /* 主机发NACK: SDA保持高 */
    GPIO_SetBits(I2C_SDA_PORT, I2C_SDA_PIN);
    I2C_Delay();
    GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN);
    I2C_Delay();
    GPIO_ResetBits(I2C_SCL_PORT, I2C_SCL_PIN);

    return data;
}
