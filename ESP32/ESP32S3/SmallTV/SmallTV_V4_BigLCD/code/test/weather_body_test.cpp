#include "../src/Weather/body.h"
#include <cassert>

struct StreamMock
{
	virtual int read()=0;
	virtual int available()=0;
	virtual int peek()=0;
	virtual void flush()=0;
	virtual size_t write(uint8_t)=0;
	virtual size_t write(const uint8_t*,size_t)=0;
};
int main()
{
	char text[Weather::bodyLimit+2];
	memset(text,'!',sizeof(text));
	Weather::BodySink<StreamMock> sink(text);
	uint8_t chunk[1024];
	memset(chunk,'a',sizeof(chunk));
	assert(!sink.complete(-1,0));
	for(int i=0;i<64;i++)assert(sink.write(chunk,sizeof(chunk))==1024);
	assert(sink.complete(-1,65536) && sink.complete(65536,65536));
	assert(!sink.complete(65537,65536) && !sink.complete(-1,-1));
	assert(sink.write(1)==0 && !sink.complete(-1,65536));
	assert(strlen(text)==65536 && text[65537]=='!');
	Weather::BodySink<StreamMock> fail(nullptr);
	assert(!fail.write(1));
	Weather::BodySink<StreamMock> invalid(text);
	assert(!invalid.write(0) && !invalid.write(1));
	Weather::BodySink<StreamMock> shortBody(text);
	assert(shortBody.write('x')==1 && !shortBody.complete(2,1));
	assert(shortBody.complete(-1,1) && !strcmp(text,"x"));
}
