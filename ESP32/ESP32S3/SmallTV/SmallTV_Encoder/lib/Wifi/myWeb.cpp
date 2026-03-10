#include "myWeb.h"

MyWeb myWebClass = MyWeb();

WebServer server(80); // 创建 WebServer
DNSServer dnsServer;  // 创建 DnsServer

// 配网页面代码
String g_page_html = R"(
	<!DOCTYPE html>
	<html lang='en'>
		<head>
			<meta charset='GB 2312'>
			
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
	memset(g_sta_ssid, 0, sizeof(g_sta_ssid));
	memset(g_sta_paw, 0, sizeof(g_sta_paw));
	memset(g_citycode, 0, sizeof(g_citycode));

	memset(g_NTP_packet_buf, 0, sizeof(g_NTP_packet_buf));

	this->g_weather_code = 99;

	this->g_warn_flag = 0;
	this->g_get_city_weater_flag = false;
	this->g_get_city_code_flag = false;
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
	server.send(200, "text/html", g_page_html);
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
	// 获取并验证 WiFi 名称参数
	if (server.hasArg("ssid")) // WiFi 名称参数存在
	{
		Serial.print("got ssid:");
		strcpy(g_sta_ssid, server.arg("ssid").c_str());
		Serial.println(g_sta_ssid);
	}
	else
	{
		Serial.println("error, not found ssid");
		server.send(200, "text/html", "<meta charset='GB 2312'>提示: 请输入WiFi名称");
		return;
	}

	// 获取并验证WiFi密码参数
	if (server.hasArg("password"))
	{
		Serial.print("got password:");
		strcpy(g_sta_paw, server.arg("password").c_str());
		Serial.println(g_sta_paw);
	}
	else
	{
		Serial.println("error, not found password");
		server.send(200, "text/html", "<meta charset='GB 2312'>提示: 请输入WiFi密码");
		return;
	}

	// 获取并验证城市代码参数
	if (server.hasArg("citycode"))
	{
		Serial.print("got citycode:");
		strcpy(g_citycode, server.arg("citycode").c_str());
		Serial.println(g_citycode);
	}
	else
	{
		Serial.println("error, not found citycode");
		server.send(200, "text/html", "<meta charset='GB 2312'>提示: 请输入城市代码");
		return;
	}

	// 将配置信息保存到
	wifiPreferences.begin("wifi", false);
	wifiPreferences.putString("ssid", g_sta_ssid);
	wifiPreferences.putString("password", g_sta_paw);
	wifiPreferences.putString("citycode", g_citycode);
	wifiPreferences.end();

	// 返回保存成功的响应信息
	server.send(200, "text/html", "<meta charset='GB 2312'><h1>保存成功, ESP32桌面小电视重启中...</h1>");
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
		;

	// 根据域名解析NTP服务器IP地址
	WiFi.hostByName(g_ntp_server, ntpServerIP);

	// 发送NTP请求数据包到指定服务器
	myWebClass.sendNtpPacket(ntpServerIP);

	// 记录开始等待响应的时间点
	uint32_t m_begin_wait = millis();

	// 等待NTP服务器响应，超时时间为1500毫秒
	while (millis() - m_begin_wait < 1500)
	{
		// 检查是否有UDP数据包到达
		int size = wifiUdp.parsePacket();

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

/**
 * @brief 获取指定城市的天气数据并显示
 *
 * 该函数通过向中国天气网发起 HTTP 请求，获取当前城市相关的天气信息，
 * 包括基本天气、生活指数、未来预报及气象预警等，并将解析后的数据传递给 LCD 显示类进行展示。
 * 若请求失败或超时（超过5秒），则终止本次尝试。
 *
 * 全局变量使用说明：
 * - g_get_city_weater_flag：标志是否成功获取到天气数据
 * - g_city_code：目标城市的编码
 * - g_warn_flag：用于标识是否有气象预警信息
 */
void MyWeb::getCityWeater(void)
{
	int m_old_connection_times = millis();
	int m_new_connection_times = 0;

	// 创建 HTTPClient 对象以发起网络请求
	HTTPClient httpClient;
	while (this->g_get_city_weater_flag == false)
	{
		// 构造请求 URL，包含城市代码和时间戳防止缓存
		String m_URL = "http://d1.weather.com.cn/weather_index/" + g_city_code + ".html?_=" + String(now());
		// String m_URL = "https://www.weather.com.cn/weather1d/" + g_city_code + ".shtml?_=" + String(now());

		httpClient.begin(m_URL);

		// 设置浏览器用户代理与来源页面引用，模拟真实访问行为
		httpClient.setUserAgent("Mozilla/5.0 (iPhone; CPU iPhone OS 11_0 like Mac OS X) AppleWebKit/604.1.38 (KHTML, like Gecko) Version/11.0 Mobile/15A372 Safari/604.1");
		httpClient.addHeader("Referer", "http://www.weather.com.cn/");

		// 发起 GET 请求并记录响应状态码
		int m_http_code = httpClient.GET();
		Serial.println("正在获取天气数据: " + m_URL);

		// 判断服务器是否正确响应
		if (m_http_code == HTTP_CODE_OK)
		{
			// 获取完整的网页返回内容
			String m_get_http_str = httpClient.getString();
			Serial.println(m_get_http_str);

			// 提取主要天气信息部分的 JSON 数据
			int indexStart = m_get_http_str.indexOf("weatherinfo\":");
			int indexEnd = m_get_http_str.indexOf("};var alarmDZ");
			String jsonCityDZ = m_get_http_str.substring(indexStart + 13, indexEnd);

			// 提取气象预警信息，判断是否存在有效预警
			indexStart = m_get_http_str.indexOf("alarmDZ ={\"w\":[");
			indexEnd = m_get_http_str.indexOf("]};var dataSK");
			String jsonDataWarn1 = m_get_http_str.substring(indexStart + 15, indexEnd);

			if (jsonDataWarn1.length() >= 40)
			{
				this->g_warn_flag = 1; // 存在预警信息
			}
			else
			{
				this->g_warn_flag = 0; // 无预警信息
			}

			// 提取实时天气数据
			indexStart = m_get_http_str.indexOf("dataSK =");
			indexEnd = m_get_http_str.indexOf(";var dataZS");
			String jsonDataSK = m_get_http_str.substring(indexStart + 8, indexEnd);

			// 提取近期天气预报的部分数据
			indexStart = m_get_http_str.indexOf("\"f\":[");
			indexEnd = m_get_http_str.indexOf(",{\"fa\"");
			String jsonFC = m_get_http_str.substring(indexStart + 5, indexEnd);

			// 提取生活指数建议相关数据
			indexStart = m_get_http_str.indexOf(";var dataZS ={\"zs\":");
			indexEnd = m_get_http_str.indexOf(",\"cn\":\"长沙\"};var fc =");
			String jsonSuggest = m_get_http_str.substring(indexStart + 19, indexEnd);

			// 将所有提取的数据传入 LCD 显示模块处理
			myLcdClass.showWeaterData(&jsonCityDZ, &jsonDataSK, &jsonFC, &jsonSuggest, &jsonDataWarn1);
			Serial.println("天气数据获取成功");
			this->g_get_city_weater_flag = true;

#if WS2812_ON
			myWs2812Class.showColor(WS2812_COLOR_PURPLE);
#endif
		}
		else
		{
			Serial.println("请求城市天气错误: " + String(m_http_code) + " 正在重新获取...");
			String m_get_http_str = httpClient.getString();
			Serial.println(m_get_http_str);

#if WS2812_ON
			myWs2812Class.showColor(WS2812_COLOR_RED);
#endif
		}

		// 控制最大等待时间为5秒，避免长时间阻塞
		m_new_connection_times = millis();
		if ((m_new_connection_times - m_old_connection_times) >= 5000)
		{
			break;
		}
	}

	// 关闭 HTTP 连接释放资源
	httpClient.end();
}

/**
 * @brief 获取城市代码
 *
 * 该函数通过向中国天气网发起HTTP请求，解析返回数据以获取当前设备所在城市的代码。
 * 城市代码用于后续获取天气信息。若获取失败或超时，则会尝试重新获取，超过5秒则重启设备。
 */
void MyWeb::getCityCode(void)
{
	int m_old_connection_times = millis();
	int m_new_connection_times = 0;

	// 创建 HTTPClient 对象用于网络请求
	HTTPClient httpClient;

	// 循环尝试获取城市代码，直到成功为止
	while (this->g_get_city_code_flag == false)
	{
		// 构造带时间戳的URL，防止缓存影响结果
		String m_URL = "http://wgeo.weather.com.cn/ip/?_=" + String(now());

		// 初始化HTTP客户端并设置目标URL
		httpClient.begin(m_URL);

		// 设置请求头中的User-Agent，模拟移动浏览器访问
		httpClient.setUserAgent("Mozilla/5.0 (iPhone; CPU iPhone OS 11_0 like Mac OS X) AppleWebKit/604.1.38 (KHTML, like Gecko) Version/11.0 Mobile/15A372 Safari/604.1");

		// 添加Referer头部，符合网站安全策略要求
		httpClient.addHeader("Referer", "http://www.weather.com.cn/");

		// 发起GET请求，并输出提示信息到串口
		int m_http_code = httpClient.GET();
		Serial.println("数据请求中...");

		// 判断HTTP响应状态是否为200（OK）
		if (m_http_code == HTTP_CODE_OK)
		{
			// 获取响应字符串内容
			String m_get_http_str = httpClient.getString();

			// 在响应中查找"id="字段位置
			int m_id_data = m_get_http_str.indexOf("id=");

			// 若找到"id="字段，则提取其后的城市代码
			if (m_id_data > -1)
			{
				// 提取从 id= 后第4位开始的9个字符作为城市代码
				g_city_code = m_get_http_str.substring(m_id_data + 4, m_id_data + 4 + 9);
				Serial.println("获取城市代码成功");

				// 标记已成功获取城市代码，并调用获取天气的方法
				this->g_get_city_code_flag = true;
				this->getCityWeater();

#if WS2812_ON
				myWs2812Class.showColor(WS2812_COLOR_PURPLE);
#endif
			}
			else
			{
				// 没有找到有效数据，打印错误信息并重试
				Serial.println("获取城市代码失败, 正在重新获取...");
			}
		}
		else
		{
			// 请求未成功，打印HTTP状态码并继续重试
			Serial.print("请求城市代码错误: ");
			Serial.println(String(m_http_code) + "正在重新获取...");

#if WS2812_ON
			myWs2812Class.showColor(WS2812_COLOR_RED);
#endif
		}

		// 更新当前时间，判断是否超时
		m_new_connection_times = millis();

		// 如果请求总耗时超过5秒，则重启ESP32模块
		if ((m_new_connection_times - m_old_connection_times) >= 5000)
		{
			ESP.restart(); // 重启ESP32
		}
	}

	// 关闭HTTP连接，释放资源
	httpClient.end();
}

void MyWeb::updateCityMsg(void)
{
	static uint32_t m_update_time = 0;

	// 更新时，网络环境差的情况下，屏幕会有短暂停止刷新过程，网络环境好，该过程不明显，很难看出差别
	if ((millis() - m_update_time) > (g_NTP_sync_time * 60000))
	{
		m_update_time = millis();

		this->g_get_city_weater_flag = false;
		this->g_get_city_code_flag = false;

		this->getCityWeater();
	}
}
