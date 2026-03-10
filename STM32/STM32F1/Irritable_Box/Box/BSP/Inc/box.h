#ifndef __BOX_H_
#define __BOX_H_

#include "main.h"

typedef enum
{
	LID_SERVO = 1,
	PUSH_SERVO
} enum_servo;

typedef enum
{
	LID_OPEN_STATE = 0,
	LID_CLOSE_STATE,
	LID_FAKE_OPEN_STATE,
	LID_FAKE_CLOSE_STATE,
	PUSH_OPEN_STATE,
	PUSH_CLOSE_STATE,
	PUSH_FAKE_OPEN_STATE,
	NIL_STATE,
} enum_box_state;

#define Short_time 800
#define Long_time 3000

/* --------------------------- 设置开合PWM值 --------------------------- */
// 盖子
#define LID_OPEN_VALUE 110		 // 开
#define LID_FAKE_OPEN_VALUE 128	 // 小开
#define LID_FAKE_CLOSE_VALUE 135 // 小关
#define LID_CLOSE_VALUE 146		 // 关 152 180

// 推杆
#define PUSH_OPEN_VALUE 140		 // 推 175
#define PUSH_CLOSE_VALUE 40		 // 收
#define PUSH_FAKE_OPEN_VALUE 120 // 半推 120

#define LID_OPEN Servo_SetAngle(LID_SERVO, LID_OPEN_VALUE)
#define LID_CLOSE Servo_SetAngle(LID_SERVO, LID_CLOSE_VALUE)
#define LID_FAKE_OPEN Servo_SetAngle(LID_SERVO, LID_FAKE_OPEN_VALUE)
#define LID_FAKE_CLOSE Servo_SetAngle(LID_SERVO, LID_FAKE_CLOSE_VALUE)

#define PUSH_OPEN Servo_SetAngle(PUSH_SERVO, PUSH_OPEN_VALUE)
#define PUSH_CLOSE Servo_SetAngle(PUSH_SERVO, PUSH_CLOSE_VALUE)
#define PUSH_FAKE_OPEN Servo_SetAngle(PUSH_SERVO, PUSH_FAKE_OPEN_VALUE)

/* --------------------------- ------------- --------------------------- */

#define BOX_MODE_NUM 24

void box_Basics(uint32_t start_time, uint8_t action, uint32_t end_time);
void box_SetAngle(uint32_t start_time, uint8_t part, uint8_t begin, uint8_t final, uint8_t change_angle, uint32_t change_time, uint32_t end_time);
void Box_action(uint8_t mode);

#endif
