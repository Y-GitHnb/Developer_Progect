#include "max7219_fun.h"

uint8_t show_one_arr[8][8] = {0}, show_tow_arr[8][8] = {0}; // 显示数组
uint8_t before_x, before_y, now_x, now_y;

const uint8_t square_arr1[][8] = {
	{0x00, 0x7E, 0x42, 0x42, 0x42, 0x42, 0x42, 0x7E}, // 0 // 0度
	{0x00, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02}, // 1
	{0x00, 0x7E, 0x02, 0x02, 0x7E, 0x40, 0x40, 0x7E}, // 2
	{0x00, 0x7E, 0x02, 0x02, 0x7E, 0x02, 0x02, 0x7E}, // 3
	{0x00, 0x42, 0x42, 0x42, 0x7E, 0x02, 0x02, 0x02}, // 4
	{0x00, 0x7E, 0x40, 0x40, 0x7E, 0x02, 0x02, 0x7E}, // 5
	{0x00, 0x7E, 0x40, 0x40, 0x7E, 0x42, 0x42, 0x7E}, // 6
	{0x00, 0x7E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02}, // 7
	{0x00, 0x7E, 0x42, 0x42, 0x7E, 0x42, 0x42, 0x7E}, // 8
	{0x00, 0x7E, 0x42, 0x42, 0x7E, 0x02, 0x02, 0x7E}, // 9
};

const uint8_t square_arr2[][8] = {
	{0x00, 0x00, 0x6C, 0xFE, 0xFE, 0x7C, 0x38, 0x10}, // 爱心 // 0度
	{0x3C, 0x42, 0xA5, 0x81, 0xA5, 0x99, 0x42, 0x3C}, // 笑脸
};

const uint8_t square_arr3[][8] = {
	{0x8, 0x4, 0x2, 0xFF, 0xFF, 0x2, 0x4, 0x8},		  // => // 0度
	{0xFE, 0xBA, 0x92, 0xBA, 0x92, 0x9A, 0xBA, 0xFE}, // 国
};

const uint8_t dispCode[][8] = {
	{0x00, 0x38, 0x44, 0x42, 0x42, 0x22, 0x1c, 0x00}, // 0 // 45度
	{0x00, 0x40, 0x60, 0x50, 0x0a, 0x04, 0x08, 0x00}, // 1
	{0x00, 0x30, 0x48, 0x48, 0x0a, 0x0c, 0x08, 0x00}, // 2
	{0x00, 0x30, 0x48, 0x4c, 0x12, 0x02, 0x0c, 0x00}, // 3
	{0x00, 0x40, 0x60, 0x54, 0x48, 0x54, 0x22, 0x00}, // 4
	{0x00, 0x10, 0x20, 0x4c, 0x32, 0x02, 0x0c, 0x00}, // 5
	{0x00, 0x30, 0x40, 0x4c, 0x32, 0x12, 0x0c, 0x00}, // 6
	{0x00, 0x10, 0x28, 0x48, 0x08, 0x04, 0x02, 0x00}, // 7
	{0x00, 0x30, 0x48, 0x4c, 0x32, 0x12, 0x0c, 0x00}, // 8
	{0x00, 0x30, 0x48, 0x4c, 0x32, 0x02, 0x0c, 0x00}, // 9
	{0x18, 0x24, 0x22, 0x91, 0x49, 0x26, 0x10, 0x08}, // 10
	{0x10, 0x08, 0x04, 0x82, 0x41, 0x20, 0x10, 0x08}, // 11
	{0x18, 0x24, 0x24, 0x89, 0x4a, 0x24, 0x10, 0x08}, // 12
	{0x18, 0x24, 0x26, 0x89, 0x41, 0x26, 0x10, 0x08}, // 13
	{0x10, 0x2a, 0x24, 0xaa, 0x51, 0x20, 0x10, 0x08}, // 14
	{0x10, 0x20, 0x26, 0x99, 0x41, 0x26, 0x10, 0x08}, // 15
	{0x18, 0x20, 0x26, 0x99, 0x49, 0x26, 0x10, 0x08}, // 16
	{0x10, 0x28, 0x48, 0x88, 0x44, 0x22, 0x10, 0x08}, // 17
	{0x18, 0x24, 0x26, 0x99, 0x49, 0x26, 0x10, 0x08}, // 18
	{0x18, 0x24, 0x26, 0x99, 0x41, 0x26, 0x10, 0x08}, // 19
	{0x0c, 0x12, 0x11, 0x69, 0x96, 0x94, 0x18, 0x10}, // 20
	{0x00, 0x0c, 0x12, 0x32, 0x4c, 0x48, 0x30, 0x00}, // 21 - 倒8
	{0x08, 0x10, 0x20, 0x50, 0x88, 0x04, 0x02, 0x00}, // 22 - T
	{0x00, 0x0c, 0x12, 0x32, 0x42, 0x42, 0x3e, 0x00}, // 23 - 空心
	{0x00, 0x0c, 0x1e, 0x3e, 0x7e, 0x7e, 0x3e, 0x00}, // 24 - 满心
	{0x00, 0x06, 0x0a, 0x0c, 0x30, 0x51, 0x61, 0x06}, // 25 - 笑脸
	{0x00, 0x02, 0x06, 0x0c, 0x10, 0x31, 0x61, 0x06}, // 26 - 眯眼
	{0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff}, // 27 - 全满
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // 28 - 全空
};

