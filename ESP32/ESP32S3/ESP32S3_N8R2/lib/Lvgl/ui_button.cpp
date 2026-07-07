#include "ui_button.h"

#include "../Pin/user_pin.h"
#include "../UI/ui.h"

#define UI_BUTTON_MAX_ITEMS 8 // 最大选项
#define UI_BUTTON_DEBOUNCE_MS 30

// 当前页面最多保存 8 个可选项，普通小屏菜单够用了。
static ui_button_menu_item_t s_menu_items[UI_BUTTON_MAX_ITEMS];

// 当前页面实际有几个可选项。
static uint8_t s_menu_count = 0;

// 当前选中的菜单项序号。
static uint8_t s_selected_index = 0;

// 记录这些菜单项属于哪个页面。页面切走后自动清空，避免指针指到旧页面。
static lv_obj_t *s_bound_screen = NULL;

// 确认“红外模式”时进入红外页面。
static void ui_button_open_infrared(void)
{
	_ui_screen_change(&ui_Infrared, LV_SCR_LOAD_ANIM_MOVE_LEFT, 1000, 0, &ui_Infrared_screen_init);
}

// 确认“蓝牙模式”时进入蓝牙页面。
static void ui_button_open_bluetooth(void)
{
	_ui_screen_change(&ui_Bluetooth, LV_SCR_LOAD_ANIM_MOVE_LEFT, 1000, 0, &ui_Bluetooth_screen_init);
}

// 根据 s_selected_index 刷新菜单项样式。
// 边框保持不动，只用蓝色底色表示当前选中项。
static void ui_button_apply_selected_style(void)
{
	for (uint8_t i = 0; i < s_menu_count; i++)
	{
		if (!s_menu_items[i].target)
			continue;

		const bool selected = (i == s_selected_index);
		lv_color_t bg_color = selected ? lv_color_hex(0x00AAFF) : lv_color_hex(0xFFFFFF);
		lv_color_t text_color = selected ? lv_color_hex(0xFFFFFF) : lv_color_hex(0x000000);

		// 边框固定为普通灰色，避免选择时控件尺寸或视觉位置跳动。
		lv_obj_set_style_border_color(s_menu_items[i].target, lv_color_hex(0x7D7D7D), LV_PART_MAIN | LV_STATE_DEFAULT);
		lv_obj_set_style_border_width(s_menu_items[i].target, 3, LV_PART_MAIN | LV_STATE_DEFAULT);

		// 选中项用蓝底白字，未选中项恢复白底黑字。
		lv_obj_set_style_bg_color(s_menu_items[i].target, bg_color, LV_PART_MAIN | LV_STATE_DEFAULT);
		lv_obj_set_style_bg_opa(s_menu_items[i].target, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
		lv_obj_set_style_text_color(s_menu_items[i].target, text_color, LV_PART_MAIN | LV_STATE_DEFAULT);
	}
}

// 每次轮询时检查当前页面。
// 如果回到模式选择页，就自动绑定模式菜单；如果离开已绑定页面，就清空绑定。
static void ui_button_sync_current_screen(void)
{
	lv_obj_t *current_screen = lv_scr_act();

	if (current_screen == ui_Mode && s_bound_screen != ui_Mode)
	{
		ui_button_bind_mode_menu();
		return;
	}

	if (s_bound_screen && current_screen != s_bound_screen)
		ui_button_clear_menu();
}

// 读取按键的按下动作。
// 按键使用 INPUT_PULLUP，所以松开是 HIGH，按下是 LOW。
bool read_button_pressed_edge(uint8_t pin)
{
	static uint8_t last_state_select = HIGH;
	static uint8_t last_state_confirm = HIGH;
	static unsigned long last_change_select = 0;
	static unsigned long last_change_confirm = 0;

	uint8_t current_state = digitalRead(pin);
	uint8_t *last_state = (pin == KEY_SELECT) ? &last_state_select : &last_state_confirm;
	unsigned long *last_change = (pin == KEY_SELECT) ? &last_change_select : &last_change_confirm;
	unsigned long now = millis();

	if (current_state != *last_state && now - *last_change > UI_BUTTON_DEBOUNCE_MS)
	{
		*last_change = now;
		*last_state = current_state;
		return current_state == LOW;
	}

	return false;
}

void ui_button_init(void)
{
	// 先清空旧状态，再根据当前页面尝试自动绑定菜单。
	ui_button_clear_menu();
	ui_button_sync_current_screen();
}

void ui_button_task(void)
{
	// 页面可能被触摸事件或动画切走，所以每轮都同步一次页面状态。
	ui_button_sync_current_screen();

	if (read_button_pressed_edge(KEY_SELECT))
		ui_button_select_next();

	if (read_button_pressed_edge(KEY_CONFIRM))
		ui_button_confirm_selected();
}

void ui_button_set_menu(const ui_button_menu_item_t *items, uint8_t count)
{
	// 防止传入数量超过内部数组大小。
	s_menu_count = (count > UI_BUTTON_MAX_ITEMS) ? UI_BUTTON_MAX_ITEMS : count;

	// 每次注册新页面菜单，都从第一个选项开始。
	s_selected_index = 0;
	s_bound_screen = lv_scr_act();

	// 拷贝菜单项，调用方可以使用局部数组。
	for (uint8_t i = 0; i < s_menu_count; i++)
		s_menu_items[i] = items[i];

	// 剩余位置清空，避免保留旧页面的控件指针。
	for (uint8_t i = s_menu_count; i < UI_BUTTON_MAX_ITEMS; i++)
	{
		s_menu_items[i].target = NULL;
		s_menu_items[i].action = NULL;
	}

	ui_button_apply_selected_style();
}

void ui_button_clear_menu(void)
{
	// 清空所有菜单项和页面绑定。
	for (uint8_t i = 0; i < UI_BUTTON_MAX_ITEMS; i++)
	{
		s_menu_items[i].target = NULL;
		s_menu_items[i].action = NULL;
	}

	s_menu_count = 0;
	s_selected_index = 0;
	s_bound_screen = NULL;
}

void ui_button_select_next(void)
{
	// 当前页面没有注册菜单时，选择键不做任何事。
	if (s_menu_count == 0)
		return;

	s_selected_index = (s_selected_index + 1) % s_menu_count;
	ui_button_apply_selected_style();
}

void ui_button_confirm_selected(void)
{
	// 当前页面没有注册菜单时，确认键不做任何事。
	if (s_menu_count == 0)
		return;

	ui_button_menu_item_t *selected = &s_menu_items[s_selected_index];

	// 优先执行自定义动作，适合页面跳转、写入参数等业务逻辑。
	if (selected->action)
	{
		selected->action();
		return;
	}

	// 如果没有自定义动作，就模拟一次 LVGL 点击事件。
	if (selected->target)
		lv_event_send(selected->target, LV_EVENT_CLICKED, NULL);
}

void ui_button_bind_mode_menu(void)
{
	// 模式页的两个选项。后面 UI 重新导出后，如果控件名变了，只改这里。
	ui_button_menu_item_t mode_items[] = {
		{ui_ModeHWText, ui_button_open_infrared},
		{ui_ModeLYText, ui_button_open_bluetooth},
	};

	ui_button_set_menu(mode_items, 2);
}
