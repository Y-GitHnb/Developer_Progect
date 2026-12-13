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
	void config(void);
	void init(void);

	void connectWifi(void);
	void wifiReconnection(void);

};
extern MyWifi myWifiClass;

extern Preferences wifiPreferences;
extern WiFiUDP wifiUdp;

#endif