/* --------------------------- 数据显示 ------------------------------ */

/// @brief 将 dispCode 数组中指定索引的字符保存到点阵数组中
/// @param M_data 8×8 点阵数组
/// @param index dispCode 数组索引
void dispCode_Save_Arr(uint8_t M_data[8][8], uint8_t index)
{
	uint8_t i, j;

	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			Change_Coordinate(i, j, &now_x, &now_y);
			M_data[now_x][now_y] = (dispCode[index][i] & (0x01 << (7 - j))) > 0 ? 1 : 0;
		}
	}
}

/// @brief 将自定义数组中指定索引的字符保存到点阵数组中
/// @param array 数组地址
/// @param M_data 8×8 点阵数组
/// @param index 数组索引
void allCoed_Save_Arr(const uint8_t (*array)[8], uint8_t M_data[8][8], uint8_t index)
{
	uint8_t i, j;

	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			Change_Coordinate(i, j, &now_x, &now_y);
			M_data[now_x][now_y] = (array[index][i] & (0x01 << (7 - j))) > 0 ? 1 : 0;
		}
	}
}

/// @brief 点阵矩阵显式
/// @param M1_data 8*8点阵矩阵显式数据
void MAX7219_ShowDot(uint8_t M1_data[8][8], uint8_t M2_data[8][8])
{
	uint8_t i, data;

	for (i = 0; i < 8; i++)
	{
		data = (M1_data[i][0] << 6) | (M1_data[i][1] << 5) | (M1_data[i][2] << 4) |
			   (M1_data[i][3] << 3) | (M1_data[i][4] << 2) | (M1_data[i][5] << 1) |
			   (M1_data[i][6] << 0) | (M1_data[i][7] << 7);
		Write_Max7219_Data1(i + 1, data);
	}

	for (i = 0; i < 8; i++)
	{
		data = (M2_data[i][0] << 6) | (M2_data[i][1] << 5) | (M2_data[i][2] << 4) |
			   (M2_data[i][3] << 3) | (M2_data[i][4] << 2) | (M2_data[i][5] << 1) |
			   (M2_data[i][6] << 0) | (M2_data[i][7] << 7);
		Write_Max7219_Data2(i + 1, data);
	}
}

/* --------------------------- 数据检查 ------------------------------ */

/// @brief 检查数组内容
/// @param M_data 8×8 点阵数组
/// @return 全满返回1，否则返回0
uint8_t MAX7219_Is_Full(uint8_t M_data[8][8])
{
	uint8_t i, j;

	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			if (M_data[i][i] == 0)
				return 0;
		}
	}

	return 1;
}

/// @brief 检查数组内容
/// @param M_data 8×8 点阵数组
/// @return 全空返回1，否则返回0
uint8_t MAX7219_Is_Empty(uint8_t M_data[8][8])
{
	uint8_t i, j;

	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			if (M_data[i][j] == 1)
				return 0;
		}
	}

	return 1;
}

