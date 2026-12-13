#pragma once
#include <WebServer.h>
#include <DNSServer.h>

class MyWeb
{
public:
    void handleRoot();
    void handleRootPost();
    void initWebServer();
    void initDNS();
    void startWeather();
    void updateCityMsg();
};

extern MyWeb myWebClass;
extern WebServer server;
extern DNSServer dnsServer;
