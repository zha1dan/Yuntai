#include "mpu6050.h"
#include "mpu6050_i2c.h"

/*
 * MPU6050 关键寄存器
 * 加速度量程设为±2g(16384 LSB/g), 低通滤波5Hz
 */
#define REG_PWR_MGMT_1   0x6B
#define REG_ACCEL_CONFIG 0x1C
#define REG_GYRO_CONFIG  0x1B
#define REG_ACCEL_XOUT_H 0x3B
#define REG_GYRO_XOUT_H  0x43
#define REG_CONFIG       0x1A

/* 读MPU6050单寄存器(公开, 供诊断用) */
uint8_t MPU6050_ReadReg(uint8_t reg)
{
    uint8_t val;

    I2C_Start();
    I2C_SendByte(MPU6050_ADDR);     /* 写地址 */
    I2C_SendByte(reg);              /* 寄存器号 */
    I2C_Start();                    /* 重复起始 */
    I2C_SendByte(MPU6050_ADDR | 1); /* 读地址 */
    val = I2C_ReceiveByte_NAck();   /* 单字节, NACK */
    I2C_Stop();

    return val;
}

/* 写入MPU6050寄存器 */
static void MPU6050_WriteReg(uint8_t reg, uint8_t data)
{
    I2C_Start();
    I2C_SendByte(MPU6050_ADDR);     /* 写地址 */
    I2C_SendByte(reg);              /* 寄存器号 */
    I2C_SendByte(data);             /* 数据 */
    I2C_Stop();
}

/* 从MPU6050连续读取多字节 */
static void MPU6050_ReadMulti(uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    I2C_Start();
    I2C_SendByte(MPU6050_ADDR);     /* 写地址 */
    I2C_SendByte(reg);              /* 寄存器号 */
    I2C_Start();                    /* 重复起始 */
    I2C_SendByte(MPU6050_ADDR | 1); /* 读地址 */

    for (i = 0; i < len - 1; i++)
        buf[i] = I2C_ReceiveByte();       /* 前N-1字节发ACK */
    buf[i] = I2C_ReceiveByte_NAck();      /* 末字节发NACK */

    I2C_Stop();
}

/*
 * I2C自检: 读WHO_AM_I(寄存器0x75), 应返回0x68
 * 返回: 1=通过, 0=失败(未连接或I2C不通)
 */
uint8_t MPU6050_Test(void)
{
    uint8_t whoami;

    SoftI2C_Init();

    /* 连续读3次, 防止偶发错误 */
    whoami  = MPU6050_ReadReg(0x75);
    whoami += MPU6050_ReadReg(0x75) - 0x68;
    whoami += MPU6050_ReadReg(0x75) - 0x68;

    return (whoami == 0x68) ? 1 : 0;
}

/* 初始化: 唤醒 → 加速度±2g/5Hz → 陀螺仪±250dps */
void MPU6050_Init(void)
{
    SoftI2C_Init();

    MPU6050_WriteReg(REG_PWR_MGMT_1, 0x00);  /* 唤醒 */
    MPU6050_WriteReg(REG_CONFIG,       0x06); /* DLPF=5Hz */

    MPU6050_WriteReg(REG_ACCEL_CONFIG, 0x00); /* 加速度±2g */
    MPU6050_WriteReg(REG_GYRO_CONFIG,  0x00); /* 陀螺仪±250°/s, LSB=131 */
}

/* 读取原始加速度值 */
void MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6];
    MPU6050_ReadMulti(REG_ACCEL_XOUT_H, buf, 6);
    *ax = ((int16_t)buf[0] << 8) | buf[1];
    *ay = ((int16_t)buf[2] << 8) | buf[3];
    *az = ((int16_t)buf[4] << 8) | buf[5];
}

/* 读取原始角速度(°/s), ±250dps量程 LSB=131 */
void MPU6050_ReadGyro(int16_t *gx, int16_t *gy, int16_t *gz)
{
    uint8_t buf[6];
    MPU6050_ReadMulti(REG_GYRO_XOUT_H, buf, 6);
    *gx = ((int16_t)buf[0] << 8) | buf[1];
    *gy = ((int16_t)buf[2] << 8) | buf[3];
    *gz = ((int16_t)buf[4] << 8) | buf[5];
}

/*
 * 姿态角计算(加速度计法, 仅静态准确)
 * pitch = atan2(ay, az)  绕X轴旋转
 * roll  = atan2(ax, az)  绕Y轴旋转
 * 返回值放大10倍(固定小数), 例如-450=-45.0°
 * 使用整数近似: θ≈tan(θ) 在小角度时(<30°)误差<10%
 */
void MPU6050_GetAttitude(Attitude_t *att)
{
    int16_t ax, ay, az;
    int32_t abs_az;

    MPU6050_ReadAccel(&ax, &ay, &az);

    /* 对az取绝对值(保持符号) — 使用az的实际大小做分母 */
    abs_az = (az >= 0) ? az : -az;

    /*
     * 小角度近似: angle(rad) ≈ opposite/adjacent = ax/az 或 ay/az
     * 转为度并放大10倍: angle*10 ≈ (ax/az) * 573   (1rad=57.3°)
     * 避免浮点运算, 先乘后除防止精度丢失
     */
    if (abs_az > 1000)
    {
        att->pitch = ((int32_t)ay * 573) / abs_az;  /* 度*10, 绕X轴 */
        att->roll  = ((int32_t)ax * 573) / abs_az;  /* 度*10, 绕Y轴 */
    }
    else
    {
        /* az太小说明传感器接近垂直, 角度饱和处理 */
        att->pitch = (ay > 0) ? 900 : -900;
        att->roll  = (ax > 0) ? 900 : -900;
    }

    /* 限幅±90° */
    if (att->pitch >  900) att->pitch =  900;
    if (att->pitch < -900) att->pitch = -900;
    if (att->roll  >  900) att->roll  =  900;
    if (att->roll  < -900) att->roll  = -900;
}
