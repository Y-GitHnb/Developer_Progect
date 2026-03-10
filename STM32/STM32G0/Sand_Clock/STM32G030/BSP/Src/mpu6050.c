#include "mpu6050.h"

int16_t MpuOffset[6] = {0}; // MPU6050补偿数值
static volatile int16_t *pMpu = (int16_t *)&MPU_Data;

/// @brief MPU6050 写一个字节
/// @param reg 寄存器地址
/// @param data 数据
/// @return 0,正常
uint8_t MPU_Write_Byte(uint8_t reg, uint8_t data)
{
	HAL_StatusTypeDef def = HAL_OK;

	def = I2C_SOFT_Mem_Write(MPU6050_I2C, MPU_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &data, 1);
	HAL_Delay(100);

	return def;
}

/// @brief MPU6050 读一个字节
/// @param reg 寄存器地址
/// @return 读到的数据
uint8_t MPU_Read_Byte(uint8_t reg)
{
	uint8_t R_Data = 0;

	I2C_SOFT_Mem_Read(MPU6050_I2C, MPU_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &R_Data, 1);
	HAL_Delay(100);

	return R_Data;
}

/// @brief MPU6050 连续写
/// @param reg 寄存器地址
/// @param buf 写入地址
/// @param len 写入长度
/// @return 0,正常
uint8_t MPU_Write_Len(uint8_t reg, uint8_t *buf, uint8_t len)
{
	HAL_StatusTypeDef def = HAL_OK;

	def = I2C_SOFT_Mem_Write(MPU6050_I2C, MPU_ADDR, reg, I2C_MEMADD_SIZE_8BIT, buf, len);
	HAL_Delay(100);

	return def;
}

/// @brief MPU6050 连续读
/// @param reg 要读取的寄存器地址
/// @param buf 读取到的数据存储区
/// @param len 要读取的长度
/// @return 0,正常
uint8_t MPU_Read_Len(uint8_t reg, uint8_t *buf, uint8_t len)
{
	HAL_StatusTypeDef def = HAL_OK;

	def = I2C_SOFT_Mem_Read(MPU6050_I2C, MPU_ADDR, reg, I2C_MEMADD_SIZE_8BIT, buf, len);
	// HAL_Delay(100);

	return def;
}

/// @brief 设置 MPU6050陀螺仪 满量程范围
/// @param fsr 0,±250dps;1,±500dps;2,±1000dps;3,±2000dps
/// @return 0,设置成功
uint8_t MPU_Set_Gyro_Fsr(uint8_t fsr)
{
	return MPU_Write_Byte(MPU_GYRO_CFG_REG, fsr << 3); // 设置陀螺仪满量程范围
}

/// @brief 设置 MPU6050加速度 满量程范围
/// @param fsr 0,±2g;1,±4g;2,±8g;3,±16g
/// @return 0,设置成功
uint8_t MPU_Set_Accel_Fsr(uint8_t fsr)
{
	return MPU_Write_Byte(MPU_ACCEL_CFG_REG, fsr << 3); // 设置加速度传感器满量程范围
}

/// @brief 设置 MPU6050 数字低通滤波器
/// @param lpf 低通滤波频率
/// @return 0,设置成功
uint8_t MPU_Set_LPF(uint16_t lpf)
{
	uint8_t data = 0;

	if (lpf >= 188)
		data = 1;
	else if (lpf >= 98)
		data = 2;
	else if (lpf >= 42)
		data = 3;
	else if (lpf >= 20)
		data = 4;
	else if (lpf >= 10)
		data = 5;
	else
		data = 6;

	return MPU_Write_Byte(MPU_CFG_REG, data); // 设置数字低通滤波器
}

/// @brief 设置 MPU6050 采样率(假定Fs=1KHz)
/// @param rate 4~1000(Hz)
/// @return 0,设置成功
uint8_t MPU_Set_Rate(uint16_t rate)
{
	uint8_t data;

	if (rate > 1000)
		rate = 1000;
	if (rate < 4)
		rate = 4;

	data = 1000 / rate - 1;
	data = MPU_Write_Byte(MPU_SAMPLE_RATE_REG, data); // 设置数字低通滤波器

	return MPU_Set_LPF(rate / 2); // 自动设置LPF为采样率的一半
}

