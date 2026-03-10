#ifndef __MY_WIFI_H__
#define __MY_WIFI_H__

#include <WiFi.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>

#include <Preferences.h>

#include "myWs2812.h"
#include "myConfig.h"
#include "myTftLcd.h"
#include "myWeb.h"

class MyWifi
{
public:
	MyWifi(const char *name);

	void config(void);
	void init(void);

	void connectWifi(void);
	void wifiReconnection(void);

private:
	const char *AP_NAME;
	bool g_setwifi_flag; // WIFI连接成功
};
extern MyWifi myWifiClass;

extern Preferences wifiPreferences;
extern WiFiUDP wifiUdp;

#endif
