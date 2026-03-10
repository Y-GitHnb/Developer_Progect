#ifndef __MY_WEB_H_
#define __MY_WEB_H_

#include <WebServer.h>
#include <DNSServer.h>

#include "myConfig.h"
#include "myWifi.h"

class MyWeb
{
public:
	int g_weather_code; // 天气代码
	int g_warn_flag;	// 提醒标志

	MyWeb();

	void handleRoot(void);
	void handleRootPost(void);
	void initWebServer(void);
	void initDNS(void);

	static time_t getNtpTime(void);
	void sendNtpPacket(IPAddress &address);

	void getCityCode(void);
	void getCityWeater(void);
	void updateCityMsg(void);

private:
	// 暂时存储
	char g_sta_ssid[32];
	char g_sta_paw[64];
	char g_citycode[32];

#define NTP_PACKET_SIZE 48 // NTP时间在消息的前48字节中

	byte g_NTP_packet_buf[NTP_PACKET_SIZE]; // NTP时钟数据包

	bool g_get_city_weater_flag; // 获取天气标志
	bool g_get_city_code_flag;	 // 获取城市代码标志

protected:
};
extern MyWeb myWebClass;

extern WebServer server;
extern DNSServer dnsServer;

#endif
