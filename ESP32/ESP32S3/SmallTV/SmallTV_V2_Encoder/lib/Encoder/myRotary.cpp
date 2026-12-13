#include "myRotary.h"

RotaryEncoder encoder = RotaryEncoder(BMA_PIN, BMB_PIN, RotaryEncoder::LatchMode::FOUR3);
MyRotaryEncoder myRotaryClass = MyRotaryEncoder();

MyRotaryEncoder::MyRotaryEncoder(void)
{
	g_now_pos = 0;
}

MyRotaryEncoder::~MyRotaryEncoder(void)
{
}

/**
 * 编码器旋转中断
 * IRAM_ATTR 函数置于内部ROM中运行，提高运行速度
 */
IRAM_ATTR void CheckPosition()
{
	encoder.tick();
	myRotaryClass.g_now_pos = encoder.getPosition();
}

void MyRotaryEncoder::init(int pin_a, int pin_b)
{
	attachInterrupt(digitalPinToInterrupt(pin_a), CheckPosition, CHANGE);
	attachInterrupt(digitalPinToInterrupt(pin_b), CheckPosition, CHANGE);
}

/**
 * @brief 更新旋转编码器的位置信息
 *
 * 该函数用于处理旋转编码器的tick事件，计算并更新编码器位置
 * 当检测到位置变化时，根据旋转速度进行加权调整，并设置新的位置值
 */
int MyRotaryEncoder::update(void)
{
	encoder.tick();
	g_now_pos = encoder.getPosition(); // 获取当前编码器位置

	return g_now_pos;
}

bool MyRotaryEncoder::button(void)
{
	if (digitalRead(BMSW_PIN) == KEY_ON)
	{
		Serial.println("Botton On.");
		return KEY_ON;
	}

	return KEY_OFF;
}
