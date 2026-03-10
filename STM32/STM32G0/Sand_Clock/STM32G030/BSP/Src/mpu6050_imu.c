#include "mpu6050_imu.h"

struct_MpuData MPU_Data = {0};		   // MPU6050原始数据
struct_MpuAng MPU_Angle = {0};		   // 当前角度姿态值
struct_Quaternion NumQ = {1, 0, 0, 0}; // 四元系数
volatile struct_V GyroIntegError = {0};

static float NormAcc;

const float RtA = 57.2957795f;
const float AtR = 0.0174532925f;

// 陀螺仪初始化量程+-2000度每秒于1 / (65536 / 4000) = 0.03051756*2
const float Gyro_G = 0.03051756f * 2;
// 面计算度每秒,转换弧度每秒则 2*0.03051756	 * 0.0174533f = 0.0005326*2
const float Gyro_Gr = 0.0005326f * 2;

/// @brief 四元数解法初始化
/// @param
void IMU_Reset(void)
{
	// 四元数
	NumQ.q0 = 1;
	NumQ.q1 = 0;
	NumQ.q2 = 0;
	NumQ.q3 = 0;
	// 误差
	GyroIntegError.x = 0;
	GyroIntegError.y = 0;
	GyroIntegError.z = 0;
	// 姿态
	MPU_Angle.pitch = 0;
	MPU_Angle.roll = 0;
}

void GetAngle(const struct_MpuData *MpuData, struct_MpuAng *MpuAng, float dt, char *sensor_msg)
{
	sprintf(sensor_msg, "");

	volatile struct_V Gravity, Acc, Gyro, AccGravity;
	float q0_t, q1_t, q2_t, q3_t;

	static float KpDef = 0.5f;
	static float KiDef = 0.0001f; // 0.00001f;

	float NormQuat;
	float HalfTime = dt * 0.5f;

	// 提取等效旋转矩阵中的重力分量
	Gravity.x = 2 * (NumQ.q1 * NumQ.q3 - NumQ.q0 * NumQ.q2);
	Gravity.y = 2 * (NumQ.q0 * NumQ.q1 + NumQ.q2 * NumQ.q3);
	Gravity.z = 1 - 2 * (NumQ.q1 * NumQ.q1 + NumQ.q2 * NumQ.q2);

	// 加速度归一化
	NormAcc = 1 / sqrt(squa(MPU_Data.accX) + squa(MPU_Data.accY) + squa(MPU_Data.accZ));
	// NormAcc = Q_rsqrt(squa(MPU_Data.accX)+ squa(MPU_Data.accY) +squa(MPU_Data.accZ));

	// 计算误差
	Acc.x = MpuData->accX * NormAcc;
	Acc.y = MpuData->accY * NormAcc;
	Acc.z = MpuData->accZ * NormAcc;

	// 向量差乘得出的值
	AccGravity.x = (Acc.y * Gravity.z - Acc.z * Gravity.y);
	AccGravity.y = (Acc.z * Gravity.x - Acc.x * Gravity.z);
	AccGravity.z = (Acc.x * Gravity.y - Acc.y * Gravity.x);

	// 再做加速度积分补偿角速度的补偿值
	GyroIntegError.x += AccGravity.x * KiDef;
	GyroIntegError.y += AccGravity.y * KiDef;
	GyroIntegError.z += AccGravity.z * KiDef;

	// 角速度融合加速度积分补偿值
	Gyro.x = MpuData->gyroX * Gyro_Gr + KpDef * AccGravity.x + GyroIntegError.x; // 弧度制
	Gyro.y = MpuData->gyroY * Gyro_Gr + KpDef * AccGravity.y + GyroIntegError.y;
	Gyro.z = MpuData->gyroZ * Gyro_Gr + KpDef * AccGravity.z + GyroIntegError.z;

	// 一阶龙格库塔法, 更新四元数
	q0_t = (-NumQ.q1 * Gyro.x - NumQ.q2 * Gyro.y - NumQ.q3 * Gyro.z) * HalfTime;
	q1_t = (NumQ.q0 * Gyro.x - NumQ.q3 * Gyro.y + NumQ.q2 * Gyro.z) * HalfTime;
	q2_t = (NumQ.q3 * Gyro.x + NumQ.q0 * Gyro.y - NumQ.q1 * Gyro.z) * HalfTime;
	q3_t = (-NumQ.q2 * Gyro.x + NumQ.q1 * Gyro.y + NumQ.q0 * Gyro.z) * HalfTime;

	NumQ.q0 += q0_t;
	NumQ.q1 += q1_t;
	NumQ.q2 += q2_t;
	NumQ.q3 += q3_t;

	// 四元数归一化
	NormQuat = 1 / sqrt(squa(NumQ.q0) + squa(NumQ.q1) + squa(NumQ.q2) + squa(NumQ.q3));
	NumQ.q0 *= NormQuat;
	NumQ.q1 *= NormQuat;
	NumQ.q2 *= NormQuat;
	NumQ.q3 *= NormQuat;

	// 四元数转欧拉角

#ifdef YAW_GYRO
	*(float *)MpuAng = atan2f(2 * NumQ.q1 * NumQ.q2 + 2 * NumQ.q0 * NumQ.q3, 1 - 2 * NumQ.q2 * NumQ.q2 - 2 * NumQ.q3 * NumQ.q3) * RtA; // yaw
#else
	float yaw_G = MpuData->gyroZ * Gyro_G;
	if ((yaw_G > 1.0f) || (yaw_G < -1.0f)) // 数据太小可以认为是干扰，不是偏航动作
	{
		MpuAng->yaw += yaw_G * dt;
	}
#endif

	MpuAng->pitch = asin(2 * NumQ.q0 * NumQ.q2 - 2 * NumQ.q1 * NumQ.q3) * RtA;
	MpuAng->roll = atan2(2 * NumQ.q2 * NumQ.q3 + 2 * NumQ.q0 * NumQ.q1, 1 - 2 * NumQ.q1 * NumQ.q1 - 2 * NumQ.q2 * NumQ.q2) * RtA; // PITCH

	sprintf(sensor_msg + strlen(sensor_msg), "ROLL:%.2f,PITCH:%.2f,YAW:%.2f",
			MpuAng->pitch,
			MpuAng->roll,
			MpuAng->yaw);
	// printf_usart1("%.f,%.f,%.f\r\n", MpuAng->pitch, MpuAng->roll, MpuAng->yaw);
}

/// @brief 一维卡尔曼滤波
/// @param EKF 卡尔曼滤波参数结构体
/// @param input
void kalmanfiter(struct KalmanFilter *EKF, float input)
{
	EKF->NewP = EKF->LastP + EKF->Q;					// 预测误差协方差
	EKF->Kg = EKF->NewP / (EKF->NewP + EKF->R);			// 计算卡尔曼增益
	EKF->Out = EKF->Out + EKF->Kg * (input - EKF->Out); // 更新状态估计值
	EKF->LastP = (1 - EKF->Kg) * EKF->NewP;				// 验估计误差协方差
}
