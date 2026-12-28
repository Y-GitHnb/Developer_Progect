#include "ui.h"
#include "myTftLcd.h"
#include "slide.h"
#include "device.h"
#include <TFT_eSPI.h>
#include <lvgl.h>
#include <esp_heap_caps.h>

namespace Ui
{
namespace
{
	// V4 ST7789 (no MISO): keep TFT_eSPI 2.5.43 on synchronous SPI.
	// Enabling its DMA driver has repeatedly left the physical panel frozen.
	constexpr int W=320, H=240, lines=24;
	constexpr size_t bytes=W*H*sizeof(uint16_t);
	static_assert(LV_COLOR_DEPTH==16 && LV_COLOR_16_SWAP==1, "SPI order RGB565 required");
	lv_disp_drv_t driver;
	lv_disp_draw_buf_t drawBuffer;
	lv_img_dsc_t images[2]{};
	lv_obj_t *previous, *current, *marker;
	uint16_t *oldPixels;
	int top, direction;
	uint32_t lastSlide, visibleUntil;
	bool held, lit, haveSlide;
#if TV_DIAGNOSTICS || !defined(ARDUINO_ARCH_ESP32)
	Stats stats{};
	uint32_t firstStrip;
	bool refreshing;
#endif

	void flush(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *pixels)
	{
		const int32_t w = lv_area_get_width(a);
		const int32_t h = lv_area_get_height(a);
#if TV_DIAGNOSTICS || !defined(ARDUINO_ARCH_ESP32)
		const bool last=lv_disp_flush_is_last(drv);
		if (!refreshing) firstStrip=millis();
		refreshing=!last;
		stats.pixels+=w*h;
#endif
		tft.startWrite();
		tft.pushImage(a->x1,a->y1,w,h,reinterpret_cast<uint16_t *>(pixels));
		tft.endWrite();
		lv_disp_flush_ready(drv);
#if TV_DIAGNOSTICS || !defined(ARDUINO_ARCH_ESP32)
		if (last)
		{
			++stats.refreshes;
			const uint32_t elapsed=millis()-firstStrip;
			if (elapsed>stats.longestMs) stats.longestMs=elapsed;
		}
#endif
	}

	lv_obj_t *page(int slot, const void *pixels)
	{
		lv_img_dsc_t &img=images[slot];
		img.header.cf=LV_IMG_CF_TRUE_COLOR;
		img.header.w=W;
		img.header.h=H;
		img.data_size=bytes;
		img.data=static_cast<const uint8_t *>(pixels);
		lv_obj_t *obj=lv_img_create(lv_scr_act());
		lv_img_set_src(obj, &img);
		lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
		return obj;
	}

	void place(void *, int32_t value)
	{
		top=value;
		lv_obj_set_y(previous, top - direction*H);
		lv_obj_set_y(current, top);
	}
}

bool sliding(){return top!=0;}
#if TV_DIAGNOSTICS || !defined(ARDUINO_ARCH_ESP32)
Stats takeStats()
{
	const Stats result=stats;
	stats={};
	return result;
}
#endif

bool begin()
{
	if (!psramFound() || !canvas.createSprite(W, H))
		return false;
	oldPixels=static_cast<uint16_t *>(ps_calloc(W*H,sizeof(uint16_t)));
	const size_t stripBytes=W*lines*sizeof(lv_color_t);
	auto *lineBuf=static_cast<lv_color_t *>(heap_caps_malloc(stripBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
	if (!oldPixels || !lineBuf)
	{
		if (oldPixels) heap_caps_free(oldPixels);
		if (lineBuf) heap_caps_free(lineBuf);
		return false;
	}
	tft.resetViewport();
	tft.setSwapBytes(false);
	canvas.setSwapBytes(false);
	lv_init();
	lv_disp_draw_buf_init(&drawBuffer, lineBuf, nullptr, W*lines);
	lv_disp_drv_init(&driver);
	driver.hor_res=W;
	driver.ver_res=H;
	driver.draw_buf=&drawBuffer;
	driver.flush_cb=flush;
	if (!lv_disp_drv_register(&driver))
		return false;
	auto *root=lv_scr_act();
	lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);
	lv_obj_set_style_bg_color(root, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
	previous=page(0,oldPixels);
	current=page(1,canvas.getPointer());
	marker=lv_obj_create(root);
	lv_obj_remove_style_all(marker);
	lv_obj_set_size(marker,42,4);
	lv_obj_align(marker,LV_ALIGN_BOTTOM_MID,0,-3);
	lv_obj_set_style_bg_color(marker,lv_color_hex(0xeaa650),0);
	lv_obj_set_style_bg_opa(marker,LV_OPA_COVER,0);
	lv_obj_set_style_radius(marker,2,0);
	lv_obj_add_flag(marker,LV_OBJ_FLAG_HIDDEN);
	settle();
	return true;
}

void settle()
{
	lv_anim_del(&top,place);
	direction=1;
	place(nullptr,0);
	haveSlide=false;
	invalidate();
}

void slide(int step)
{
	slide(step,millis());
}

void slide(int step,uint32_t eventAt)
{
	if (!step) return;
	// Measure detents at the input task, not when a busy SPI frame releases us.
	const uint32_t gap=eventAt-lastSlide;
	const int sign=step>0 ? 1 : -1;
	const bool burst=haveSlide && gap<=fastSlideMs && sign==direction;
	const bool fast=top!=0 || (haveSlide && gap<180);
	lastSlide=eventAt;
	if (step>=2 || step<=-2 || burst || millis()-eventAt>=fastSlideMs)
	{
		settle();
		direction=sign;
		haveSlide=true;
		return;
	}
	haveSlide=true;
	lv_anim_del(&top,place);
	Slide::snapshot(oldPixels,static_cast<const uint16_t *>(canvas.getPointer()),W,H,top);
	direction=sign;
	lv_anim_t motion;
	lv_anim_init(&motion);
	lv_anim_set_var(&motion,&top);
	lv_anim_set_exec_cb(&motion,place);
	// LVGL can flush before its next animation tick. Reveal the target now
	// so the first synchronous transfer never repeats the entire old page.
	lv_anim_set_values(&motion,direction*(fast ? H*3/4 : H*7/8),0);
	lv_anim_set_time(&motion,fast ? fastSlideMs : pageSlideMs);
	lv_anim_set_path_cb(&motion,lv_anim_path_ease_out);
	if (!lv_anim_start(&motion)) settle();
}

void invalidate(int x,int y,int w,int h)
{
	lv_area_t area;
	lv_area_set(&area,x,y+top,x+w-1,y+top+h-1);
	lv_obj_invalidate_area(lv_scr_act(), &area);
}

void press(bool down)
{
	held=down;
	if (down)
	{
		lit=true;
		visibleUntil=millis()+80;
		lv_obj_clear_flag(marker,LV_OBJ_FLAG_HIDDEN);
	}
}

void tick()
{
	if (lit && !held && int32_t(millis()-visibleUntil)>=0)
	{
		lv_obj_add_flag(marker,LV_OBJ_FLAG_HIDDEN);
		lit=false;
	}
	lv_timer_handler();
}
}