/// @brief 初始化MPU6050
/// @param
/// @return 0,成功
uint8_t MPU_Init(void)
{
	uint8_t res;

	MPU_Write_Byte(MPU_PWR_MGMT1_REG, 0X80); // 复位MPU6050
	MPU_Write_Byte(MPU_PWR_MGMT1_REG, 0X00); // 唤醒MPU6050
	MPU_Set_Gyro_Fsr(3);					 // 陀螺仪传感器,±2000dps
	MPU_Set_Accel_Fsr(0);					 // 加速度传感器,±2g,量程越小，分辨率越高
	MPU_Set_Rate(Sample_Rate);				 // 设置采样率50Hz
	MPU_Write_Byte(MPU_INT_EN_REG, 0X00);	 // 关闭所有中断
	MPU_Write_Byte(MPU_USER_CTRL_REG, 0X00); // I2C主模式关闭
	MPU_Write_Byte(MPU_FIFO_EN_REG, 0X00);	 // 关闭FIFO
	MPU_Write_Byte(MPU_INTBP_CFG_REG, 0X80); // INT引脚低电平有效
	res = MPU_Read_Byte(MPU_DEVICE_ID_REG);

	// IICwriteByte(MPU_PWR_MGMT1_REG, 0x80);
	// IICwriteByte(MPU_SAMPLE_RATE_REG, 0x00);
	// IICwriteByte(MPU_PWR_MGMT1_REG, 0x03);
	// IICwriteByte(MPU_INTBP_CFG_REG, 0x02);
	// IICwriteByte(MPU_CFG_REG, 0x03);
	// IICwriteBits(MPU_GYRO_CFG_REG, 0x03);
	// IICwriteByte(MPU_ACCEL_CFG_REG, 2 << 3);

	if (res == MPU_ADDR) // 器件ID正确
	{
		MPU_Write_Byte(MPU_PWR_MGMT1_REG, 0X01); // 设置CLKSEL,PLL X轴为参考
		MPU_Write_Byte(MPU_PWR_MGMT2_REG, 0X00); // 加速度与陀螺仪都工作
		MPU_Set_Rate(Sample_Rate);				 // 设置采样率为50Hz
	}
	else
		return 1;

	return 0;
}

/// @brief 得到温度值
/// @param  void
/// @return 温度值(扩大100倍)
float MPU_Get_Temperature(void)
{
	uint8_t buf[2];

	MPU_Read_Len(MPU_TEMP_OUTH_REG, buf, 2);

	short raw = (buf[0] << 8) | buf[1];
	float temp = (36.53 + ((double)raw) / 340) * 100;
	// temp = (long)((35 + (raw / 340)) * 65536L);

	return temp / 100.0f;
}

/// @brief 得到陀螺仪值(原始值)
/// @param gx 陀螺仪x轴(带符号)
/// @param gy 陀螺仪y轴(带符号)
/// @param gz 陀螺仪z轴(带符号)
/// @return 0,成功
uint8_t MPU_Get_Gyroscope(short *gx, short *gy, short *gz)
{
	uint8_t buf[6], res;

	res = MPU_Read_Len(MPU_GYRO_XOUTH_REG, buf, 6);
	if (res == 0)
	{
		*gx = ((uint16_t)buf[0] << 8) | buf[1];
		*gy = ((uint16_t)buf[2] << 8) | buf[3];
		*gz = ((uint16_t)buf[4] << 8) | buf[5];
	}
	return res;
}

/// @brief 得到加速度值(原始值)
/// @param ax 加速度x轴(带符号)
/// @param ay 加速度y轴(带符号)
/// @param az 加速度z轴(带符号)
/// @return 0,成功
uint8_t MPU_Get_Accelerometer(short *ax, short *ay, short *az)
{
	uint8_t buf[6], res;

	res = MPU_Read_Len(MPU_ACCEL_XOUTH_REG, buf, 6);
	if (res == 0)
	{
		*ax = ((uint16_t)buf[0] << 8) | buf[1];
		*ay = ((uint16_t)buf[2] << 8) | buf[3];
		*az = ((uint16_t)buf[4] << 8) | buf[5];
	}

	return res;
}

/* 读取MPU6050数据并加滤波 */
void MpuGetData(void)
{
	uint8_t i;
	uint8_t buffer[12];

	// 读取加速度
	I2C_SOFT_Mem_Read(MPU6050_I2C, MPU_ADDR, MPU_ACCEL_XOUTH_REG, I2C_MEMADD_SIZE_8BIT, buffer, 6);
	// 读取陀螺仪
	I2C_SOFT_Mem_Read(MPU6050_I2C, MPU_ADDR, MPU_GYRO_XOUTH_REG, I2C_MEMADD_SIZE_8BIT, &buffer[6], 6);

	for (i = 0; i < 6; i++)
	{
		// 将数据整为16bit，并减去水平校准值
		pMpu[i] = (((int16_t)buffer[i << 1] << 8) | buffer[(i << 1) + 1]) - MpuOffset[i];

		if (i < 3) /* 角加速度卡尔曼滤波 */
		{
			static struct KalmanFilter EKF[3] = {{0.02, 0, 0, 0, 0.001, 0.543}, {0.02, 0, 0, 0, 0.001, 0.543}, {0.02, 0, 0, 0, 0.001, 0.543}};
			kalmanfiter(&EKF[i], (float)pMpu[i]);
			pMpu[i] = (int16_t)EKF[i].Out;
		}

		if (i > 2) /* 角速度一阶互补滤波 */
		{
			uint8_t k = i - 3;
			const float factor = 0.15f;
			static float tBuff[3];
			pMpu[i] = tBuff[k] = tBuff[k] * (1 - factor) + pMpu[i] * factor;
		}
	}
}

/* ------------------------------------------------------------------------- */