/// @brief 检查数组内容
/// @param M_data 8×8 点阵数组
/// @return 数组有多少个1
uint8_t MAX7219_Many_Num(uint8_t M_data[8][8])
{
	uint8_t i, j, n = 0;

	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
		{
			if (M_data[i][j] == 1)
				n++;
		}
	}

	return n;
}

/* --------------------------- 旋转方向 ------------------------------ */

/// @brief 获取姿态角度
void MAX7219_Get_Rotation(void)
{
	// MpuGetData();

	// if (MPU_Data.accX < -ACC_THRESHOLD)
	// 	Sys_direction = 180;
	// else if (MPU_Data.accX > ACC_THRESHOLD)
	// 	Sys_direction = 0;
	// else if (MPU_Data.accY > ACC_THRESHOLD)
	// 	Sys_direction = 270;
	// else if (MPU_Data.accY < -ACC_THRESHOLD)
	// 	Sys_direction = 90;
	// else if (MPU_Data.accZ > ACC_THRESHOLD)
	// 	Sys_direction = -1;
	// else if (MPU_Data.accZ < -ACC_THRESHOLD)
	// 	Sys_direction = -1;

	short mpu_ax, mpu_ay, mpu_az;
	MPU_Get_Accelerometer(&mpu_ax, &mpu_ay, &mpu_az);

	if (mpu_ax < -ACC_THRESHOLD)
		Sys_direction = 180;
	else if (mpu_ax > ACC_THRESHOLD)
		Sys_direction = 0;
	else if (mpu_ay > ACC_THRESHOLD)
		Sys_direction = 270;
	else if (mpu_ay < -ACC_THRESHOLD)
		Sys_direction = 90;
	else if (mpu_az > ACC_THRESHOLD)
		Sys_direction = -1;
	else if (mpu_az < -ACC_THRESHOLD)
		Sys_direction = -1;
}

/// @brief 根据旋转角度转换坐标
/// @param before_x 以前x轴
/// @param before_y 以前y轴
/// @param now_x 转换的x轴
/// @param now_y 转换的y轴
void Change_Coordinate(uint8_t before_x, uint8_t before_y, uint8_t *now_x, uint8_t *now_y)
{
	switch (Sys_direction)
	{
	case 0: // 不旋转 (now_x, now_y) = (i, j)
		*now_x = before_x;
		*now_y = before_y;
		break;
	case 90: // 顺时针旋转90度 (now_x, now_y) = (7 - j, i)
		*now_x = 7 - before_y;
		*now_y = before_x;
		break;
	case 180: // 顺时针旋转180度 (now_x, now_y) = (7 - i, 7 - j)
		*now_x = 7 - before_x;
		*now_y = 7 - before_y;
		break;
	case 270: // 顺时针旋转270度 (now_x, now_y) = (j, 7 - i)
		*now_x = before_y;
		*now_y = 7 - before_x;
		break;
	}
}

/* --------------------------- 眨眼函数 ------------------------------ */

/// @brief 睁眼
void MAX7219_OpenEyes(void)
{
	if (Sys_direction == 0 || Sys_direction == 90)
	{
		dispCode_Save_Arr(show_one_arr, 25);
		dispCode_Save_Arr(show_tow_arr, 23);
	}
	else
	{
		dispCode_Save_Arr(show_tow_arr, 25);
		dispCode_Save_Arr(show_one_arr, 23);
	}
	MAX7219_ShowDot(show_one_arr, show_tow_arr);
}

/// @brief 闭眼
void MAX7219_CloseEyes(void)
{
	if (Sys_direction == 0 || Sys_direction == 90)
	{
		dispCode_Save_Arr(show_one_arr, 26);
		dispCode_Save_Arr(show_tow_arr, 23);
	}
	else
	{
		dispCode_Save_Arr(show_tow_arr, 26);
		dispCode_Save_Arr(show_one_arr, 23);
	}
	MAX7219_ShowDot(show_one_arr, show_tow_arr);
}

/// @brief 随机眨眼
void MAX7219_Blink(void)
{
	uint8_t i, t;
	uint16_t d;

	t = rand() % 2 + 1;

	for (i = 0; i < t; i++)
	{
		d = rand() % 50 + 200;

		MAX7219_CloseEyes();
		HAL_Delay(d);
		MAX7219_OpenEyes();
		HAL_Delay(100);
	}
}

