#include "button.h"

#include "../Pin/user_pin.h"
#include "../UI/ui.h"

#define UI_BUTTON_MAX_ITEMS 8	 // 页面可显示的最大选项
#define UI_BUTTON_DEBOUNCE_MS 30 // 消抖时间 ms

static uint8_t g_selected_index = 0; // 选中的可选项序号
static uint8_t g_menu_count = 0;	 // 页面有几个可选项

static lv_obj_t *g_bound_screen = NULL;					   // 页面绑定的 LVGL 对象
static ui_button_item_t g_menu_items[UI_BUTTON_MAX_ITEMS]; // 页面可选菜单项

static uint8_t g_screen_history_count = 0;					  // 页面历史记录数量
static lv_obj_t *g_last_active_screen = NULL;				  // 上一个 LVGL 对象
static lv_obj_t *g_screen_history[UI_BUTTON_MAX_ITEMS] = {0}; // 历史 LVGL 对象记录
static lv_obj_t *g_pending_back_target = NULL;				  // 返回的目标页面（切页中）

static void ui_button_set_screen_menu(const ui_button_item_t *items, uint8_t count);
static void ui_button_clear_bind(void);

/* ---------------------------------- 控件 begin ----------------------------------------------- */

static lv_obj_t *ui_button_get_now_roller(void);
/**
 * @brief 获取当前页面滚轮控件
 * @return 当前页面的滚轮控件对象指针，没有返回 NULL
 *
 * 根据当前显示的页面对象，判断是红外模式页面还是蓝牙模式页面
 * 并返回对应的滚轮控件对象
 */
static lv_obj_t *ui_button_get_now_roller(void)
{
	lv_obj_t *current_screen = lv_scr_act(); // 获取当前页面

	if (current_screen == ui_Infrared)
		return ui_HWRoller;

	if (current_screen == ui_Bluetooth)
		return ui_LYRoller;

	return NULL;
}

/* ---------------------------------- 控件 end ----------------------------------------------- */

/* ---------------------------------- 页面 begin ----------------------------------------------- */

// 进入红外页面
static void ui_button_open_infrared(void)
{
	_ui_screen_change(&ui_Infrared,				 // 切换到红外模式页面
					  LV_SCR_LOAD_ANIM_FADE_ON,	 // 左移动画
					  500,						 // 动画时长 1000ms
					  100,						 // 无延迟
					  &ui_Infrared_screen_init); // 切换后调用函数：红外模式页面
}

// 进入蓝牙页面
static void ui_button_open_bluetooth(void)
{
	_ui_screen_change(&ui_Bluetooth,			  // 切换到蓝牙模式页面
					  LV_SCR_LOAD_ANIM_FADE_ON,	  // 左移动画
					  500,						  // 动画时长 1000ms
					  100,						  // 无延迟
					  &ui_Bluetooth_screen_init); // 切换后调用函数：蓝牙模式页面
}

/**
 * @brief 绑定 模式页
 */
static void ui_button_bind_modepage_menu(void)
{
	// 初始两个菜单文本回调
	ui_button_item_t mode_items[] = {
		{ui_ModeHWText, ui_button_open_infrared},
		{ui_ModeLYText, ui_button_open_bluetooth},
	};

	ui_button_set_screen_menu(mode_items, 2);
}

/**
 * @brief 绑定 口径页
 */
static void ui_button_bind_kjpage_menu(void)
{
	ui_button_item_t kjpage_items[] = {
		{ui_KJReadText, NULL},
		{ui_KJWriteText, NULL},
	};

	ui_button_set_screen_menu(kjpage_items, 2);
}

/**
 * @brief 同步页面状态
 *
 * 每次轮询时检查当前页面。
 * 如果回到模式选择页，就自动绑定模式菜单；
 * 如果离开已绑定页面，就清空绑定。
 */
static void ui_button_sync_screen_state(void)
{
	lv_obj_t *m_now_screen_state = lv_scr_act(); // 获取当前显示的页面对象

	if ((m_now_screen_state == ui_Mode) && (g_bound_screen != ui_Mode))
	{
		ui_button_bind_modepage_menu(); // 绑定模式页菜单项
		return;
	}

	if ((m_now_screen_state == ui_KJPage) && (g_bound_screen != ui_KJPage))
	{
		ui_button_bind_kjpage_menu(); // 绑定口径页菜单项
		return;
	}

	if (g_bound_screen && (m_now_screen_state != g_bound_screen))
		ui_button_clear_bind();
}

/* ---------------------------------- 页面 end ----------------------------------------------- */

