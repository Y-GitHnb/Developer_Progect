#include "box.h"

uint8_t random_once;

/**
 * @brief 基础动作：用于推杆、盖子简单的开合动作
 * @param start_time   释放前的等待时间 / 前摇
 * @param action   释放的动作类型 / 类型
 * 					LID_OPEN_STATE			开盖
 * 					LID_CLOSE_STATE			关盖
 * 					LID_FAKE_OPEN_STATE		假开盖
 * 					LID_FAKE_CLOSE_STATE	假关盖
 * 					PUSH_OPEN_STATE			推杆
 * 					PUSH_CLOSE_STATE		收杆
 * 					PUSH_FAKE_OPEN_STATE	假推杆
 * @param end_time 释放后的等待时间 / 后摇
 * @return 	无
 */
void box_Basics(uint32_t start_time, uint8_t action, uint32_t end_time)
{
	HAL_Delay(start_time);

	switch (action)
	{
	case LID_OPEN_STATE:
		LID_OPEN;
		break;
	case LID_CLOSE_STATE:
		LID_CLOSE;
		break;
	case LID_FAKE_OPEN_STATE:
		LID_FAKE_OPEN;
		break;
	case LID_FAKE_CLOSE_STATE:
		LID_FAKE_CLOSE;
		break;
	case PUSH_OPEN_STATE:
		PUSH_OPEN;
		break;
	case PUSH_CLOSE_STATE:
		PUSH_CLOSE;
		break;
	case PUSH_FAKE_OPEN_STATE:
		PUSH_FAKE_OPEN;
		break;

	default:
		break;
	}

	HAL_Delay(end_time);
}

/// @brief 自由角度
/// @param start_time 前摇
/// @param part 舵机ID
/// @param begin 开始位置
/// @param final 最终位置
/// @param change_angle 改变角度
/// @param change_time 每次延时
/// @param end_time 后摇
void box_SetAngle(uint32_t start_time, uint8_t part, uint8_t begin, uint8_t final,
				  uint8_t change_angle, uint32_t change_time, uint32_t end_time)
{
	HAL_Delay(start_time);

	if (part == LID_SERVO)
	{
		if (begin < final)
		{
			for (uint8_t i = begin; i < final; i += change_angle)
			{
				Servo_SetAngle(LID_SERVO, i);
				HAL_Delay(change_time);
			}
		}
		else
		{
			for (uint8_t i = begin; i > final; i -= change_angle)
			{
				Servo_SetAngle(LID_SERVO, i);
				HAL_Delay(change_time);
			}
		}
	}

	else if (part == PUSH_SERVO)
	{
		if (begin < final)
		{
			for (uint8_t i = begin; i < final; i += change_angle)
			{
				Servo_SetAngle(PUSH_SERVO, i);
				HAL_Delay(change_time);
			}
		}
		else
		{
			for (uint8_t i = begin; i > final; i -= change_angle)
			{
				Servo_SetAngle(PUSH_SERVO, i);
				HAL_Delay(change_time);
			}
		}
	}

	HAL_Delay(end_time);
}

