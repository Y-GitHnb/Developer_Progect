#include "myWifi.h"
#include "myWeb.h"
#include "myTftLcd.h"

MyWifi myWifiClass;
static const char AP_NAME[] = "桌面小电视";

Preferences wifiPreferences = Preferences();
WiFiUDP wifiUdp = WiFiUDP();

// 配网期间保持热点和 DNS 可用。网页保存成功后会重启并加载新配置。
void MyWifi::config(void)
{
	myLcdClass.connectWifi();
	WiFi.hostname("Smart-ESP32");
	WiFi.mode(wifiConfig.mode);
	WiFi.softAPConfig(wifiConfig.ip, wifiConfig.gateway, wifiConfig.subnet);
	while (!WiFi.softAP(AP_NAME))
	{
		Serial.println("SoftAP failed, retrying...");
		delay(1000);
	}

	myWebClass.initWebServer();
	myWebClass.initDNS();
	for (;;)
	{
		server.handleClient();
		dnsServer.processNextRequest();
		delay(1);
	}
}

void MyWifi::init(void)
{
	// 从NVS存储中读取WiFi配置信息
	wifiPreferences.begin("wifi", false);

	wifiConfig.ssid = wifiPreferences.getString("ssid", "");
	wifiConfig.psw = wifiPreferences.getString("password", "");
	g_city_code = wifiPreferences.getString("citycode", "");
	wifiPreferences.end();

	if (wifiConfig.ssid.isEmpty())
		config();
}

/**
 * @brief 连接WiFi网络
 *
 * @details 初始化WiFi连接，显示连接进度，如果连接失败则进入配网模式
 *          连接成功后启动UDP服务并设置NTP时间同步
 */
void MyWifi::connectWifi(void)
{
	// 连接尝试计数器
	int m_connectTimes = 0;

	Serial.println("正在连接" + wifiConfig.ssid + " ...");

	// 启动WiFi连接
	WiFi.begin(wifiConfig.ssid.c_str(), wifiConfig.psw.c_str());

	// 等待WiFi连接完成
	while (WiFi.status() != WL_CONNECTED)
	{
		myLcdClass.loading(100, 1);
		if (++m_connectTimes >= 190 && WiFi.status() != WL_CONNECTED)
		{
			myLcdClass.displayConnectWifiFalse();
			this->config();
		}
	}

	// 等待加载动画完成
	while (myLcdClass.g_load_num < 194)
	{
		myLcdClass.loading(0, 5);
	}

	// 输出本地IP地址信息
	Serial.print("本地IP: ");
	Serial.println(WiFi.localIP());

	// 启动UDP服务
	wifiUdp.begin(g_udp_port);

	// 设置NTP时间同步服务
	setSyncProvider(myWebClass.getNtpTime);
	setSyncInterval(g_NTP_sync_time * 60);
}

// 断线满一分钟先重连，再过一分钟仍未恢复时沿用启动配网流程。
void MyWifi::wifiReconnection(void)
{
	static uint32_t lastCheck = 0;
	static bool reconnectPending = false;
	if (WiFi.status() == WL_CONNECTED)
	{
		lastCheck = millis();
		reconnectPending = false;
		return;
	}
	if (millis() - lastCheck < 60000)
		return;

	lastCheck = millis();
	if (reconnectPending)
		ESP.restart();
	else
	{
		Serial.println("WiFi reconnecting...");
		WiFi.reconnect();
		reconnectPending = true;
	}
}
