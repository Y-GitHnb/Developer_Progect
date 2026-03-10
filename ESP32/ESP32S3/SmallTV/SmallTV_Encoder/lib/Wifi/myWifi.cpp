#include "myWifi.h"

MyWifi myWifiClass = MyWifi("桌面小电视");

Preferences wifiPreferences = Preferences();
WiFiUDP wifiUdp = WiFiUDP();

MyWifi::MyWifi(const char *name)
{
	if (name == nullptr)
	{
		this->AP_NAME = nullptr;
	}
	else
	{
		size_t len = strlen(name);
		char *temp = new char[len + 1];
		strcpy(temp, name);
		this->AP_NAME = temp;
	}

	this->g_setwifi_flag = false;
}

/**
 * @brief 配置WiFi连接和相关服务
 *
 * 该函数负责初始化WiFi配置，启动SoftAP模式，初始化Web服务器和DNS服务
 * 并等待WiFi连接成功。在连接过程中会持续处理HTTP和DNS请求
 */
void MyWifi::config(void)
{
	// 初始化LCD显示连接WiFi状态
	myLcdClass.connectWifi();

	// 设置ESP32设备名为"Smart-ESP32"
	WiFi.hostname("Smart-ESP32");

	// 配置WiFi工作模式和SoftAP网络参数
	WiFi.mode(wifiConfig.mode);
	WiFi.softAPConfig(wifiConfig.ip, wifiConfig.gateway, wifiConfig.subnet);

	// 启动SoftAP热点服务
	if (WiFi.softAP(AP_NAME))
	{
		Serial.println("ESP32 SoftAP is right");
	}

	// 初始化Web服务器和DNS服务
	myWebClass.initWebServer();
	myWebClass.initDNS();

	// 等待WiFi连接完成，期间持续处理客户端请求
	while (g_setwifi_flag == false)
	{
		// 处理HTTP和DNS客户端请求
		server.handleClient();
		dnsServer.processNextRequest();

		// 检查WiFi连接状态，连接成功后退出循环
		if (WiFi.status() == WL_CONNECTED)
		{
			server.stop();
			g_setwifi_flag = true;
		}
	}
}

/**
 * @brief 首次连接WiFi函数
 *
 * 该函数用于首次连接WiFi网络，从存储中读取WiFi配置信息，
 * 如果没有找到有效的SSID配置，则调用初始化函数进行配置。
 */
void MyWifi::init(void)
{
	// 从NVS存储中读取WiFi配置信息
	wifiPreferences.begin("wifi", false);

	wifiConfig.ssid = wifiPreferences.getString("ssid", "none");
	wifiConfig.psw = wifiPreferences.getString("password", "none");
	g_city_code = wifiPreferences.getString("citycode", "none");
	wifiPreferences.end();

	// 检查是否已保存有效的WiFi配置，如果没有则进入初始化流程
	if (wifiConfig.ssid == "none")
	{
		this->config();
#if WS2812_ON
		myWs2812Class.showColor(WS2812_COLOR_RED);
#endif
	}
	else
	{
		Serial.println("ssid: " + wifiConfig.ssid);
		Serial.println("password: " + wifiConfig.psw);
		Serial.println("citycode: " + g_city_code);
	}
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

#if WS2812_ON
	myWs2812Class.showColor(WS2812_COLOR_BLUE);
#endif
	Serial.println("正在连接" + wifiConfig.ssid + " ...");

	// 启动WiFi连接
	WiFi.begin(wifiConfig.ssid.c_str(), wifiConfig.psw.c_str());

	// 等待WiFi连接完成
	while (WiFi.status() != WL_CONNECTED)
	{
		// 显示连接进度条动画
		for (byte m_flag = 0; m_flag < 10; m_flag++)
		{
			myLcdClass.loading(100, 1);
			m_connectTimes++;

			// 如果连接超时则进入配网模式
			if (m_connectTimes >= 190)
			{
#if WS2812_ON
				myWs2812Class.showColor(WS2812_COLOR_YELLOW);
#endif
				m_connectTimes = 0;
				// 显示连接失败界面
				myLcdClass.displayConnectWifiFalse();
				// 进入配网流程
				this->config();
			}
		}
	}

	// 等待加载动画完成
	while (myLcdClass.g_load_num < 194 & m_connectTimes <= 189)
	{
		myLcdClass.loading(0, 5);
		m_connectTimes = 0;
	}
#if WS2812_ON
	myWs2812Class.showColor(WS2812_COLOR_GREEN);
#endif

	// 输出本地IP地址信息
	Serial.print("本地IP: ");
	Serial.println(WiFi.localIP());

	// 启动UDP服务
	wifiUdp.begin(g_udp_port);

	// 设置NTP时间同步服务
	setSyncProvider(myWebClass.getNtpTime);
	setSyncInterval(g_NTP_sync_time * 60);
}

/**
 * @brief WiFi重连处理函数
 *
 * @details 定期检查WiFi连接状态，如果断开连接则重启设备
 */
void MyWifi::wifiReconnection(void)
{
	// 静态变量记录上次检查时间，避免频繁检查
	static uint32_t m_prve_wifi_time = 0;

	// wifi 重连
	// 每隔60秒检查一次WiFi连接状态
	if (millis() - m_prve_wifi_time >= 60000)
	{
		// 更新检查时间
		m_prve_wifi_time = millis();

		// 检查WiFi是否断开，如果断开则重启设备
		if (WiFi.status() != WL_CONNECTED)
		{
			Serial.println("断网咯, 正在为你重启...");
			ESP.restart();
		}
	}
}