/* ---------------------------------- 通用 begin ----------------------------------------------- */

/**
 * @brief 清 绑定菜单 标志位
 */
static void ui_button_clear_bind(void)
{
	for (uint8_t i = 0; i < UI_BUTTON_MAX_ITEMS; i++)
	{
		g_menu_items[i].target = NULL;
		g_menu_items[i].action = NULL;
	}

	g_menu_count = 0;
	g_selected_index = 0;
	g_bound_screen = NULL;
}

/**
 * @brief 应用当前选中项的样式
 *
 * 根据 g_selected_index 遍历所有菜单项，给选中项设置蓝色背景白色文字
 * 未选中项设置白色背景黑色文字，同时保持边框固定灰色，避免视觉跳动
 */
static void ui_button_change_key_style(void)
{
	for (uint8_t i = 0; i < g_menu_count; i++)
	{
		if (!g_menu_items[i].target) // 菜单项没有绑定控件
			continue;

		const bool selected = (i == g_selected_index); // 当前菜单项是否被选中

		lv_color_t bg_color = selected ? lv_color_hex(0x00AAFF) : lv_color_hex(0xFFFFFF);	// 背景选中蓝色 没选中白色
		lv_color_t text_color = selected ? lv_color_hex(0xFFFFFF) : lv_color_hex(0x000000); // 文字选中白色 没选中黑色

		lv_obj_set_style_border_color(g_menu_items[i].target, lv_color_hex(0x7D7D7D), LV_PART_MAIN | LV_STATE_DEFAULT); // 边框灰色
		lv_obj_set_style_border_width(g_menu_items[i].target, 3, LV_PART_MAIN | LV_STATE_DEFAULT);						// 边框宽度 3
		lv_obj_set_style_bg_color(g_menu_items[i].target, bg_color, LV_PART_MAIN | LV_STATE_DEFAULT);					// 背景颜色
		lv_obj_set_style_bg_opa(g_menu_items[i].target, 255, LV_PART_MAIN | LV_STATE_DEFAULT);							// 背景不透明
		lv_obj_set_style_text_color(g_menu_items[i].target, text_color, LV_PART_MAIN | LV_STATE_DEFAULT);				// 文字颜色
	}
}

/**
 * @brief 页面切换历史
 *
 * 每次页面切换时，检查当前页面是否与上次活动页面不同
 * 如果不同，则将上次活动页面加入历史记录数组，并更新上次活动页面为当前页面
 * 历史记录最多保存 UI_BUTTON_MAX_ITEMS 个页面
 */
static void ui_button_change_screen_history(void)
{
	lv_obj_t *current_screen = lv_scr_act(); // 获取当前页面

	// 切换页面的时间内不记录
	// 会导致切页变量 g_screen_history_count 自加
	// lv_scr_load_anim(target_screen, LV_SCR_LOAD_ANIM_FADE_ON, 500, 100, false);
	// 是切换页面的 delay(100) 导致的
	// 延时后回退页面也算作新的换页
	// 不延时换页没问题
	if (g_pending_back_target != NULL)
	{
		if (current_screen == g_pending_back_target)
		{
			g_last_active_screen = current_screen;
			g_pending_back_target = NULL;
		}
		return;
	}

	if (g_last_active_screen == NULL)
	{
		g_last_active_screen = current_screen;
		return;
	}

	if (current_screen == g_last_active_screen)
		return;

	if (g_screen_history_count < UI_BUTTON_MAX_ITEMS)
		g_screen_history[g_screen_history_count++] = g_last_active_screen;

	g_last_active_screen = current_screen;
}

/**
 * @brief 设置当前页面的菜单
 * @param items 菜单项数组
 * @param count 菜单项数量
 *
 * 将传入的菜单项注册到按键处理系统中，使按键输入能够在当前页面正确切换和确认菜单项
 */
static void ui_button_set_screen_menu(const ui_button_item_t *items, uint8_t count)
{
	g_menu_count = (count > UI_BUTTON_MAX_ITEMS) ? UI_BUTTON_MAX_ITEMS : count;

	g_selected_index = 0;
	g_bound_screen = lv_scr_act(); // 获取当前显示的页面对象

	// 要用的赋值
	for (uint8_t i = 0; i < g_menu_count; i++)
		g_menu_items[i] = items[i];

	// 不用的清空
	for (uint8_t i = g_menu_count; i < UI_BUTTON_MAX_ITEMS; i++)
	{
		g_menu_items[i].target = NULL;
		g_menu_items[i].action = NULL;
	}

	ui_button_change_key_style(); // 应用当前选中项样式
}

