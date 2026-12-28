#include "Board/diagnostics.h"
#include "weather.h"
#include "body.h"
#include "Network/myWifi.h"
#include "Display/myTftLcd.h"
#include "Board/board.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <new>
#include <memory>

// 网络任务不访问 TFT、TimeLib 或灯带。队列只传指针，不能按字节复制 String。
namespace
{
	QueueHandle_t results;

	bool httpGet(const String &url, char *body)
	{
		HTTPClient http;
		http.setConnectTimeout(4000);
		http.setTimeout(4500);
		http.setReuse(false);
		if (!http.begin(url))
			return false;
		http.setUserAgent("Mozilla/5.0 (iPhone; CPU iPhone OS 11_0 like Mac OS X) AppleWebKit/604.1.38 (KHTML, like Gecko) Version/11.0 Mobile/15A372 Safari/604.1");
		http.addHeader("Referer", "http://www.weather.com.cn/");
		int status = http.GET();
		const int expected=http.getSize();
		bool ok=false;
		if (status==HTTP_CODE_OK && (expected==-1 ||
			(expected>0 && size_t(expected)<=Weather::bodyLimit)))
		{
			Weather::BodySink<Stream> sink(body);
			ok=sink.complete(expected,http.writeToStream(&sink));
		}
		http.end();
		if (status != HTTP_CODE_OK)
			TV_LOG("[Weather] HTTP %d\n", status);
		else if(!ok)
			TV_LOG("[Weather] incomplete or oversized response (size=%d)\n",expected);
		return ok;
	}

	// ArduinoJson 读取一个完整对象就停止，避免依赖下一个字段或特定城市名。
	bool objectAfter(JsonDocument &doc, const char *body, const char *marker)
	{
		doc.clear();
		const char *pos = strstr(body,marker);
		if (!pos)
			return false;
		const char *json = pos + strlen(marker);
		return !deserializeJson(doc, json) && doc.is<JsonObject>();
	}

	bool fetchWeather(String &city, WeatherData &out)
	{
		// Reuse the same bounded external buffer for both requests.
		std::unique_ptr<char,decltype(&free)> storage(
			static_cast<char *>(ps_malloc(Weather::bodyLimit+1)),&free);
		if (!storage) return false;
		char *body=storage.get();
		String stamp = String((unsigned long)time(nullptr));
		if (city.length() != 9)
		{
			if (!httpGet("http://wgeo.weather.com.cn/ip/?_=" + stamp, body))
				return false;
			const char *id=strstr(body,"id=");
			if (!id || strlen(id)<13 || strspn(id+4,"0123456789")!=9)
				return false;
			char code[10]={};
			memcpy(code,id+4,9);
			city=code;
			if (city.length()!=9) return false;
		}
		if (!httpGet("http://d1.weather.com.cn/weather_index/" + city + ".html?_=" + stamp, body))
			return false;
		JsonDocument doc;
		if (!objectAfter(doc, body, "dataSK =") || doc["temp"].isNull())
			return false;
		out.outside = int8_t(constrain(doc["temp"].as<int>(), -50, 60));
		out.place = doc["cityname"].as<String>();
		out.sky = doc["weather"].as<String>();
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
		String city = myWifiClass.cityCode();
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
			TV_LOG("[Weather] %s, stack free min=%u\n", ok ? "updated" : "retry in 60s",
						  unsigned(uxTaskGetStackHighWaterMark(nullptr)));
			vTaskDelay(pdMS_TO_TICKS(ok && weatherMinutes ? weatherMinutes * 60000UL : 60000UL));
		}
	}
}

void Weather::begin()
{
	results = xQueueCreate(1, sizeof(WeatherData *));
	if (!results || xTaskCreatePinnedToCore(weatherTask, "weather", 8192, nullptr, 1, nullptr, 0) != pdPASS)
	{
		if (results)
			vQueueDelete(results);
		results = nullptr;
		TV_LOG("[Weather] task allocation failed\n");
	}
}

static WeatherBrief cachedBrief;

const WeatherBrief &Weather::brief()
{
	return cachedBrief;
}

static uint8_t classifySky(const String &sky)
{
	if (sky.indexOf("雪") >= 0) return 4;
	if (sky.indexOf("雨") >= 0 || sky.indexOf("雷") >= 0) return 3;
	if (sky.indexOf("云") >= 0 || sky.indexOf("阴") >= 0 || sky.indexOf("雾") >= 0 || sky.indexOf("霾") >= 0) return 2;
	return 1;
}

void Weather::update(bool clockVisible)
{
	WeatherData *next;
	if (!results || xQueueReceive(results, &next, 0) != pdTRUE)
		return;
	if(clockVisible) Board::showColor(next ? 0x800080 : 0xff0000);
	if (!next)
		return;
	cachedBrief.valid = true;
	cachedBrief.kind = classifySky(next->sky);
	cachedBrief.temp = next->outside;
	snprintf(cachedBrief.sky, sizeof(cachedBrief.sky), "%s", next->sky.c_str());
	myLcdClass.showWeatherData(*next, clockVisible);
	delete next;
}