/// @brief 盒子动作
/// @param mode 模式
void Box_action(uint8_t mode)
{
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);

	switch (mode)
	{
	case 0: // 开盖 / 推杆 / 收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 900);
		box_Basics(NULL, PUSH_OPEN_STATE, 700);
		box_Basics(NULL, PUSH_CLOSE_STATE, 500);
		box_Basics(NULL, LID_CLOSE_STATE, 100);
		break;

	case 1: // 开盖 / 推杆 / 收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 500);
		box_Basics(NULL, PUSH_OPEN_STATE, 400);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 80);
		break;

	case 2:
		// 慢开盖 / 慢假推杆 / 收杆 / 推杆 / 收杆 / 关盖
		box_SetAngle(Short_time, LID_SERVO, LID_CLOSE_VALUE, LID_OPEN_VALUE, 2, 50, 1000);
		box_SetAngle(NULL, PUSH_SERVO, PUSH_CLOSE_VALUE, PUSH_FAKE_OPEN_VALUE, 2, 10, 1000);
		box_Basics(NULL, PUSH_CLOSE_STATE, 50);
		box_Basics(NULL, PUSH_OPEN_STATE, 260);
		box_Basics(NULL, PUSH_CLOSE_STATE, 220);
		box_Basics(NULL, LID_CLOSE_STATE, 300);
		break;

	case 3: // 慢开盖 / 慢关盖 / 开盖 / 推杆 / 收杆 / 关盖
		box_SetAngle(Long_time, LID_SERVO, LID_CLOSE_VALUE, LID_OPEN_VALUE, 2, 50, 1600);
		box_SetAngle(NULL, LID_SERVO, LID_OPEN_VALUE, LID_CLOSE_VALUE, 2, 50, 2000);
		box_Basics(NULL, LID_OPEN_STATE, 250);
		box_Basics(NULL, PUSH_OPEN_STATE, 260);
		box_Basics(NULL, PUSH_CLOSE_STATE, 220);
		box_Basics(NULL, LID_CLOSE_STATE, 50);
		break;

	case 4: // 开盖 / 推杆 / 收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 100);
		box_Basics(NULL, PUSH_OPEN_STATE, 280);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 50);
		break;

	case 5: // 开盖 / 慢推杆 / 连续推杆 / 假关盖 / 开盖 / 推杆 / 收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 500);
		box_SetAngle(NULL, PUSH_SERVO, PUSH_CLOSE_VALUE, PUSH_FAKE_OPEN_VALUE, 2, 10, 1600);
		box_Basics(NULL, PUSH_CLOSE_STATE, 80);
		for (uint8_t i = 0; i < 5; i++)
		{
			box_Basics(NULL, PUSH_OPEN_STATE, 80);
			box_Basics(NULL, PUSH_CLOSE_STATE, 80);
		}
		box_Basics(500, LID_FAKE_CLOSE_STATE, 100);
		box_Basics(2000, LID_OPEN_STATE, 180);
		box_Basics(NULL, PUSH_OPEN_STATE, 100);
		box_Basics(NULL, PUSH_CLOSE_STATE, 100);
		box_Basics(NULL, LID_CLOSE_STATE, 100);
		break;

	case 6: // 开盖 / 推杆 / 收杆 / 颤抖盖 / 收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 500);
		box_Basics(NULL, PUSH_OPEN_STATE, 500);
		for (uint8_t i = 0; i < 8; i++)
		{
			box_Basics(NULL, LID_FAKE_CLOSE_STATE, 80);
			box_Basics(NULL, LID_OPEN_STATE, 100);
		}
		box_Basics(300, PUSH_CLOSE_STATE, 600);
		box_Basics(NULL, LID_CLOSE_STATE, 50);
		break;

	case 7: // 开盖 / 关盖 / 开盖 / 推杆 / 收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 500);
		box_Basics(NULL, LID_CLOSE_STATE, 300);
		box_Basics(NULL, LID_OPEN_STATE, 1200);
		box_Basics(NULL, PUSH_OPEN_STATE, 400);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 300);
		break;

	case 8: // 慢开盖 / 颤抖盖 / 连续推杆 / 收杆 / 关盖
		box_SetAngle(Long_time, LID_SERVO, LID_CLOSE_VALUE, LID_OPEN_VALUE, 2, 30, 500);
		for (uint8_t i = 0; i < 10; i++)
		{
			box_Basics(NULL, LID_FAKE_CLOSE_STATE, 40);
			box_Basics(NULL, LID_OPEN_STATE, 40);
		}
		for (uint8_t i = 0; i < 6; i++)
		{
			box_Basics(NULL, PUSH_OPEN_STATE, 150);
			box_Basics(NULL, PUSH_CLOSE_STATE, 50);
		}
		box_Basics(NULL, LID_CLOSE_STATE, 40);
		break;

	case 9: // 开盖 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 1500);
		box_Basics(NULL, LID_CLOSE_STATE, 200);
		break;

	case 10: // 开盖 / 关盖 / 开盖 / 推杆 / 收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 1500);
		box_Basics(NULL, LID_CLOSE_STATE, 2000);
		box_Basics(NULL, LID_OPEN_STATE, 200);
		box_Basics(NULL, PUSH_OPEN_STATE, 260);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 300);
		break;

	case 11: // 假装开关盖 / 开盖 / 快速推杆 / 收杆 / 关盖
		box_SetAngle(Short_time, LID_SERVO, LID_CLOSE_VALUE, LID_FAKE_CLOSE_VALUE, 2, 40, 1500);
		box_SetAngle(NULL, LID_SERVO, LID_FAKE_CLOSE_VALUE, LID_CLOSE_VALUE, 2, 50, 800);
		box_Basics(NULL, LID_OPEN_STATE, 30);
		box_Basics(NULL, PUSH_OPEN_STATE, 500);
		box_Basics(NULL, PUSH_CLOSE_STATE, 80);
		box_Basics(NULL, LID_CLOSE_STATE, 20);
		break;

	case 12: // 开盖 / 假推杆 / 收杆 / 推杆 / 收回 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 1500);
		box_Basics(NULL, PUSH_FAKE_OPEN_STATE, 250);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		// box_Basics(Short_time, LID_OPEN_STATE, 800);
		box_Basics(NULL, PUSH_OPEN_STATE, 260);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 300);
		break;

	case 13: // 开盖 / 连续假推杆 / 推杆 / 收回 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 1500);
		for (uint8_t i = 0; i < 5; i++)
		{
			box_Basics(NULL, PUSH_FAKE_OPEN_STATE, 250);
			box_Basics(NULL, PUSH_CLOSE_STATE, 100);
		}
		box_Basics(NULL, PUSH_OPEN_STATE, 260);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 300);
		break;

	case 14: // 假开盖 / 开盖 / 推杆 / 收杆 / 关盖
		box_Basics(Short_time, LID_FAKE_OPEN_STATE, 800);
		box_Basics(NULL, LID_OPEN_STATE, 100);
		box_Basics(NULL, PUSH_OPEN_STATE, 260);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 300);
		break;

	case 15: // 慢开盖 / 颤抖盖 / 推杆 / 收杆 / 关盖
		box_SetAngle(Short_time, LID_SERVO, LID_CLOSE_VALUE, LID_OPEN_VALUE, 2, 40, 400);
		for (uint8_t i = 0; i < 5; i++)
		{
			box_Basics(1000, LID_FAKE_OPEN_STATE, 100);
			box_Basics(NULL, LID_OPEN_STATE, 50);
		}
		box_Basics(NULL, PUSH_OPEN_STATE, 280);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 200);
		break;

	case 16: // 开盖 / 立马推杆 / 缓收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 20);
		box_Basics(NULL, PUSH_OPEN_STATE, 2000);
		box_SetAngle(Short_time, PUSH_SERVO, PUSH_OPEN_VALUE, PUSH_CLOSE_VALUE, 2, 80, 400);
		box_Basics(NULL, LID_CLOSE_STATE, 200);
		break;

	case 17: // 连续开关盖 / 延时开盖 / 推杆 / 收回 / 关盖
		for (uint8_t i = 0; i < 3; i++)
		{
			box_Basics(800, LID_OPEN_STATE, 600);
			box_Basics(50, LID_CLOSE_STATE, 200);
		}
		box_Basics(2000, LID_OPEN_STATE, 30);
		box_Basics(300, PUSH_OPEN_STATE, 260);
		box_Basics(30, PUSH_CLOSE_STATE, 200);
		box_Basics(30, LID_CLOSE_STATE, 30);
		break;

	case 18: // 开盖 / 慢假推杆 / 快推杆 / 缓收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 400);
		box_SetAngle(50, PUSH_SERVO, PUSH_CLOSE_VALUE, PUSH_FAKE_OPEN_VALUE - 20, 2, 80, 40);
		box_Basics(NULL, PUSH_OPEN_STATE, 260);
		box_SetAngle(50, PUSH_SERVO, PUSH_OPEN_VALUE, PUSH_CLOSE_VALUE + 20, 2, 80, 40);
		box_Basics(50, LID_CLOSE_STATE, 50);
		break;

	case 19: // 开盖 / 推杆延时 / 收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 1000);
		box_Basics(NULL, PUSH_OPEN_STATE, 2000);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 200);
		break;

	case 20: // 开盖 / 连续假推2次 / 推杆 / 收回 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 400);
		for (uint8_t i = 0; i < 2; i++)
		{
			box_Basics(NULL, PUSH_FAKE_OPEN_STATE, 240);
			box_Basics(NULL, PUSH_CLOSE_STATE, 800);
		}
		box_Basics(NULL, PUSH_OPEN_STATE, 260);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 200);
		break;

	case 21: // 开盖 / 连续假推随机循环（2-7次） / 推杆 / 收回 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 400);
		for (uint8_t i = 0; i < random_once % 6 + 2; i++)
		{
			box_Basics(NULL, PUSH_FAKE_OPEN_STATE, 240);
			box_Basics(NULL, PUSH_CLOSE_STATE, 800);
		}
		box_Basics(NULL, PUSH_OPEN_STATE, 250);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 200);
		break;

	case 22: // 开盖 / 连续推杆 / 收杆 / 关盖 / 开盖检查开关是否又被按下来决定是否推杆
		box_Basics(Short_time, LID_OPEN_STATE, 200);
		box_Basics(NULL, PUSH_OPEN_STATE, 250);
		for (uint8_t i = 0; i < 6; i++)
		{
			box_Basics(NULL, PUSH_CLOSE_STATE, 250);
			box_Basics(NULL, PUSH_OPEN_STATE, 260);
		}
		box_Basics(NULL, PUSH_OPEN_STATE, 1000);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 3000);
		box_Basics(200, LID_OPEN_STATE, 2000);
		if (READ_KEY == 0)
		{
			box_Basics(NULL, PUSH_OPEN_STATE, 260);
			box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		}
		box_Basics(200, LID_CLOSE_STATE, 200);
		break;

	case 23: // 开盖 / 连续慢假推杆 / 推杆 / 收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 400);
		for (uint8_t i = 0; i < 3; i++)
		{
			box_SetAngle(50, PUSH_SERVO, PUSH_CLOSE_VALUE, PUSH_FAKE_OPEN_VALUE, 2, 30, 40);
			box_Basics(NULL, PUSH_CLOSE_STATE, 80);
		}
		box_Basics(NULL, PUSH_OPEN_STATE, 300);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(50, LID_CLOSE_STATE, 50);
		break;

	default: // 开盖 / 推杆 / 收杆 / 关盖
		box_Basics(Short_time, LID_OPEN_STATE, 100);
		box_Basics(NULL, PUSH_OPEN_STATE, 280);
		box_Basics(NULL, PUSH_CLOSE_STATE, 200);
		box_Basics(NULL, LID_CLOSE_STATE, 50);
		break;
	}

	HAL_Delay(500);

	HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
	HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_2);
}
