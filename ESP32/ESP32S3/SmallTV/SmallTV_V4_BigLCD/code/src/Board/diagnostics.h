#pragma once
#include "device.h"
#include <Arduino.h>

// Only pass diagnostic values here. Hardware calls must run in both builds.
#if TV_DIAGNOSTICS
#define TV_LOG(...) Serial.printf(__VA_ARGS__)
#else
#define TV_LOG(...) ((void)0)
#endif

namespace Diagnostics
{
#if TV_DIAGNOSTICS
inline void event(const char *name)
{
	TV_LOG("[V4] ms=%lu event=%s\n", millis(), name);
}
#else
inline void event(const char *) {}
#endif

#ifdef ARDUINO_ARCH_ESP32
inline void restart(const char *reason)
{
	event(reason);
#if TV_DIAGNOSTICS
	Serial.flush();
#endif
	ESP.restart();
}

#if TV_DIAGNOSTICS
void boot();
#endif
#endif
}