/* --------------------------- 沙漏函数 ------------------------------ */

/// @brief 粒子是否可以向下移动
/// @param M_data 粒子数组
/// @param before_x 粒子当前的位置
/// @param before_y 粒子当前的位置
/// @return 0不可以 1可以
uint8_t Can_GoLeft(uint8_t M_data[8][8], uint8_t before_x, uint8_t before_y)
{
	if (before_x >= 7)
		return 0;

	Change_Coordinate(before_x + 1, before_y, &now_x, &now_y);
	return !M_data[now_x][now_y];
}

/// @brief 粒子向下移动
/// @param M_data 粒子数组
/// @param before_x 粒子当前的位置
/// @param before_y 粒子当前的位置
void GoLeft(uint8_t M_data[8][8], uint8_t before_x, uint8_t before_y)
{
	Change_Coordinate(before_x, before_y, &now_x, &now_y);
	M_data[now_x][now_y] = 0;
	Change_Coordinate(before_x + 1, before_y, &now_x, &now_y);
	M_data[now_x][now_y] = 1;
}

uint8_t Can_GoRight(uint8_t M_data[8][8], uint8_t before_x, uint8_t before_y)
{
	if (before_y >= 7)
		return 0;
	Change_Coordinate(before_x, before_y + 1, &now_x, &now_y);
	return !M_data[now_x][now_y];
}

void GoRight(uint8_t M_data[8][8], uint8_t before_x, uint8_t before_y)
{
	Change_Coordinate(before_x, before_y, &now_x, &now_y);
	M_data[now_x][now_y] = 0;
	Change_Coordinate(before_x, before_y + 1, &now_x, &now_y);
	M_data[now_x][now_y] = 1;
}

uint8_t Can_GoDown(uint8_t M_data[8][8], uint8_t before_x, uint8_t before_y)
{
	if (before_x >= 7 || before_y >= 7)
		return 0;
	Change_Coordinate(before_x + 1, before_y + 1, &now_x, &now_y);
	return !M_data[now_x][now_y];
}

void GoDown(uint8_t M_data[8][8], uint8_t before_x, uint8_t before_y)
{
	Change_Coordinate(before_x, before_y, &now_x, &now_y);
	M_data[now_x][now_y] = 0;
	Change_Coordinate(before_x + 1, before_y + 1, &now_x, &now_y);
	M_data[now_x][now_y] = 1;
}

uint8_t Can_GoLeftUp(uint8_t M_data[8][8], uint8_t before_x, uint8_t before_y) // 沙堆左侧塌陷
{
	if (before_x >= 7 || before_x <= 2 || before_y < 1)
		return 0;
	Change_Coordinate(before_x + 1, before_y - 1, &now_x, &now_y);
	if (M_data[now_x][now_y])
		return 0;
	Change_Coordinate(before_x - 1, before_y, &now_x, &now_y);
	if (!M_data[now_x][now_y])
		return 0;
	Change_Coordinate(before_x - 2, before_y, &now_x, &now_y);
	if (!M_data[now_x][now_y])
		return 0;
	return 1;
}

void GoLeftUp(uint8_t M_data[8][8], uint8_t before_x, uint8_t before_y)
{
	Change_Coordinate(before_x, before_y, &now_x, &now_y);
	M_data[now_x][now_y] = 0;
	Change_Coordinate(before_x + 1, before_y - 1, &now_x, &now_y);
	M_data[now_x][now_y] = 1;
}

uint8_t Can_GoRightUp(uint8_t M_data[8][8], uint8_t before_x, uint8_t before_y) // 沙堆右侧塌陷
{
	if (before_y >= 7 || before_y <= 2 || before_x < 1)
		return 0;
	Change_Coordinate(before_x - 1, before_y + 1, &now_x, &now_y);
	if (M_data[now_x][now_y])
		return 0;
	Change_Coordinate(before_x, before_y - 1, &now_x, &now_y);
	if (!M_data[now_x][now_y])
		return 0;
	Change_Coordinate(before_x, before_y - 2, &now_x, &now_y);
	if (!M_data[now_x][now_y])
		return 0;
	return 1;
}

