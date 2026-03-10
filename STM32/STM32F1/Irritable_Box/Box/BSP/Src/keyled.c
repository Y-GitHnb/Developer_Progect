#include "keyled.h"

KEYS ScanPressedKey(uint32_t timeout)
{
	KEYS key = KEY_NONE;
	const uint32_t btnDelay = 20;
	uint32_t tickstart = HAL_GetTick();

	while (1)
	{
#ifdef SYS_KEY_UP_Pin
		if (READ_KEY_UP() == GPIO_PIN_SET)
		{
			HAL_Delay(btnDelay);
			if (READ_KEY_UP() == GPIO_PIN_SET)
				return KEY_UP;
		}
#endif

#ifdef SYS_KEY0_Pin
		if (READ_KEY0() == GPIO_PIN_SET)
		{
			HAL_Delay(btnDelay);
			if (READ_KEY0() == GPIO_PIN_SET)
				return KEY0;
		}
#endif

		if (timeout != KEY_WAIT_ALWAYS)
		{
			if ((HAL_GetTick() - tickstart) > timeout)
				break;
		}
	}

	return key;
}

uint8_t servo_angle = 0;
void Keyled_Use(void)
{
	KEYS curKey = ScanPressedKey(KEY_WAIT_ALWAYS);

	switch (curKey)
	{
	case KEY_UP:
		servo_angle += 5;
		Servo_SetAngle(1, servo_angle);
		Servo_SetAngle(2, servo_angle);
		printf_usart1("servo_angle=%d\r\n", servo_angle);
		break;

	case KEY0:
		servo_angle -= 5;
		Servo_SetAngle(1, servo_angle);
		Servo_SetAngle(2, servo_angle);
		printf_usart1("servo_angle=%d\r\n", servo_angle);
		break;

	default:
		break;
	}

	HAL_Delay(100);
}
