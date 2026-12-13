#include "myWeb.h"
#include "myWifi.h"
#include "myTftLcd.h"
#include <HTTPClient.h>

MyWeb myWebClass = MyWeb();

WebServer server(80); // 创建 WebServer
DNSServer dnsServer;  // 创建 DnsServer

// 配网页面代码
static const char g_page_html[] PROGMEM = R"(
	<!DOCTYPE html>
	<html lang='en'>
		<head>
			<meta charset='gbk'>
			
			<meta name="viewport" content="width=device-width,initial-scale=1.0,maximum-scale=1.0,minimum-scale=1.0,user-scalable=no">
			<title>ESP32桌面小电视</title>
			<style type="text/css">
				* { margin: 0; padding: 0; }
				 html { height: 100%; }
				 h2 {text-align: center;color: #fff;line-height: 2.2;}
				 body { height: 100%; background-color: #1F6F4A; 50% 50% no-repeat; background-size: cover;}
				 .dowebok { position: absolute; left: 50%; top: 30%; width: 380px; height: 500px; margin: -200px 0 0 -200px; border: 3px solid #fff; border-radius: 10px; overflow: hidden;}
				 
				 .form-item { position: relative; width: 360px; margin: 0 auto; padding-bottom: 20px;}
				 .form-item input { width: 288px; height: 48px; padding-left: 10px; border: 1px solid #fff; border-radius: 25px; font-size: 18px; color: #fff; background-color: transparent; outline: none;}
				 .send_button { width: 360px; height: 50px; border: 0; border-radius: 25px; font-size: 18px; color: #1f6f4a; outline: none; cursor: pointer; background-color: #fff; }
				 
				 .tip { display: none; position: absolute; left: 20px; top: 52px; font-size: 14px; color: #f50; }
				 .reg-bar { width: 360px; margin: 20px auto 0; font-size: 14px; overflow: hidden;}
				 .reg-bar a { color: #fff; text-decoration: none; }
				 .reg-bar a:hover { text-decoration: underline; }
				 .reg-bar .reg { float: left; }
				 .reg-bar .forget { float: right; }
				 .dowebok ::-webkit-input-placeholder { font-size: 18px; line-height: 1.4; color: #fff;}
				 .dowebok :-moz-placeholder { font-size: 18px; line-height: 1.4; color: #fff;}
				 .dowebok ::-moz-placeholder { font-size: 18px; line-height: 1.4; color: #fff;}
				 .dowebok :-ms-input-placeholder { font-size: 18px; line-height: 1.4; color: #fff;}
				  
				 @media screen and (max-width: 500px) {
				 * { box-sizing: border-box; }
				 .dowebok { position: static; width: auto; height: auto; margin: 0 30px; border: 0; border-radius: 0; }
				 .logo { margin: 50px auto; }
				 .form-item { width: auto; }
				 .form-item input, .form-item button, .reg-bar { width: 100%; }
				 }
				 
			</style>
		</head>
		
		<body>
			<div class="dowebok">
				<h2>参 数 配 置</h2>
				<form style='text-align: center;padding-top: 20px' name='input' action='/' method='POST'>	 
					 <div class="form-item">
						<input id="username" type="text" name='ssid' autocomplete="off" placeholder="WiFi名称">
					 </div>
					 <div class="form-item">
						<input id="password" type="password" name='password' autocomplete="off" placeholder="WiFi密码">
					 </div>
					 <div class="form-item">
						 <input id="citycode" type="citycode" name='citycode' autocomplete="off" placeholder="城市代码,留空则自动定位获取">
					 </div>
					 <div class="form-item">
						 <div id="">
							<input id="send_button" type='submit' value='保存并连接'>
						 </div>
					</div>
					<div class="form-item">
						<div class="user_text">
							<br>
							<p><h3>如何获取cityCode: </h3></p>
							<p>
								<h5>
									1、添加QQ群: 531732157, 群文件源码中CityCode文件夹内的cityCode.js文件, 打开后Ctrl + F输入你的所在地, 可以详细到区, AREAID对应的参数即是城市代码
								</h5>
							</p>
							<p>
								<h5>
									2、城市代码由9位阿拉伯数字组成, 超过位数会导致获取不到数据而无限重启
								</h5>
							</p>
						</div>
				   </div>
					
				</form>	
			 </div>
		</body>
	</html>
	)";

MyWeb::MyWeb()
{
	memset(g_NTP_packet_buf, 0, sizeof(g_NTP_packet_buf));

	this->g_weather_code = 99;

	this->g_warn_flag = 0;
	this->g_get_city_weater_flag = false;
}

/**
 * @brief 处理根路径请求的回调函数
 *
 * 当Web服务器接收到访问根路径("/")的HTTP请求时，此函数会被调用
 * 函数向客户端发送HTTP响应，返回预定义的HTML页面内容
 */
void MyWeb::handleRoot(void)
{
	// 发送HTTP响应：状态码200，MIME类型为text/html，响应体为page_html内容
	server.send_P(200, "text/html; charset=gbk", g_page_html);
}

/**
 * @brief 处理根路径的POST请求，用于接收并保存WiFi配置和城市代码信息
 *
 * 该函数通过HTTP POST请求获取用户输入的WiFi名称、密码
 * 和城市代码(citycode)，并将这些信息保存到非易失性存储器中
 * 保存成功后，向客户端返回提示信息，并重启设备以应用新的网络配置
 */
void MyWeb::handleRootPost(void)
{
	const String ssid = server.arg("ssid");
	const String password = server.arg("password");
	const String city = server.arg("citycode");
	if (ssid.isEmpty() || ssid.length() > 32 || !server.hasArg("password") ||
		password.length() > 64 || (!city.isEmpty() &&
		(city.length() != 9 || strspn(city.c_str(), "0123456789") != 9)))
	{
		server.send(400, "text/plain; charset=utf-8", "Check SSID (1-32 bytes), password (up to 64 bytes), and city code (blank or 9 digits).");
		return;
	}

	if (!wifiPreferences.begin("wifi", false))
	{
		server.send(500, "text/plain", "Cannot open WiFi settings");
		return;
	}
	// 最后写 SSID 作为有效标志。写入中断时，下次开机会回到配网页。
	bool saved = !wifiPreferences.isKey("ssid") || wifiPreferences.remove("ssid");
	if (saved)
	{
		wifiPreferences.putString("password", password);
		wifiPreferences.putString("citycode", city);
		saved = wifiPreferences.isKey("password") && wifiPreferences.getString("password") == password &&
				wifiPreferences.isKey("citycode") && wifiPreferences.getString("citycode") == city &&
				wifiPreferences.putString("ssid", ssid) == ssid.length();
	}
	wifiPreferences.end();
	if (!saved)
	{
		server.send(500, "text/plain", "Cannot save WiFi settings");
		return;
	}

	// 返回保存成功的响应信息
	server.send(200, "text/html", "<meta charset='gbk'><h1>保存成功, ESP32桌面小电视重启中...</h1>");
	delay(2000);

	ESP.restart();
}

/**
 * @brief 初始化Web服务器
 *
 * 该函数用于初始化Web服务器，设置路由处理函数并启动服务器
 * 配置了根路径的GET和POST请求处理，以及未找到页面的处理函数
 */
void MyWeb::initWebServer(void)
{
	server.on("/", HTTP_GET, [this]()
			  { this->handleRoot(); }); // 设置 get 回调函数
	server.onNotFound([this]()
					  { this->handleRoot(); }); // 设置无法响应 http 的回调函数
	server.on("/", HTTP_POST, [this]()
			  { this->handleRootPost(); }); // 设置 post 回调函数

	server.begin(); // 启动 WebServer
}

/**
 * @brief 初始化DNS服务器
 *
 * 该函数用于启动DNS服务器，监听指定端口并绑定到WiFi配置的IP地址
 * 当DNS服务器启动成功时，会通过串口输出成功信息；否则输出失败信息
 */
void MyWeb::initDNS(void)
{
	// 尝试启动DNS服务器，监听g_dns_port端口，域名为"*"（匹配所有域名），绑定到wifiConfig.ip地址
	if (dnsServer.start(g_dns_port, "*", wifiConfig.ip))
	{
		Serial.println("start dnsserver success.");
	}
	else
		Serial.println("start dnsserver failed.");
}

/**
 * @brief 向指定地址发送NTP协议数据包以请求时间戳
 *
 * 该函数构造一个标准的NTP请求数据包，并通过UDP协议发送到指定的NTP服务器。
 * NTP包包含必要的协议头信息和标识字段，用于与NTP服务器进行时间同步通信。
 *
 * @param address 目标NTP服务器的IP地址引用
 */
void MyWeb::sendNtpPacket(IPAddress &address)
{
	// 清空NTP数据包缓冲区，确保初始状态为全零
	memset(g_NTP_packet_buf, 0, NTP_PACKET_SIZE);

	// 设置NTP协议头部字段
	g_NTP_packet_buf[0] = 0b11100011; // LI, Version, Mode
	g_NTP_packet_buf[1] = 0;		  // Stratum, or type of clock
	g_NTP_packet_buf[2] = 6;		  // Polling Interval
	g_NTP_packet_buf[3] = 0xEC;		  // Peer Clock Precision

	// 设置Root Delay和Root Dispersion字段为零（占用字节4-11）

	// 设置参考标识符字段（Reference Identifier）
	g_NTP_packet_buf[12] = 49;
	g_NTP_packet_buf[13] = 0x4E;
	g_NTP_packet_buf[14] = 49;
	g_NTP_packet_buf[15] = 52;

	// 所有NTP字段已设置完成，现在发送请求数据包
	wifiUdp.beginPacket(address, 123); // NTP请求使用123端口
	wifiUdp.write(g_NTP_packet_buf, NTP_PACKET_SIZE);
	wifiUdp.endPacket();
}

/**
 * @brief 通过NTP协议获取网络时间
 *
 * 该函数通过UDP协议向NTP服务器发送时间请求包，并解析返回的时间数据，
 * 将NTP时间戳转换为Unix时间戳格式返回。
 *
 * @return time_t 返回Unix时间戳，如果同步失败则返回0
 *         成功时返回自1970年1月1日00:00:00 UTC以来的秒数
 *         失败时返回0
 */
time_t MyWeb::getNtpTime(void)
{
	// 定义NTP服务器的IP地址变量
	IPAddress ntpServerIP;

	// 清空UDP接收缓冲区中的所有数据包
	while (wifiUdp.parsePacket() > 0)
		wifiUdp.flush();

	// 根据域名解析NTP服务器IP地址
	if (WiFi.status() != WL_CONNECTED || !WiFi.hostByName(g_ntp_server, ntpServerIP))
		return 0;

	// 发送NTP请求数据包到指定服务器
	myWebClass.sendNtpPacket(ntpServerIP);

	// 记录开始等待响应的时间点
	uint32_t m_begin_wait = millis();

	// 等待NTP服务器响应，超时时间为1500毫秒
	while (millis() - m_begin_wait < 1500)
	{
		// 检查是否有UDP数据包到达
		delay(1);
		int size = wifiUdp.parsePacket();
		if (size > 0 && size < NTP_PACKET_SIZE)
			wifiUdp.flush();

		// 如果接收到的数据包大小符合NTP数据包要求
		if (size >= NTP_PACKET_SIZE)
		{
			// 打印NTP同步成功信息
			Serial.println("可以呀, 你的 NTP 同步成功啦！");

			// 读取NTP响应数据包到缓冲区
			wifiUdp.read(myWebClass.g_NTP_packet_buf, NTP_PACKET_SIZE);

			// 提取NTP时间戳字段（从1900年1月1日开始计算的秒数）
			uint32_t m_secsSince1900;

			// 将从位置40开始的四个字节转换为长整型数
			m_secsSince1900 = (uint32_t)myWebClass.g_NTP_packet_buf[40] << 24;
			m_secsSince1900 |= (uint32_t)myWebClass.g_NTP_packet_buf[41] << 16;
			m_secsSince1900 |= (uint32_t)myWebClass.g_NTP_packet_buf[42] << 8;
			m_secsSince1900 |= (uint32_t)myWebClass.g_NTP_packet_buf[43];

			// 将NTP时间戳转换为Unix时间戳并应用时区偏移
			// 减去70年秒数差(1970-1900)并加上时区偏移
			return m_secsSince1900 - 2208988800UL + g_time_zone * SECS_PER_HOUR;
		}
	}

	// NTP同步超时，打印失败信息
	Serial.println("NTP 同步失败, 别气馁, 下次会成功的...");
	return 0;
}

// 两个天气接口共用请求头，失败交给主循环定时重试。
static String fetchWeather(const String &url)
{
	HTTPClient httpClient;
	if (!httpClient.begin(url))
		return "";
	httpClient.setConnectTimeout(5000);
	httpClient.setTimeout(5000);
	httpClient.setUserAgent("Mozilla/5.0 (iPhone; CPU iPhone OS 11_0 like Mac OS X) AppleWebKit/604.1.38 (KHTML, like Gecko) Version/11.0 Mobile/15A372 Safari/604.1");
	httpClient.addHeader("Referer", "http://www.weather.com.cn/");
	const int status = httpClient.GET();
	String response;
	if (status == HTTP_CODE_OK)
		response = httpClient.getString();
	else
		Serial.printf("Weather HTTP error: %d\n", status);
	httpClient.end();
	return response;
}

// 网站在一段脚本中返回多个 JSON 对象，缺少分隔符时跳过该段。
static String weatherSection(const String &response, const char *start, const char *end)
{
	const int marker = response.indexOf(start);
	if (marker < 0)
		return "";
	const int first = marker + strlen(start);
	const int last = response.indexOf(end, first);
	if (last < first)
		return "";
	return response.substring(first, last);
}

void MyWeb::getCityWeater(void)
{
	const String response = fetchWeather("http://d1.weather.com.cn/weather_index/" + g_city_code + ".html?_=" + String(now()));
	String city = weatherSection(response, "weatherinfo\":", "};var alarmDZ");
	String current = weatherSection(response, "dataSK =", ";var dataZS");
	String forecast = weatherSection(response, "\"f\":[", ",{\"fa\"");
	if (city.isEmpty() || current.isEmpty() || forecast.isEmpty())
		return;

	String warning = weatherSection(response, "alarmDZ ={\"w\":[", "]};var dataSK");
	String advice = weatherSection(response, ";var dataZS ={\"zs\":", ",\"cn\":");
	g_warn_flag = warning.length() >= 40;
	myLcdClass.showWeaterData(&city, &current, &forecast, &advice, &warning);
	g_get_city_weater_flag = true;
}

void MyWeb::getCityCode(void)
{
	const String response = fetchWeather("http://wgeo.weather.com.cn/ip/?_=" + String(now()));
	const int marker = response.indexOf("id=");
	if (marker < 0)
		return;

	const String city = response.substring(marker + 4, marker + 13);
	if (city.length() == 9 && strspn(city.c_str(), "0123456789") == 9)
		g_city_code = city;
}

void MyWeb::updateCityMsg(void)
{
	// 首次立即刷新。正常沿用原来的 20 分钟间隔，失败后隔一分钟重试。
	static bool firstUpdate = true;
	static uint32_t lastUpdate = 0;
	const uint32_t interval = g_get_city_weater_flag ? g_NTP_sync_time * 60000UL : 60000UL;
	if (WiFi.status() != WL_CONNECTED || (!firstUpdate && millis() - lastUpdate < interval))
		return;

	firstUpdate = false;
	g_get_city_weater_flag = false;
	if (g_city_code.length() < 8)
		getCityCode();
	if (g_city_code.length() >= 8)
		getCityWeater();
	lastUpdate = millis();
}