void GoRightUp(uint8_t M_data[8][8], uint8_t before_x, uint8_t before_y)
{
	Change_Coordinate(before_x, before_y, &now_x, &now_y);
	M_data[now_x][now_y] = 0;
	Change_Coordinate(before_x - 1, before_y + 1, &now_x, &now_y);
	M_data[now_x][now_y] = 1;
}

/// @brief 移动一个粒子
/// @param M_data 粒子数组
/// @param before_x 粒子当前的位置
/// @param before_y 粒子当前的位置
/// @return 0/1
uint8_t Move_Particle(uint8_t M_data[8][8], uint8_t before_x, uint8_t before_y)
{
	uint8_t canGoDown, canGoLeft, canGoRight;

	Change_Coordinate(before_x, before_y, &now_x, &now_y);
	if (M_data[now_x][now_y] == 0) // 检查当前位置是否有粒子
		return 0;

	canGoDown = Can_GoDown(M_data, before_x, before_y); // 能否向下移动
	if (canGoDown)
	{
		GoDown(M_data, before_x, before_y); // 向下移动
		return 1;
	}

	canGoLeft = Can_GoLeft(M_data, before_x, before_y);	  // 能否向左移动
	canGoRight = Can_GoRight(M_data, before_x, before_y); // 能否向右移动

	if (canGoLeft && !canGoRight) // 向左不向右
	{
		GoLeft(M_data, before_x, before_y);
	}
	else if (!canGoLeft && canGoRight) // 向右不向左
	{
		GoRight(M_data, before_x, before_y);
	}
	else if (canGoLeft && canGoRight) // 左右随机选择一个方向
	{
		if (rand() % 2)
			GoLeft(M_data, before_x, before_y);
		else
			GoRight(M_data, before_x, before_y);
	}

	else if (Can_GoLeftUp(M_data, before_x, before_y)) // 对角线方向
	{
		if (rand() % 2)
			GoLeftUp(M_data, before_x, before_y);
	}
	else if (Can_GoRightUp(M_data, before_x, before_y)) // 对角线方向
	{
		if (rand() % 2)
			GoRightUp(M_data, before_x, before_y);
	}
	else
	{
		return 0;
	}

	return 1;
}

/// @brief 更新 8×8 网格上的粒子位置
/// @param void
/// @return 0/1
uint8_t MAX7219_Update_Salo(void)
{
	uint8_t i, j = 0;
	uint8_t random_dir = 0; // 随机旋转方向
	uint8_t moved = 0;

	if (Sys_direction != 0 && Sys_direction != 90 &&
		Sys_direction != 180 && Sys_direction != 270)
		return 0;

	for (i = 0; i < 8; i++)
	{
		random_dir = rand() % 2;
		for (j = i; j < 8; j++)
		{
			before_x = random_dir ? 7 - j : 7 - j + i;
			before_y = random_dir ? 7 - j + i : 7 - j;
			if (Move_Particle(show_one_arr, before_x, before_y))
				moved = 1;
			if (Move_Particle(show_tow_arr, before_x, before_y))
				moved = 1;
		}
		for (j = i; j < 8; j++)
		{
			before_x = random_dir ? 7 - j : 7 - j + i;
			before_y = random_dir ? 7 - j + i : 7 - j;
			if (Move_Particle(show_one_arr, before_y, before_x))
				moved = 1;
			if (Move_Particle(show_tow_arr, before_y, before_x))
				moved = 1;
		}
	}

	return moved;
}

/// @brief 将一个粒子从一个矩阵转移到另一个矩阵
/// @param  void
/// @return 0/1
uint8_t Drop_Particle(void)
{
	if (Sys_direction == 0 && show_one_arr[7][7] == 1 && show_tow_arr[0][0] == 0)
	{
		show_one_arr[7][7] = 0;
		show_tow_arr[0][0] = 1;
		return 1;
	}
	else if (Sys_direction == 180 && show_one_arr[7][7] == 0 && show_tow_arr[0][0] == 1)
	{
		show_one_arr[7][7] = 1;
		show_tow_arr[0][0] = 0;
		return 1;
	}

	return 0;
}
