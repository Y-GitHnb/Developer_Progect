#include "myConfig.h"

myConfig myConfigClass = myConfig();

WifiStruct wifiConfig = {
	.ssid = "UniWifi",
	.psw = "zh111111",
	.mode = WIFI_AP,
	.ip = IPAddress(192, 168, 4, 1),
	.gateway = IPAddress(192, 168, 4, 1),
	.subnet = IPAddress(255, 255, 255, 0)};

/* 示例：String cityCode = "101010400";	// 顺义区 */
String g_city_code = ""; // 天气城市代码, 为空自动获取

bool g_ad_flag = true;	   // 显示广告
bool g_auto_bright = true; // 光敏背光控制

// NTP服务器
const byte g_dns_port = 53; // DNS端口号
uint16_t g_udp_port = 8000; // udp端口号

const char g_ntp_server[] = "ntp6.aliyun.com";
const int g_time_zone = 8; // 东八区

byte g_NTP_sync_time = 20; // NTP 时间同步频率, 20 分钟同步一次
byte g_weather_time = 30;  // 天气数据更新频率, 30 分钟同步一次

/* --------------------------------------------------------- */

void myConfig::init(void)
{
	pinMode(BUTTON_PIN, INPUT);
	pinMode(BMSW_PIN, INPUT);
	
	pinMode(SUN_PIN, INPUT);
	randomSeed(analogRead(SUN_PIN)); // 初始化随机数生成器

	ledcSetup(0, 5000, 8);		// PWM 通道0 周期5000Hz，占空比8位 256
	ledcAttachPin(LCDK_PIN, 0); // PWM 输出引脚
	ledcWrite(0, 150);			// 占空比

	EEPROM.begin(8); // 分配8字节存储空间
	g_ad_flag = EEPROM.read(0);
}

/**
 * @brief 将小时数据转换为两位数格式的字符串
 * @param digits 输入的小时数字
 * @return 返回格式化后的小时字符串，不足两位时前面补0
 */
String myConfig::disposeHourData(int digits)
{
	String m_hour_data = "";

	// 如果数字小于10，在前面补0
	if (digits < 10)
		m_hour_data = m_hour_data + "0";

	// 将数字转换为字符串并拼接
	m_hour_data = m_hour_data + digits;

	return m_hour_data;
}

/**
 * @brief 获取格式化的月日字符串
 * @return 返回格式为"X月X日"的字符串，其中X表示当前的月份和日期
 */
String myConfig::monthDay(void)
{
	// 构造格式化的月日字符串
	String m_month_str = String(month());
	m_month_str = m_month_str + "月" + day() + "日";

	return m_month_str;
}

/**
 * @brief 获取当前星期的中文表示
 * @return 返回格式为"周X"的字符串，其中X为中文数字（日、一、二、三、四、五、六）
 */
String myConfig::week(void)
{
	// 定义星期数组，索引0-6分别对应周日到周六
	String m_week[7] = {"日", "一", "二", "三", "四", "五", "六"};
	// 构造星期字符串，格式为"周"加上对应的中文数字
	String m_week_str = "周" + m_week[weekday() - 1];

	return m_week_str;
}

/**
 * @brief 获取格式化的时间字符串（小时:分钟）
 * @return String 格式为"HH:MM"的时间字符串
 */
String myConfig::hourMinute(void)
{
	// 获取并处理小时数据
	String m_hour_str = disposeHourData(hour());

	// 提取背光小时值（此变量在当前函数中未被使用）
	int m_backLight_hour = m_hour_str.toInt();

	// 拼接小时和分钟，形成完整的时间字符串
	m_hour_str = m_hour_str + ":" + disposeHourData(minute());

	return m_hour_str;
}

/**
 * @brief ESP 重启
 *
 * 该函数检测按钮状态，当按钮被按下时执行ESP设备的软重启操作
 * 主要用于配置模式下手动重启设备
 */
void myConfig::setEspRes(void)
{
	// 检测按钮是否被按下，如果按下则执行重启操作
	if (digitalRead(BUTTON_PIN) == KEY_ON)
	{
		delay(500);
		ESP.restart();
	}
}
