#include "GPIO.h"
#include "DELAY.h"
#include "EEPROM.h"
#include "UART.h"
#include "PWM.h"

#include "key.h"
#include "ws2812.h"

void main()
{
	GPIO_config();
	UART_config();

	EA = 1;

	while (1)
	{
		delay_ms(100);
	}
}
