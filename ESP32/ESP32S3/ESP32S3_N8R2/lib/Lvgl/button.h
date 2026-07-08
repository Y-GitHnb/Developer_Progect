#ifndef _BUTTON_H
#define _BUTTON_H

#include <stdbool.h>
#include <stdint.h>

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
		ui_button_fun_t action; // 键按下后执行的函数
	} ui_button_item_t;

	void ui_button_init(void);
	void ui_button_clear_bind(void);
	void ui_button_bind_modepage_menu(void);
	void ui_button_bind_kjpage_menu(void);
	void ui_button_set_screen_menu(const ui_button_item_t *items, uint8_t count);

	void ui_button_task(void);
	void ui_button_select_menu(bool flag);
	void ui_button_next_page(void);
	void ui_button_back_page(void);

	void ui_task(void);

#ifdef __cplusplus
}
#endif

#endif
