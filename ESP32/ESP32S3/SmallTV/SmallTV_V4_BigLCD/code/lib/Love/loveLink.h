#pragma once
#include <Arduino.h>

enum Signal : uint8_t
{
	Hello,
	Alive,
	Read,
	Miss,
	Hug,
	Morning,
	Night,
	Water,
	Kiss,
	Rose,
	Ocean,
	Gold,
	SignalEnd
};

struct Packet
{
	Signal kind;
	uint32_t id;
};

void serviceLink();
void startLink(bool sideB);
bool linkReady();
bool sendSignal(Signal kind, uint32_t id);
bool receiveSignal(Packet &p);
