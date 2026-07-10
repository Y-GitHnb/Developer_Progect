#ifndef _BUTTON_H
#define _BUTTON_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C"
{
#endif

	// 外部按键选择的菜单项
	typedef struct _lv_obj_t lv_obj_t; //  整个 LVGL 对象类型
	typedef void (*ui_button_fun_t)(void);
	typedef struct
	{
		lv_obj_t *target;		// LVGL 控件
		ui_button_fun_t action; // 回调函数
	} ui_button_item_t;

	void ui_button_init(void);
	void ui_button_task(void);

#ifdef __cplusplus
}
#endif

#endif // _BUTTON_H
