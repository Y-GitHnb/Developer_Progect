#ifndef __MPU6050_IMU_H
#define __MPU6050_IMU_H

#include "main.h"

/* 原始数据 */
typedef struct
{
	int16_t accX;
	int16_t accY;
	int16_t accZ;
	int16_t gyroX;
	int16_t gyroY;
	int16_t gyroZ;
} struct_MpuData;

/* 角度姿态 */
typedef struct
{
	float roll;
	float pitch;
	float yaw;
} struct_MpuAng;

/* 四元数系数 */
typedef volatile struct
{
	float q0;
	float q1;
	float q2;
	float q3;
} struct_Quaternion;

/* 陀螺仪积分误差 */
typedef struct
{
	float x;
	float y;
	float z;
} struct_V;

typedef volatile struct
{
	uint8_t unlock;
} struct_ALL_flag;

#define squa(Sq) (((float)Sq) * ((float)Sq))
#define PI 3.1415926535

extern struct_MpuData MPU_Data;
extern struct_MpuAng MPU_Angle;

// 卡尔曼滤波参数结构体
struct KalmanFilter
{
	float LastP; // 上一次协方差
	float NewP;	 // 最新的协方差
	float Out;	 // 卡尔曼输出
	float Kg;	 // 卡尔曼增益
	float Q;	 // 过程噪声的协方差
	float R;	 // 观测噪声的协方差
};

void IMU_Reset(void);
void GetAngle(const struct_MpuData *MpuData, struct_MpuAng *MpuAng, float dt, char *sensor_msg);
void kalmanfiter(struct KalmanFilter *EKF, float input); // 一维卡尔曼滤波

#endif
