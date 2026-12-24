#include "myWeb.h"
#include "myWifi.h"
#include "weatherData.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <new>

MyWeb myWebClass = MyWeb();

WebServer server(80); // 创建 WebServer
DNSServer dnsServer;  // 创建 DnsServer

// 配网页面代码
extern const char g_page_html[] asm("_binary_lib_Wifi_portal_html_start");

/**
 * @brief 处理根路径请求的回调函数
 *
 * 当Web服务器接收到访问根路径("/")的HTTP请求时, 此函数会被调用
 * 函数向客户端发送HTTP响应, 返回预定义的HTML页面内容
 */
void MyWeb::handleRoot(void)
{
	// 发送HTTP响应：状态码200, MIME类型为text/html, 响应体为page_html内容
	server.send_P(200, "text/html; charset=utf-8", g_page_html);
}

/**
 * @brief 处理根路径的POST请求, 用于接收并保存WiFi配置和城市代码信息
 *
 * 该函数通过HTTP POST请求获取用户输入的WiFi名称、密码
 * 和城市代码(citycode), 并将这些信息保存到非易失性存储器中
 * 保存成功后, 向客户端返回提示信息, 并重启设备以应用新的网络配置
 */
void MyWeb::handleRootPost(void)
{
	const String ssid = server.arg("ssid");
	const String password = server.arg("password");
	const String city = server.arg("citycode");
	if (ssid.isEmpty() || ssid.length() > 32 || !server.hasArg("password") ||
		password.length() > 64 || (!city.isEmpty() && (city.length() != 9 || strspn(city.c_str(), "0123456789") != 9)))
	{
		server.send(400, "text/plain; charset=utf-8", "请返回检查网络名称、密码和城市代码。");
		return;
	}

	if (!wifiPreferences.begin("wifi", false))
	{
		server.send(500, "text/plain; charset=utf-8", "无法打开网络设置，请重试。");
		return;
	}
	wifiPreferences.putString("password", password);
	wifiPreferences.putString("citycode", city);
	wifiPreferences.putString("ssid", ssid);
	const bool saved = wifiPreferences.getString("ssid") == ssid &&
					   wifiPreferences.getString("password", "!") == password &&
					   wifiPreferences.getString("citycode", "!") == city;
	wifiPreferences.end();
	if (!saved)
	{
		server.send(500, "text/plain; charset=utf-8", "网络设置保存失败，请重试。");
		return;
	}

	// 返回保存成功的响应信息
	server.send(200, "text/html; charset=utf-8", R"HTML(
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>网络设置已保存</title>
<body style="background:#d9d5ff;color:#282640;text-align:center;font:16px/1.7 system-ui;padding:14vh 16px">
<main style="max-width:360px;margin:auto;background:#fffdf8;padding:32px 18px;border:2px solid;border-radius:24px;box-shadow:5px 6px">
<div style="font-size:44px;color:#ea7254">♥</div><h2>网络设置已保存</h2>
小电视正在重启，请看屏幕确认连接结果。<br>手机现在可以切回原来的网络。</main>)HTML");
	delay(2000);

	ESP.restart();
}

/**
 * @brief 初始化Web服务器
 *
 * 该函数用于初始化Web服务器, 设置路由处理函数并启动服务器
 * 配置了根路径的GET和POST请求处理, 以及未找到页面的处理函数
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
 * 该函数用于启动DNS服务器, 监听指定端口并绑定到WiFi配置的IP地址
 * 当DNS服务器启动成功时, 会通过串口输出成功信息；否则输出失败信息
 */
void MyWeb::initDNS(void)
{
	// 尝试启动DNS服务器, 监听g_dns_port端口, 域名为"*"（匹配所有域名）, 绑定到wifiConfig.ip地址
	if (dnsServer.start(g_dns_port, "*", wifiConfig.ip))
	{
		Serial.println("start dnsserver success.");
	}
	else
		Serial.println("start dnsserver failed.");
}

// 网络任务不访问 TFT、TimeLib 或灯带。队列只传指针，不能按字节复制 String。
namespace
{
	QueueHandle_t results;

	bool httpGet(const String &url, String &body)
	{
		HTTPClient http;
		http.setConnectTimeout(4000);
		http.setTimeout(4500);
		if (!http.begin(url))
			return false;
		http.setUserAgent("Mozilla/5.0 (iPhone; CPU iPhone OS 11_0 like Mac OS X) AppleWebKit/604.1.38 (KHTML, like Gecko) Version/11.0 Mobile/15A372 Safari/604.1");
		http.addHeader("Referer", "http://www.weather.com.cn/");
		int status = http.GET();
		if (status == HTTP_CODE_OK && http.getSize() <= 65536)
			body = http.getString();
		http.end();
		if (status != HTTP_CODE_OK)
			Serial.printf("[Weather] HTTP %d\n", status);
		return status == HTTP_CODE_OK && body.length() > 0;
	}

