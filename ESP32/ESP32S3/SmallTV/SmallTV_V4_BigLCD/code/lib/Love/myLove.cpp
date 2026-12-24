#include "myConfig.h"
#include "myRotary.h"
#include "myWs2812.h"
#include "myTftLcd.h"
#include "myLove.h"
#include "loveArt.h"
#include "loveConfig.h"
#include "loveLink.h"
#include <Preferences.h>
#include <SPI.h>
#include <TFT_eSPI.h>

extern TFT_eSPI tft;
#if WS2812_ON
extern CRGB leds[];
#endif

namespace
{
	Preferences prefs;

	enum Page
	{
		Clock,
		Days,  // 纪念日
		Mail,  // 心意卡片
		Lamps, // 互动灯光
		Link,  // 设备配对
		Light, // 背景亮度
		PageCount
	};
	Page page = Clock;

	using namespace LoveConfig;

	static_assert(sizeof(titles) / sizeof(*titles) == PageCount, "Page titles mismatch");
	static_assert(sizeof(names) / sizeof(*names) == SignalEnd && sizeof(colors) / sizeof(*colors) == SignalEnd, "Signal settings mismatch");
	bool sideB, editing, dirty = true, peer, wasReady, readWhileBusy;
	uint32_t position;
	int choice, brightness;
	uint32_t lastSeen, heartbeat, pending, sentAt, lastRx, effectAt, toastAt;
	Signal effect = Miss;
	Packet incoming{};
	const char *toast;
	bool unread() { return incoming.id != 0; }

	void notice(const char *s)
	{
		toast = s;
		toastAt = millis();
		dirty = true;
		Serial.printf("[TV] %s\n", s);
	}

	void glow(Signal s)
	{
		effect = s;
		effectAt = millis();
	}

	void network()
	{
		uint32_t ms = millis();
		serviceLink();
		bool up = linkReady();
		if (up != wasReady || (peer && ms - lastSeen > offlineMs))
		{
			peer = false;
			if (page != Clock)
				dirty = true;
		}
		if (up && (!wasReady || ms - heartbeat >= heartbeatMs))
		{
			sendSignal(Hello, 0);
			heartbeat = ms;
		}
		wasReady = up;
		Packet p;
		for (int i = 0; i < 12 && receiveSignal(p); ++i)
		{
			if (!up)
				continue;
			lastSeen = ms;
			if (!peer && page != Clock)
				dirty = true;
			peer = true;
			if (p.kind == Hello)
				sendSignal(Alive, 0);
			if (!p.id)
				continue;
			if (p.kind == Read && pending == p.id)
			{
				pending = 0;
				if (unread())
					readWhileBusy = true;
				else
				{
					notice(readNotice);
					glow(Read);
				}
			}
			if (p.kind >= Miss && p.id != lastRx && !unread())
			{
				lastRx = p.id;
				incoming = p;
				glow(p.kind);
				dirty = true;
				Serial.printf("[TV] received %s\n", names[p.kind]);
			}
		}
		if (pending && ms - sentAt > replyMs)
		{
			pending = 0;
			notice(noReply);
		}
	}

	void transmit(Signal s)
	{
		uint32_t id = esp_random() | 1;
		if (!sendSignal(s, id))
			return notice(offlineText);
		pending = id;
		sentAt = millis();
		glow(s);
		notice(sentText);
	}

	void selectPage(Page p)
	{
		page = p;
		choice = 0;
		editing = false;
		toast = nullptr;
		dirty = true;
	}

	void turn(int step)
	{
		if (unread())
			return;
		if (!editing)
		{
			selectPage(Page(rotaryIndex(page, step, PageCount)));
			return;
		}
		int count = page == Mail ? 6 : page == Lamps ? 3
								   : page == Link	 ? 2
													 : 6;
		choice = rotaryIndex(choice, step, count);
		dirty = true;
	}

	void click()
	{
		myConfigClass.beep();
		if (unread())
		{
			bool ok = sendSignal(Read, incoming.id);
			incoming = {};
			glow(Read);
			bool both = readWhileBusy;
			readWhileBusy = false;
			return notice(!ok ? failText : both ? bothText
												: replyText);
		}
		if (toast)
		{
			toast = nullptr;
			dirty = true;
			return;
		}
		if (page == Clock || page == Days)
			return selectPage(page == Clock ? Days : Clock);
		dirty = true;
		if (!editing)
		{
			editing = true;
			choice = page == Link ? int(sideB) : page == Light ? brightness
															   : 0;
			return;
		}
		editing = false;
		if (page == Mail || page == Lamps)
			transmit(Signal((page == Mail ? Miss : Rose) + choice));
		if (page == Link && choice != sideB)
		{
			if (prefs.putBool("side", choice))
				ESP.restart();
			else
				notice(saveError);
		}
		if (page == Light)
		{
			brightness = choice;
			prefs.putUChar("level", brightness);
			g_auto_bright = !brightness;
			myLcdClass.manualBrightness = brightness * 51;
		}
	}

