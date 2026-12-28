#pragma once
#include "../../config/device.h"

namespace Schedule {
// A and B are stable identities even if someone overrides the countdown portrait.
inline bool female(bool sideB){return sideB;}
inline const char *avatarKey(bool sideB){return sideB?"avatarB":"avatarA";}

enum class Activity : uint8_t { Work, Phone, Sleep };

inline bool night(int hour){
    if(!nightModeEnabled)return false;
    return nightStartHour>nightEndHour ? hour>=nightStartHour || hour<nightEndHour
                                       : hour>=nightStartHour && hour<nightEndHour;
}
inline bool weekend(int dayOfWeek){return dayOfWeek==1 || dayOfWeek==7;}
inline Activity activity(int dayOfWeek,bool holidayToday,int hour,int minute,int end){
    if(night(hour))return Activity::Sleep;
    const int nowMin=hour*60+minute;
    return dayOfWeek>=2 && dayOfWeek<=6 && !holidayToday &&
        nowMin>=workStartHour*60+workStartMinute && nowMin<end ? Activity::Work : Activity::Phone;
}

// Hello/Alive byte 1 used to be zero. A missing/invalid slot falls back to
// the local end of day, including while the first peer heartbeat is pending.
inline uint32_t encodeEnd(uint16_t end){return uint32_t(end/15)<<8;}
inline uint16_t decodeEnd(uint32_t payload){
    const unsigned slot=(payload>>8)&0xffu;
    return slot>=40 && slot<=95 ? slot*15 : 0;
}

struct Holiday { uint16_t y; uint8_t m, d; const char *name; };
constexpr Holiday kHolidays[] = {
	{2026, 1, 1, "元旦"}, {2026, 2, 17, "春节"}, {2026, 4, 5, "清明"},
	{2026, 5, 1, "劳动节"}, {2026, 6, 19, "端午"}, {2026, 9, 25, "中秋"}, {2026, 10, 1, "国庆"},
	{2027, 1, 1, "元旦"}, {2027, 2, 6, "春节"}, {2027, 4, 5, "清明"},
	{2027, 5, 1, "劳动节"}, {2027, 6, 9, "端午"}, {2027, 9, 15, "中秋"}, {2027, 10, 1, "国庆"},
	{2028, 1, 1, "元旦"}, {2028, 1, 26, "春节"}, {2028, 4, 4, "清明"},
	{2028, 5, 1, "劳动节"}, {2028, 5, 28, "端午"}, {2028, 10, 1, "国庆"}, {2028, 10, 3, "中秋"},
};

inline bool holiday(int year,int month,int day){
    for(const auto &h:kHolidays)if(h.y==year && h.m==month && h.d==day)return true;
    return false;
}
}
