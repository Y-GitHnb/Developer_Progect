#pragma once
#include <Arduino.h>
#include "pet.h"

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
	OffWork,
	Rose,
	Ocean,
	Gold,
	RpsRock,
	RpsScissors,
	RpsPaper,
	DiceRoll,
	PetFeed,
	PetPet,
	PetPlay,
	SignalEnd,
	PetSync=SignalEnd, PetVisit, PetAck, PetReturn, WireEnd
};

struct Packet
{
	Signal kind;
	uint32_t id;
	Pet::Record record;
};

bool sendPet(const Pet::Record &record, uint32_t action);
void serviceLink();
void startLink(bool sideB);
void selectLinkSide(bool sideB);
bool linkReady();
bool sendSignal(Signal kind, uint32_t id);
bool receiveSignal(Packet &p);