	void controls()
	{
		const uint32_t pos = myRotaryClass.position();
		const int32_t delta = rotaryDelta(pos, position);
		position = pos;
		// 只在出现异常长的轮询间隔时输出，避免连续串口日志干扰旋钮。
		static uint32_t lastPoll, lastReport;
		const uint32_t poll = millis();
		if (lastPoll && poll - lastPoll >= 100 && poll - lastReport >= 1000)
		{
			Serial.printf("[UI] gap=%u ms, steps=%d, freeHeap=%u\n",
						  unsigned(poll - lastPoll), int(delta), unsigned(ESP.getFreeHeap()));
			lastReport = poll;
		}
		lastPoll = poll;
		static bool raw, down, held, waiting;
		static uint32_t changed, pressed, released, atPress;
		if (unread())
			waiting = false;
		uint32_t ms = millis();
		if (delta)
		{
			// 单击后立即转动时，先进入选项，再把档位应用到选项。
			if (waiting && !down)
			{
				waiting = false;
				click();
			}
			turn(delta);
		}
		bool sample = myRotaryClass.isPressed();
		if (sample != raw)
		{
			raw = sample;
			changed = ms;
		}
		if (raw != down && ms - changed >= debounceMs)
		{
			down = raw;
			if (down)
			{
				pressed = ms;
				held = false;
				atPress = incoming.id;
			}
			else if (!held)
			{
				if (unread())
				{
					if (atPress == incoming.id)
						click();
				}
				else if (waiting)
				{
					waiting = false;
					transmit(Miss);
				}
				else
				{
					released = ms;
					waiting = true;
				}
			}
		}
		if (down && !held && ms - pressed >= holdMs)
		{
			held = true;
			waiting = false;
			if (!unread())
			{
				if (editing)
					selectPage(page);
				else
				{
					selectPage(Mail);
					editing = true;
				}
			}
		}
		if (waiting && !down && ms - released >= doubleMs)
		{
			waiting = false;
			click();
		}
	}

	void label(const String &text, int y, uint16_t color)
	{
		tft.setTextColor(color, bg);
		tft.drawString(text, 120, y);
	}

	String daysTogether()
	{
		tmElements_t start{};
		start.Year = CalendarYrToTm(firstYear);
		start.Month = firstMonth;
		start.Day = firstDay;
		time_t epoch = makeTime(start);
		time_t current = now();
		if (current < epoch)
			return syncText;
		return String((current - epoch) / 86400 + 1) + dayUnit;
	}

	void draw()
	{
		static bool cardFontLoaded;
		if (page == Clock && !unread() && !toast)
		{
			if (cardFontLoaded)
				tft.unloadFont();
			cardFontLoaded = false;
			myLcdClass.restoreWeather();
			return;
		}
		tft.resetViewport();
		tft.fillScreen(bg);
		tft.setViewport(40, 0, 240, 240);
		if (!cardFontLoaded)
			tft.loadFont(myLcdClass.chineseFont());
		cardFontLoaded = true;
		tft.setTextDatum(MC_DATUM);
		tft.drawRoundRect(8, 8, 224, 224, 20, borderColor);
		tft.fillCircle(28, 29, 4, peer ? onlineColor : linkReady() ? waitingColor
																   : muted);
		label(unread() ? inboxText : toast ? postText
										   : titles[page],
			  29, muted);
		String value, hint = chooseText;
		if (unread())
		{
			value = names[incoming.kind];
			hint = replyHint;
		}
		else if (toast)
		{
			value = toast;
			hint = closeHint;
		}
		else
		{
			switch (page)
			{
			case Days:
				value = daysTogether();
				hint = clockHint;
				break;
			case Mail:
				value = names[Miss + choice];
				break;
			case Lamps:
				value = names[Rose + choice];
				break;
			case Link:
				value = (editing ? choice : sideB) ? deviceB : deviceA;
				hint = peer ? onlineText : linkReady() ? waitingText
													   : offlineText;
				break;
			case Light:
			{
				int level = editing ? choice : brightness;
				value = level ? String(level * 20) + "%" : autoText;
				break;
			}
			default:
				break;
			}
			if (editing)
				hint = page == Link ? restartHint : page == Light ? saveHint
																  : sendHint;
		}
		label(value, 157, textColor);
		label(hint, 190, hintColor);
		tft.setTextDatum(TL_DATUM);
		for (int i = 1; i < PageCount; ++i)
			tft.fillCircle(90 + 10 * i, 216, i == page ? 3 : 2, i == page ? dotColor : muted);
	}

	// 图案和灯效分开选择，避免上一条消息的余光改变当前页面。
	const uint16_t *illustration()
	{
		static const uint16_t *const pictures[] = {
			nullptr, nullptr, LoveArt::done, LoveArt::miss, LoveArt::hug,
			LoveArt::morning, LoveArt::night, LoveArt::water, LoveArt::kiss,
			LoveArt::rose, LoveArt::ocean, LoveArt::honey};
		static_assert(sizeof(pictures) / sizeof(*pictures) == SignalEnd, "Signal art mismatch");
		if (unread())
			return pictures[incoming.kind];
		if (toast)
		{
			if (toast == sentText)
				return pictures[effect];
			if (toast == readNotice || toast == bothText || toast == replyText)
				return LoveArt::done;
			return LoveArt::fail;
		}
		switch (page)
		{
		case Mail:
			return editing ? pictures[Miss + choice] : LoveArt::letter;
		case Lamps:
			return editing ? pictures[Rose + choice] : LoveArt::lamps;
		case Link:
			return LoveArt::pair;
		case Light:
			return LoveArt::bright;
		default:
			return nullptr; // 纪念日保留原来的跳动爱心
		}
	}

