#include "user_sensor.h"

#include "../Pin/user_pin.h"

TFT_eSPI tft = TFT_eSPI(TFT_HEIGHT, TFT_WIDTH);

static lv_disp_draw_buf_t draw_buf;					   // LVGL 显示缓冲区
static lv_color_t lv_buf[TFT_HEIGHT * TFT_WIDTH / 10]; // 10 分之一屏幕缓冲区，省内存

/**
 * 刷新显示屏回调函数
 * LVGL 会调用此函数将缓冲区的内容写入显示屏
 * @param disp: 指向显示驱动的指针
 * @param area: 要刷新的区域
 * @param color_p: 指向要写入的颜色数据的指针
 */
/* Display flushing */
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
{
	uint32_t w = (area->x2 - area->x1 + 1);
	uint32_t h = (area->y2 - area->y1 + 1);

	tft.startWrite();										 // 开始写入数据
	tft.setAddrWindow(area->x1, area->y1, w, h);			 // 写入区域
	tft.pushColors((uint16_t *)&color_p->full, w * h, true); // 写入颜色
	tft.endWrite();											 // 结束写入数据

	lv_disp_flush_ready(disp); // LVGL 刷新完成
}

/**
 * 读取触摸屏回调函数
 * LVGL 会调用此函数获取触摸屏的状态和坐标
 * @param indev_driver: 指向输入设备驱动的指针
 * @param data: 指向输入设备数据的指针，用于返回触摸状态
 */
/*Read the touchpad*/
void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data)
{
	uint16_t touchX = 0, touchY = 0;

	bool touched = false; // 没有触摸
	// tft.getTouch(&touchX, &touchY, 600);// 获取触摸坐标，阈值 600

	if (!touched)
		data->state = LV_INDEV_STATE_REL;
	else
	{
		data->state = LV_INDEV_STATE_PR; // 触摸状态为按下

		/*Set the coordinates*/
		data->point.x = touchX;
		data->point.y = touchY;

		Serial.print("Data x ");
		Serial.println(touchX);

		Serial.print("Data y ");
		Serial.println(touchY);
	}
}

/**
 * 初始化传感器和显示屏
 */
void user_sensorInit(void)
{
	Serial.begin(115200);
	// 波特率2400，数据位8，停止位1，使用 UART1 的 RXD 和 TXD 引脚
	Serial2.begin(2400, SERIAL_8N1, U1RXD, U1TXD);

	// LVGL 和 eSPI 初始化有顺序
	lv_init();

	tft.begin();
	tft.setRotation(1);		   // 设置显示的旋转 (0-3)
	tft.fillScreen(TFT_BLACK); // 填充屏幕
	// tft.invertDisplay(0);	// 反转所有显示颜色: 0正常, 1反转
	// tft.setTextColor(TFT_BLACK, TFT_WHITE);	// 设置文本颜色+背景色
	// tft.setTextSize(1);	// 设置文本大小(1-7)

	// 初始化缓冲区
	lv_disp_draw_buf_init(&draw_buf, lv_buf, NULL, TFT_HEIGHT * TFT_WIDTH / 10);

	/*Initialize the display*/ // 显示驱动
	static lv_disp_drv_t disp_drv;
	lv_disp_drv_init(&disp_drv);
	disp_drv.hor_res = TFT_HEIGHT;	   // 水平分辨率
	disp_drv.ver_res = TFT_WIDTH;	   // 垂直分辨率
	disp_drv.flush_cb = my_disp_flush; // 刷新回调函数
	disp_drv.draw_buf = &draw_buf;
	lv_disp_drv_register(&disp_drv);

	/*Initialize the (dummy) input device driver*/ // 触摸驱动
	static lv_indev_drv_t indev_drv;
	lv_indev_drv_init(&indev_drv);
	indev_drv.type = LV_INDEV_TYPE_POINTER;
	indev_drv.read_cb = my_touchpad_read;
	lv_indev_drv_register(&indev_drv);

	pinMode(TFT_BL, OUTPUT);
	analogWrite(TFT_BL, TFT_BRIGHTNESS);

	delay(1000);
	Serial.println("UserInit done...");
}
