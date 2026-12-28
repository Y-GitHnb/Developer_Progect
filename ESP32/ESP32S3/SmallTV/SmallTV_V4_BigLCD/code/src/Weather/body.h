#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace Weather
{
constexpr size_t bodyLimit=64*1024;

// HTTPClient calls write() again after a short write. Keep failures sticky
// so a truncated JSON prefix can never be reported as a complete document.
template<class Base>
class BodySink final : public Base
{
	char *body;
	size_t used=0;
	bool failed=false;
public:
	// dest must hold bodyLimit bytes plus a terminator.
	explicit BodySink(char *dest):body(dest){}
	int available() override {return 0;}
	int read() override {return -1;}
	int peek() override {return -1;}
	void flush() override {}
	size_t write(uint8_t b) override {return write(&b,1);}
	size_t write(const uint8_t *data,size_t len) override
	{
		if(failed || !body || !data || len>bodyLimit-used || memchr(data,0,len))
		{
			failed=true;
			return 0;
		}
		memcpy(body+used,data,len);
		used+=len;
		body[used]=0;
		return len;
	}
	bool complete(int expected,int received) const
	{
		return !failed && received>0 && size_t(received)==used &&
			   (expected==-1 || expected==received);
	}
};
}
