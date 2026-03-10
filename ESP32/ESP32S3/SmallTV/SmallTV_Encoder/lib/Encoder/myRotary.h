#ifndef __MY_ROTARY_H__
#define __MY_ROTARY_H__

#include <RotaryEncoder.h>

#include "myConfig.h"

class MyRotaryEncoder
{
public:
	MyRotaryEncoder(void);
	~MyRotaryEncoder(void);

	void init(int pin_a, int pin_b);
	int update(void);
	bool button(void);

	int g_now_pos; // 旋转编码器当前位置

private:
};
extern MyRotaryEncoder myRotaryClass;

#endif
