#include "myWifi.h"
#include "myWeb.h"
#include "Board/diagnostics.h"
#include "Display/myTftLcd.h"
#include <Preferences.h>

MyWifi myWifiClass;
static const char AP_NAME[] = "桌面小电视";

const IPAddress portalIP(192, 168, 4, 1);

#if TV_DIAGNOSTICS
static void portalEvent(arduino_event_id_t id)
{
	switch (id)
	{
	case ARDUINO_EVENT_WIFI_AP_STACONNECTED: Diagnostics::event("client_join"); break;
	case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED: Diagnostics::event("client_ip"); break;
	case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED: Diagnostics::event("client_leave"); break;
	default: break;
	}
}
#endif

void MyWifi::config(void)
{
	myLcdClass.connectWifi();
	WiFi.hostname("Smart-ESP32");

	Diagnostics::event("ap_begin");
#if TV_DIAGNOSTICS
	static const auto observer = WiFi.onEvent(portalEvent);
	if (!observer) Diagnostics::event("observer_failed");
#endif
	if (!WiFi.mode(WIFI_AP)) Diagnostics::event("ap_mode_failed");
	if (!WiFi.softAPConfig(portalIP, portalIP, IPAddress(255, 255, 255, 0)))
		Diagnostics::event("ap_config_failed");

	const bool started = WiFi.softAP(AP_NAME);
	Diagnostics::event(started ? "ap_ready" : "ap_failed");

	myWebClass.initWebServer();
	myWebClass.initDNS();

	while (WiFi.status() != WL_CONNECTED)
	{
		server.handleClient();
		dnsServer.processNextRequest();
		delay(1);
	}
	dnsServer.stop();
	server.stop();
}

void MyWifi::init(void)
{
	Preferences wifiPreferences;
	wifiPreferences.begin("wifi", false);

	ssid = wifiPreferences.getString("ssid", "");
	password = wifiPreferences.getString("password", "");
	city = wifiPreferences.getString("citycode", "");
	wifiPreferences.end();

	// 首次使用保留自动配网。已保存的网络不可达时仍可使用桌面。
	if (ssid.isEmpty()) config();
}

// Only the services task calls these methods. No UI work or wait for DHCP.
void MyWifi::connectWifi()
{
	Diagnostics::event("station_begin");
	WiFi.mode(WIFI_STA);
	WiFi.begin(ssid.c_str(), password.c_str());
}

void MyWifi::wifiReconnection()
{
	static uint32_t lastAttempt=millis();
	static bool online=false;
	const uint32_t nowMs=millis();
	if (WiFi.status()==WL_CONNECTED)
	{
		if (!online)
		{
			online=true;
			Diagnostics::event("station_online");
			// TLS uses UTC. The display alone converts to local time.
			configTime(0,0,"ntp.aliyun.com","ntp.tencent.com","pool.ntp.org");
		}
		lastAttempt=nowMs;
		return;
	}
	if (online) Diagnostics::event("station_offline");
	online=false;
	if (nowMs-lastAttempt<30000) return;
	lastAttempt=nowMs;
	Diagnostics::event("reconnect");
	if (!WiFi.reconnect()) connectWifi();
}
