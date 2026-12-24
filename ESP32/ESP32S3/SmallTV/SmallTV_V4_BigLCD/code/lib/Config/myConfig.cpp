#include "myConfig.h"

myConfig myConfigClass = myConfig();

WifiStruct wifiConfig = {
	.ssid = "",
	.psw = "",
	.mode = WIFI_AP,
	.ip = IPAddress(192, 168, 4, 1),
	.gateway = IPAddress(192, 168, 4, 1),
	.subnet = IPAddress(255, 255, 255, 0)};

/* 示例：String cityCode = "101010400";	// 顺义区 */
String g_city_code = ""; // 天气城市代码, 为空自动获取

bool g_ad_flag = true;	   // 显示广告
bool g_auto_bright = true; // 光敏背光控制

// 网络与时间
const byte g_dns_port = 53; // DNS端口号

const int g_time_zone = 8; // 东八区

byte g_weather_time = 30; // 天气数据更新频率, 30 分钟同步一次

/* --------------------------------------------------------- */

void myConfig::init(void)
{
	ledcSetup(buzzerChannel, 2700, 8);
	ledcWrite(buzzerChannel, 0);
	ledcAttachPin(buzzerPin, buzzerChannel);
	pinMode(BMSW_PIN, INPUT_PULLUP);

	ledcSetup(0, 5000, 8);		// PWM 通道0 周期5000Hz，占空比8位 256
	ledcAttachPin(LCDK_PIN, 0); // PWM 输出引脚
	ledcWrite(0, 150);			// 占空比

	EEPROM.begin(8); // 分配8字节存储空间
	g_ad_flag = EEPROM.read(0);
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

static uint32_t soundStarted;
static bool sounding;

void myConfig::beep()
{
	if (!keySound)
		return;
	soundStarted = millis();
	sounding = true;
	ledcWrite(buzzerChannel, 64);
}

void myConfig::updateSound()
{
	if (sounding && millis() - soundStarted >= 35)
	{
		ledcWrite(buzzerChannel, 0);
		sounding = false;
	}
}