	void paintCard(TFT_eSprite &art, const uint16_t *data, uint32_t ms, float wave)
	{
		int top = 3 + int(wave * 5);
		for (int y = 0; y < 80; ++y)
		{
			int x = 28 + *data++;
			int count = *data++;
			for (int i = 0; i < count; ++i)
			{
				uint16_t pixel = *data++;
				if (pixel != 0x0864)
					art.drawPixel(x + i, y + top, pixel);
			}
		}
		if (!unread() && !toast && page == Link)
		{
			uint16_t status = peer ? onlineColor : linkReady() ? waitingColor
															   : muted;
			for (int i = 0; i < 3; ++i)
				art.fillCircle(78 + 8 * i, top + 44, peer && (ms / 220) % 3 == i ? 3 : 2, status);
		}
		else if (!unread() && !toast && page == Light)
		{
			int level = editing ? choice : brightness;
			int lit = level ? level : constrain((int(ledcRead(0)) + 50) / 51, 1, 5);
			for (int i = 0; i < 5; ++i)
				art.fillRoundRect(53 + i * 14, top + 71, 10, 4, 2, i < lit ? waitingColor : borderColor);
		}
		else
		{
			for (int i = 0; i < 4; ++i)
			{
				int x = i < 2 ? 16 + i * 5 : 154 - (i - 2) * 5;
				int y = (i % 2 ? 63 : 23) + int(4 * sinf(ms * 0.003f + i));
				int r = 1 + int(2.5f * (i % 2 ? wave : 1 - wave));
				art.drawFastHLine(x - r, y, 2 * r + 1, muted);
				art.drawFastVLine(x, y - r, 2 * r + 1, muted);
			}
		}
	}

	void animate(bool card, bool refresh)
	{
		static uint32_t frame;
		uint32_t ms = millis();
		if (!refresh && ms - frame < 60)
			return;
		frame = ms;
		bool active = unread() || (effectAt && ms - effectAt < glowMs);
		Signal s = unread() ? incoming.kind : editing && page == Lamps ? Signal(Rose + choice)
										  : editing && page == Mail	   ? Signal(Miss + choice)
										  : active					   ? effect
																	   : Miss;
		float wave = (1 + sinf(ms * 0.005f)) / 2;
		uint32_t rgb = colors[s];
#if WS2812_ON
		CRGB c(rgb);
		c.nscale8(active || (editing && page == Lamps) ? (12 + wave * 145) * (ledcRead(0) < 65 ? 0.2f : 1.f) : 0);
		if (leds[0] != c)
		{
			leds[0] = c;
			FastLED.show();
		}
#endif
		if (!card)
			return;
		static TFT_eSprite art(&tft);
		if (!art.created() && !art.createSprite(172, 91))
			return;
		art.fillSprite(bg);
		const uint16_t *picture = illustration();
		if (picture)
		{
			paintCard(art, picture, ms, wave);
			art.pushSprite(34, 45);
			return;
		}
		uint32_t heart = colors[Miss];
		uint16_t ink = tft.color565(heart >> 16, heart >> 8, heart);
		int r = 16 + wave * 4;
		for (int i = 0; i < 12; ++i)
		{
			float a = ms * 0.001f + i * PI / 6;
			art.fillCircle(86 + 73 * cosf(a), 45 + 34 * sinf(a), i % 3 ? 1 : 2, i % 2 ? muted : ink);
		}
		art.fillCircle(86 - r + 1, 38, r, ink);
		art.fillCircle(86 + r - 1, 38, r, ink);
		art.fillTriangle(88 - 2 * r, 45, 84 + 2 * r, 45, 86, 42 + 2 * r, ink);
		art.fillCircle(86 - r - 4, 31, 4, textColor);
		art.pushSprite(34, 45);
	}
}

void MyLove::init()
{
	prefs.begin("love", false);
	sideB = prefs.getBool("side", false);
	brightness = prefs.getUChar("level", 0);
	g_auto_bright = !brightness;
	myLcdClass.manualBrightness = brightness * 51;
	position = myRotaryClass.position();
	startLink(sideB);
	dirty = false;
}

bool MyLove::update()
{
	network();
	controls();
	if (toast && millis() - toastAt > LoveConfig::toastMs)
	{
		toast = nullptr;
		dirty = true;
	}
	static uint32_t shownDay;
	if (page == Days && shownDay != now() / 86400)
	{
		shownDay = now() / 86400;
		dirty = true;
	}
	bool card = page != Clock || unread() || toast;
	bool refresh = dirty;
	if (dirty)
	{
		draw();
		dirty = false;
	}
	animate(card, refresh);
	return card;
}
