#ifndef __MY_WIFI_H__
#define __MY_WIFI_H__

#include <WiFi.h>
#include <WiFiUdp.h>

#include <Preferences.h>

#include "myConfig.h"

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
