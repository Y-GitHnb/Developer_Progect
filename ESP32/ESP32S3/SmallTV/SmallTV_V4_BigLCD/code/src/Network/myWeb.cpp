#include "myWeb.h"
#include "Board/diagnostics.h"
#include "myWifi.h"
#include <Preferences.h>

MyWeb myWebClass;

WebServer server(80); // 创建 WebServer
DNSServer dnsServer;  // 创建 DnsServer

// 配网页面代码
extern const char g_page_html[] asm("_binary_src_Network_portal_html_start");

void MyWeb::handleRoot(void)
{
	Diagnostics::event("portal_request");
	// 发送HTTP响应：状态码200, MIME类型为text/html, 响应体为page_html内容
	server.send_P(200, "text/html; charset=utf-8", g_page_html);
}

void MyWeb::handleRootPost(void)
{
	Diagnostics::event("portal_post");
	const String ssid = server.arg("ssid");
	const String password = server.arg("password");
	const String city = server.arg("citycode");
	if (ssid.isEmpty() || ssid.length() > 32 || !server.hasArg("password") ||
		password.length() > 64 || (!city.isEmpty() && (city.length() != 9 || strspn(city.c_str(), "0123456789") != 9)))
	{
		server.send(400, "text/plain; charset=utf-8", "请返回检查网络名称、密码和城市代码。");
		return;
	}

	Preferences wifiPreferences;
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
	Diagnostics::event("portal_saved");
	server.send(200, "text/html; charset=utf-8", R"HTML(
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>网络设置已保存</title>
<body style="background:#d9d5ff;color:#282640;text-align:center;font:16px/1.7 system-ui;padding:14vh 16px">
<main style="max-width:360px;margin:auto;background:#fffdf8;padding:32px 18px;border:2px solid;border-radius:24px;box-shadow:5px 6px">
<div style="font-size:44px;color:#ea7254">♥</div><h2>网络设置已保存</h2>
小电视正在重启，请看屏幕确认连接结果。<br>手机现在可以切回原来的网络。</main>)HTML");
	delay(2000);

	Diagnostics::restart("restart_saved");
}

void MyWeb::initWebServer(void)
{
	server.on("/", HTTP_GET, [this]() { handleRoot(); });
	server.onNotFound([this]() { handleRoot(); });
	server.on("/", HTTP_POST, [this]() { handleRootPost(); });
	server.begin();
}

void MyWeb::initDNS()
{
	if (!dnsServer.start(53, "*", portalIP))
		Diagnostics::event("dns_failed");
}
