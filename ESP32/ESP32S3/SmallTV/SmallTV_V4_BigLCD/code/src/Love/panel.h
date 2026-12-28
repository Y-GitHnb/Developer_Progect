#pragma once
#include <stdint.h>

namespace Cards
{
	enum Page { Clock, Countdown, Link, Home, Mail, Game, Days, Light, Dial, PageCount };
	enum Match { Lobby, Menu, Choosing, Invited, Waiting, Reveal };
	struct View
	{
		Page page=Clock;
		int status=0; // 0 offline, 1 subscribed, 2 peer present
		bool editing=false, popup=false;
		const char *title="", *value="", *hint="", *detail="", *peerValue="";
		const char *topLabel="", *bottomLabel="", *bottomValue="", *startText="", *endText="";
		int choice=0, sticker=-1, percent=0;
		uint32_t themeAccent=0;
		Match match=Lobby;
		bool dice=false;
		bool offWork=false, avatarFemale=false;
		bool timerTick=false; // Only the two values and progress may have changed.
		int editField=0; // 0=none, 1=offWorkTime, 2=avatar
		int mine=-1, theirs=-1, result=0;
	};
	// Text pointers live only for the duration of draw().
	void draw(const View &v);
	void animate(uint32_t ms);
	void leave();
}
