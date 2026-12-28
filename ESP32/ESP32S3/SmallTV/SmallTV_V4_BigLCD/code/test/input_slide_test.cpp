#include "../src/Encoder/input.h"
#include "../src/Display/slide.h"
#include <cassert>
#include <vector>
using namespace Input;

struct Trace
{
	Gestures keys{0};
	std::vector<Kind> actions;
	int32_t turns = 0;
	void poll(uint32_t t, bool pressed, uint32_t position=0)
	{
		keys.sample(t,position,pressed,15,235,1200,[this](Kind k,int32_t delta){
			actions.push_back(k);
			turns+=delta;
		});
	}
	void click(uint32_t t)
	{
		poll(t,true);
		poll(t+16,true);
		poll(t+30,false);
		poll(t+46,false);
	}
	void expect(std::initializer_list<Kind> list) { assert(actions==std::vector<Kind>(list)); }
};

int main()
{
	Trace single;
	single.poll(1,true);
	single.poll(5,false);
	single.click(30);
	single.poll(310,false);
	single.expect({Down,Up,Tap});
	single.poll(311,false);
	single.expect({Down,Up,Tap,Confirm});

	Trace twice;
	twice.click(0);
	twice.click(276); // 230 ms after release, debounce straddles the limit
	twice.poll(800,false);
	twice.expect({Down,Up,Tap,Down,Up,DoubleTap});

	Trace hold;
	hold.poll(0,true);
	hold.poll(16,true);
	hold.poll(1216,true);
	hold.poll(1600,true);
	hold.poll(1650,false);
	hold.poll(1666,false);
	hold.expect({Down,Hold,Up});

	Trace turn;
	turn.poll(0,true);
	turn.poll(16,true);
	turn.poll(30,false,1);
	turn.poll(40,false,2);
	turn.poll(46,false,3);
	turn.expect({Down,Up,Tap,Confirm,Turn});
	assert(turn.turns==3);
	turn.poll(60,false,UINT32_MAX);
	assert(turn.turns==-1);

	Trace wrap;
	wrap.click(UINT32_MAX-20);
	wrap.poll(280,false);
	wrap.expect({Down,Up,Tap,Confirm});

	// Verify every intermediate Y and both directions, including full overlap.
	constexpr int h=240,w=9;
	uint16_t old[h*w], page[h*w];
	for (int y=-h; y<=h; ++y)
	{
		for (int p=0; p<h*w; ++p)
		{
			old[p]=p;
			page[p]=p+h*w;
		}
		Slide::snapshot(old,page,w,h,y);
		for (int p=0; p<h*w; ++p)
		{
			int src=p-y*w;
			int expected=src<0 ? src+h*w : src>=h*w ? src-h*w : src+h*w;
			assert(old[p]==expected);
		}
	}
}
