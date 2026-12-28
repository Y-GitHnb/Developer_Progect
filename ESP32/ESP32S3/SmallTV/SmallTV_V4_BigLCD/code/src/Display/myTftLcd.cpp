#include "myTftLcd.h"
#include "ui.h"
#include "paint.h"
#include "Clock/face.h"
#include <lvgl.h>
#include <TimeLib.h>
#include "device.h"
#include "Love/schedule.h"
#include "Board/diagnostics.h"
#include "Network/myWifi.h"
#include "Sensors/room.h"
#include <EEPROM.h>
#include <TFT_eSPI.h>

using namespace Desk;
extern const uint8_t bootPhoto[] asm("_binary_src_Display_assets_boot_bin_start");
MyTftLcd myLcdClass;
TFT_eSPI tft;
TFT_eSprite canvas(&tft);

void MyTftLcd::init(void)
{
	tft.init();

	tft.setRotation(lcdRotation);
	Paint::Resources assets{};
#if TV_DIAGNOSTICS
	const uint32_t start = millis();
#endif
	Diagnostics::event("assets_begin");
	const bool loaded=psramFound() && Paint::loadResources(assets);
	Diagnostics::event(loaded ? "assets_ready" : "assets_failed");
	if (!loaded || !Ui::begin())
	{
		TV_LOG("[LVGL] resource or display init failed, check assets and OPI PSRAM\n");
		tft.setTextColor(TFT_WHITE,TFT_BLACK);
		tft.drawString("Check OPI PSRAM",40,100,2);
		for (;;) delay(1000);
	}
	Paint::begin(canvas.getPointer(), assets);
	TV_LOG("[LVGL] init=%lums dma=0 spi=%d\n",millis()-start,SPI_FREQUENCY);
	EEPROM.begin(8);

	// 清屏，填充黑色背景
	tft.fillScreen(TFT_BLACK);
	Diagnostics::event("lcd_cleared");

}

void MyTftLcd::screenBackLight()
{
	Room::update();
	static int currentDuty = -1;
	static uint32_t lastStep = 0;
	int target = manualBrightness ? manualBrightness : Room::brightness();
	if (nightActive)
		target = max(6, min(target, int(nightBacklightMax)));
	if (currentDuty < 0)
	{
		currentDuty = target;
		ledcWrite(0, currentDuty);
		lastStep = millis();
		return;
	}
	if (currentDuty == target)
		return;
	const uint32_t nowMs = millis();
	if (nowMs - lastStep < 20)
		return;
	lastStep = nowMs;
	const int diff = target - currentDuty;
	const int step = max(1, min(4, abs(diff) / 6));
	currentDuty += diff > 0 ? step : -step;
	ledcWrite(0, currentDuty);
}

static void present()
{
	Ui::tick();
	lv_refr_now(lv_disp_get_default());
}

void MyTftLcd::connectWifi()
{
	Face::wifi(1);
	present();
}

void MyTftLcd::setupWifiShow(void)
{
	constexpr int slot = 3;
	const Theme saved = savedTheme(EEPROM.read(slot), EEPROM.read(2));
	bool selecting = false;
	theme = selectMode(saved, selecting);
	if (theme == NetworkSetup)
	{
		myWifiClass.config();
		Diagnostics::restart("restart_menu_return");
		return;
	}
	if (selecting && EEPROM.read(slot)!=persistedTheme(theme))
	{
		EEPROM.write(slot,persistedTheme(theme));
		EEPROM.commit();
	}
	if (bootImageSeconds > 0)
	{
		Paint::image(bootPhoto);
		Ui::invalidate();
		present();
		delay(bootImageSeconds * 1000UL);
	}
	myWifiClass.init();
	Ui::settle();
	drawWeatherFrame();
}

void MyTftLcd::setTheme(Desk::Theme t, bool persist)
{
	if (t == NetworkSetup)
		return;
	theme = t;
	constexpr int slot = 3;
	if (persist && EEPROM.read(slot) != persistedTheme(theme))
	{
		EEPROM.write(slot, persistedTheme(theme));
		EEPROM.commit();
	}
}

bool MyTftLcd::inNightWindow() const
{
	const time_t stamp=now();
	return stamp>=1704067200 && Schedule::night(hour(stamp));
}

void MyTftLcd::enterNightMode(bool redraw)
{
	if (nightActive)
		return;
	nightActive = true;
	if (redraw)
		drawNightFrame();
}

void MyTftLcd::exitNightMode(bool redraw)
{
	if (!nightActive)
		return;
	nightActive = false;
	if (redraw)
		drawWeatherFrame();
}
