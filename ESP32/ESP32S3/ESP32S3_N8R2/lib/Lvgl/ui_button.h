#ifndef _UI_BUTTON_H
#define _UI_BUTTON_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct _lv_obj_t lv_obj_t;

// 确认当前选中项时要执行的动作函数。
typedef void (*ui_button_action_cb_t)(void);

// 一个可以被外部按键选择的菜单项。
// target: 对应的 LVGL 控件，用来显示选中边框，也可以用来发送点击事件。
// action: 确认键按下后执行的函数；如果为 NULL，就给 target 发送 LV_EVENT_CLICKED。
typedef struct
{
	lv_obj_t *target;
	ui_button_action_cb_t action;
} ui_button_menu_item_t;

// 读取某个按键的“按下沿”，带简单消抖。返回 true 表示刚刚按下。
bool read_button_pressed_edge(uint8_t pin);

// 初始化外部按键模块。ui_init() 之后调用一次。
void ui_button_init(void);

// 外部按键轮询函数。放在 loop() 里反复调用。
void ui_button_task(void);

// 给当前页面注册可选择的菜单项，后面其他页面也可以复用这个接口。
void ui_button_set_menu(const ui_button_menu_item_t *items, uint8_t count);

// 清除当前页面的按键菜单绑定。
void ui_button_clear_menu(void);

// 切换到下一个菜单项。默认接 KEY_SELECT。
void ui_button_select_next(void);

// 确认当前菜单项。默认接 KEY_CONFIRM。
void ui_button_confirm_selected(void);

// 绑定“模式选择页”的两个选项：红外模式、蓝牙模式。
void ui_button_bind_mode_menu(void);

#ifdef __cplusplus
}
#endif

#endif
