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
};

extern MyWeb myWebClass;
extern WebServer server;
extern DNSServer dnsServer;
