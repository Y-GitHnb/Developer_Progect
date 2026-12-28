#pragma once
#include <stdint.h>

namespace Paint
{
	using Color = uint32_t; // RGB888
	enum Font { Small, Body, Label, Head, Reading, Ink, Lake, Moon, Orbit, Play, Large, Serif, Count };
	enum Align { Left, Center, Right };
	struct Resources {
		const uint8_t *fonts, *scenes, *symbols, *faces, *rain, *countdown, *gameBg, *home;
	};
	extern Resources data;
	bool loadResources(Resources &out);
	void begin(void *pixels, Resources assets);
	int pulse();
	void copyRegion(uint8_t *dst,int x,int y,int w,int h);
	void image(const uint8_t *src, int x=0, int y=0, int w=320, int h=240, int stride=320);
	void sprite(const uint8_t *src, int x, int y, int w, int h, int scaleW=0, int opacity=255);
	void bedOccupant(const uint8_t *poses,bool b,bool asleep,int light,bool blink=false);
	// RGB565 + alpha atlas. Composite articulated pet rows directly on the canvas.
	void runningCat(const uint8_t *src,int x,int floor,int facing,int phase,int speed,int crouch,int wag);
	void catFrame(const uint8_t *src,int cx,int floor,int w,int h,bool right,int wag,int tilt,bool walkingArt);
	void symbol(int index, int cx, int cy, int size=92, int opacity=255);
	void box(int x,int y,int w,int h,int radius,Color color,int alpha=255);
	void line(int x,int y,int x2,int y2,int thick,Color color,int alpha=255);
	void dot(int x,int y,int r,Color color,int alpha=255);
	void arc(int x,int y,int r,int start,int end,int width,Color color,int alpha=255);
	void fade(int y,int h,Color color,int from,int to,bool horizontal=false,int width=320);
	int width(const char *s,Font f,int space=0);
	int glyphWidth(const char *s,uint32_t bytes,Font f);
	void text(const char *s,int x,int cy,Font f,Color ink,Align align=Left,int space=0,int alpha=255);
	void fit(const char *s,int x,int cy,int maxWidth,Font f,Color ink,Align align=Left);
	void pager(int right,int cy,int selected,int count,Color ink,Color accent);
	void star(int x,int y,int r,Color color,int alpha);
}
