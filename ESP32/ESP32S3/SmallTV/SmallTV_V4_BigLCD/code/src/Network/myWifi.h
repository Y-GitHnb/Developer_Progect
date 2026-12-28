#pragma once
#include <Arduino.h>
#include <WiFi.h>

class MyWifi
{
public:
	void config();
	void init();
	void connectWifi();
	void wifiReconnection();
	const String &cityCode() const { return city; }
private:
	String ssid, password, city;
};
extern MyWifi myWifiClass;
extern const IPAddress portalIP;