	// ArduinoJson 读取一个完整对象就停止，避免依赖下一个字段或特定城市名。
	bool objectAfter(JsonDocument &doc, const String &body, const char *marker)
	{
		doc.clear();
		int pos = body.indexOf(marker);
		if (pos < 0)
			return false;
		const char *json = body.c_str() + pos + strlen(marker);
		return !deserializeJson(doc, json) && doc.is<JsonObject>();
	}

	bool fetchWeather(String &city, WeatherData &out)
	{
		String stamp = String((unsigned long)time(nullptr));
		if (city.length() != 9)
		{
			String geo;
			if (!httpGet("http://wgeo.weather.com.cn/ip/?_=" + stamp, geo))
				return false;
			int id = geo.indexOf("id=");
			if (id < 0)
				return false;
			String code = geo.substring(id + 4, id + 13);
			if (code.length() != 9 || strspn(code.c_str(), "0123456789") != 9)
				return false;
			city = code;
		}
		String body;
		if (!httpGet("http://d1.weather.com.cn/weather_index/" + city + ".html?_=" + stamp, body))
			return false;
		JsonDocument doc;
		if (!objectAfter(doc, body, "dataSK =") || doc["temp"].isNull())
			return false;
		out.place = doc["cityname"].as<String>();
		out.sky = doc["weather"].as<String>();
		out.temp = doc["temp"].as<String>();
		out.hum = doc["SD"].as<String>();
		int aqi = doc["aqi"].as<int>();
		out.air = doc["aqi"].isNull() ? "--" : aqi > 300 ? "严重"
										   : aqi > 200	 ? "重度"
										   : aqi > 150	 ? "中度"
										   : aqi > 100	 ? "轻度"
										   : aqi > 50	 ? "良"
														 : "优";
		out.details[0] = "空气质量 " + out.air;
		out.details[1] = doc["WD"].as<String>() + " " + doc["WS"].as<String>();
		if (objectAfter(doc, body, "\"weatherinfo\":"))
			out.details[2] = "今日 " + doc["weather"].as<String>();
		if (objectAfter(doc, body, "\"f\":["))
		{
			out.details[3] = "最低温度 " + doc["fd"].as<String>() + "℃";
			out.details[4] = "最高温度 " + doc["fc"].as<String>() + "℃";
		}
		if (objectAfter(doc, body, "\"zs\":"))
		{
			const char *keys[] = {"lk", "cl", "uv", "ct", "gm", "ys", "pl", "co"};
			for (int i = 0; i < 8; ++i)
			{
				String key = keys[i];
				out.details[i + 5] = doc[key + "_name"].as<String>() + " " + doc[key + "_hint"].as<String>();
			}
		}
		if (objectAfter(doc, body, "alarmDZ ={\"w\":["))
		{
			out.warning = doc["w5"] | "";
			if (out.warning.length() && out.warning != "null")
				out.warning += "预警";
			else
				out.warning = "";
		}
		return true;
	}

	void weatherTask(void *)
	{
		String city = g_city_code;
		for (;;)
		{
			if (WiFi.status() != WL_CONNECTED)
			{
				vTaskDelay(pdMS_TO_TICKS(2000));
				continue;
			}
			WeatherData *next = new (std::nothrow) WeatherData;
			bool ok = next && fetchWeather(city, *next);
			if (ok)
			{
				WeatherData *old;
				if (xQueueReceive(results, &old, 0) == pdTRUE)
					delete old;
				ok = xQueueSend(results, &next, 0) == pdTRUE;
			}
			if (!ok)
			{
				delete next;
				// 失败通知不得覆盖尚未显示的有效天气。
				WeatherData *failed = nullptr;
				xQueueSend(results, &failed, 0);
			}
			Serial.printf("[Weather] %s, stack free min=%u\n", ok ? "updated" : "retry in 60s",
						  unsigned(uxTaskGetStackHighWaterMark(nullptr)));
			vTaskDelay(pdMS_TO_TICKS(ok && g_weather_time ? g_weather_time * 60000UL : 60000UL));
		}
	}
}

void MyWeb::startWeather()
{
	results = xQueueCreate(1, sizeof(WeatherData *));
	if (!results || xTaskCreate(weatherTask, "weather", 8192, nullptr, 1, nullptr) != pdPASS)
	{
		if (results)
			vQueueDelete(results);
		results = nullptr;
		Serial.println("[Weather] task allocation failed");
	}
}

void MyWeb::updateCityMsg()
{
	WeatherData *next;
	if (!results || xQueueReceive(results, &next, 0) != pdTRUE)
		return;
#if WS2812_ON
	myWs2812Class.showColor(next ? WS2812_COLOR_PURPLE : WS2812_COLOR_RED);
#endif
	if (!next)
		return;
	myLcdClass.showWeatherData(*next);
	delete next;
}
