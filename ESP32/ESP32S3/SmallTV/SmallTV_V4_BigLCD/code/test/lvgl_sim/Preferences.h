#pragma once
#include <Arduino.h>
#include <cstring>
struct Preferences {
    unsigned writes=0;
    bool isKey(const char*){return writes>0;}
    uint8_t data[28]{};
    size_t getBytesLength(const char*){return writes?sizeof(data):0;}
    size_t getBytes(const char*,void *out,size_t len){memcpy(out,data,len);return len;}
    uint8_t getUChar(const char*,uint8_t d){return d;}
    size_t putBytes(const char*,const void *src,size_t len){
        if(len!=sizeof(data))return 0;
        memcpy(data,src,len);++writes;return len;
    }
};