/**
 * @brief 选择菜单项
 * @param flag 是否向下选择菜单项，true 表示选择下一个，false 表示选择上一个
 */
static void ui_button_select_menu(bool flag)
{
	if (g_menu_count == 0)
		return;

	if (flag)
		g_selected_index = (g_selected_index + 1) % g_menu_count;
	else
		// 0 跳转最后一项
		g_selected_index = (g_selected_index == 0) ? g_menu_count - 1 : g_selected_index - 1;

	ui_button_change_key_style(); // 更改样式
}

/**
 * @brief 返回上一个页面
 *
 * 从页面历史记录中获取上一个页面并切换回去
 */
static void ui_button_back_page(void)
{
	if (g_screen_history_count == 0)
		return;

	lv_obj_t *target_screen = g_screen_history[--g_screen_history_count]; // 获取上一个页面对象
	if (target_screen == NULL)
		return;

	g_pending_back_target = target_screen;
	lv_scr_load_anim(target_screen, LV_SCR_LOAD_ANIM_FADE_ON, 500, 100, false); // 切换到上一个页面
}

/**
 * @brief 跳转到下一个页面
 */
static void ui_button_next_page(void)
{
	if (g_menu_count == 0)
		return;

	ui_button_item_t *selected = &g_menu_items[g_selected_index]; // 获取当前选中的菜单

	if (selected->action) // 优先执行自定义动作
	{
		selected->action();
		return;
	}

	if (selected->target) // 没有自定义动作 模拟一次 LVGL 点击事件
		lv_event_send(selected->target, LV_EVENT_CLICKED, NULL);
}

/**
 * @brief 滚轮控件按键事件
 * @param matrix_key 按键值
 * @return 是否处理了该按键事件
 *
 * 根据传入的矩阵按键值，判断是否为上下或确认键
 * 如果是上下键，则更新滚轮控件的选中项
 * 如果是确认键，则触发滚轮控件的值改变事件
 */
static bool ui_button_roller_key(uint8_t matrix_key)
{
	lv_obj_t *roller = ui_button_get_now_roller(); // 获取当前页面滚轮控件
	if (roller == NULL)
		return false;

	uint16_t m_option_count = lv_roller_get_option_cnt(roller); // 获取滚轮控件选项数
	if (m_option_count == 0)
		return true;

	uint16_t m_selected = lv_roller_get_selected(roller); // 获取滚轮控件当前选中项

	if (matrix_key == KEY_UP) // 上键切换选项
	{
		m_selected = (m_selected == 0) ? (m_option_count - 1) : (m_selected - 1);
		lv_roller_set_selected(roller, m_selected, LV_ANIM_ON); // 更新滚轮控件选中项
		return true;
	}

	if (matrix_key == KEY_DOWN) // 下键切换选项
	{
		m_selected = (m_selected + 1) % m_option_count;
		lv_roller_set_selected(roller, m_selected, LV_ANIM_ON);
		return true;
	}

	if (matrix_key == KEY_ENT)
	{
		lv_event_send(roller, LV_EVENT_VALUE_CHANGED, NULL); // 滚轮值改变事件
		return true;
	}

	return false;
}

/* ---------------------------------- 通用 end ----------------------------------------------- */

/* ---------------------------------- 接口 begin ----------------------------------------------- */

/**
 * @brief 初始化按键处理
 *
 * 会清空之前的菜单绑定状态
 * 根据当前页面尝试自动绑定对应的菜单项
 * 使按键输入能够正确控制当前页面的菜单选择
 */
void ui_button_init(void)
{
	ui_button_clear_bind();
	ui_button_sync_screen_state();
}

/**
 * @brief 轮询任务，处理按键输入 触发相应的菜单操作
 */
void ui_button_task(void)
{
	uint8_t m_matrix_key = read_matrix_key_can(); // 键值
	if (m_matrix_key != KEY_NONE)
		Serial.println(m_matrix_key);

	ui_button_change_screen_history(); // 页面历史记录
	ui_button_sync_screen_state();	   // 同步页面状态

	if (ui_button_roller_key(m_matrix_key)) // 滚轮控件
		return;

	if (m_matrix_key == KEY_UP)
		ui_button_select_menu(true);

	if (m_matrix_key == KEY_DOWN)
		ui_button_select_menu(false);

	if (m_matrix_key == KEY_ENT)
		ui_button_next_page();

	if (m_matrix_key == KEY_ESC)
		ui_button_back_page();
}

/* ---------------------------------- 接口 end ----------------------------------------------- */
