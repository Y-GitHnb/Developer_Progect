#include "Board/board.h"
#include "Clock/face.h"
#include "Encoder/input.h"
#include "Display/ui.h"
#include "Display/myTftLcd.h"
#include <TimeLib.h>
#include "myLove.h"
#include "notice.h"
#include "Sensors/room.h"
#include "Weather/weather.h"
#include "arcade.h"
#include "home.h"
#include "companion.h"
#include "loveConfig.h"
#include "loveLink.h"
#include <Preferences.h>


namespace
{
	Preferences prefs;

	using namespace Cards;
	Page page = Clock;

	using namespace LoveConfig;

	static_assert(sizeof(titles) / sizeof(*titles) == PageCount, "Page titles mismatch");
	static_assert(sizeof(names) / sizeof(*names) == SignalEnd && sizeof(colors) / sizeof(*colors) == SignalEnd, "Signal settings mismatch");
	bool sideB, editing, dirty = true, peer, wasReady, readWhileBusy;
	int slideStep;
	int choice, brightness;
	constexpr uint16_t kOffWorkMinFloor = 10 * 60;
	constexpr uint16_t kOffWorkSlotStep = 15;
	constexpr int kOffWorkSlotCount = (23 * 60 + 45 - kOffWorkMinFloor) / kOffWorkSlotStep + 1;
	uint16_t offWorkMin = defaultOffWorkHour * 60 + defaultOffWorkMinute;
	bool avatarFemale = false;
	uint8_t cdEditStep = 0; // 0=浏览, 1=设置下班时间, 2=选择男女形象
	uint16_t editOffWorkMin = defaultOffWorkHour * 60 + defaultOffWorkMinute;
	bool editAvatarFemale = false;
	uint32_t lastSeen, heartbeat, pending, sentAt, lastRx, effectAt, toastAt, lastActivityAt;
	Signal effect = Miss;
	Packet incoming{};
	const char *toast;
	Notice toastSource(Link), pendingSource(Mail);
	bool unread() { return incoming.id != 0; }

	enum class GameMode : uint8_t
	{
		None,
		Rps,
		Dice
	};
	GameMode gameMode = GameMode::None;
	int myMove = -1, peerMove = -1;
	bool gameResult = false, gameHub = false;
	uint16_t breakBest = 0, dodgeBest = 0;
	uint32_t gameAt = 0, resultAt = 0, lastGameRx = 0;

	uint8_t peerWeatherKind = 0;
	int8_t peerWeatherTemp = 0;
	uint16_t peerOffWorkMin=0;

	void loadAvatar()
	{
		// Old "avatar" was shared across identities. Leave it intact and
		// keep explicit countdown choices separate from the room characters.
		avatarFemale=prefs.getBool(Schedule::avatarKey(sideB),Schedule::female(sideB));
	}
	uint32_t homeLampRgb=0xffc864;
	uint16_t storedBreak,storedDodge;
	uint32_t bestAt;
	bool bestPending;

	void saveBest(bool force)
	{
		uint16_t next;
		if(Arcade::consumeNewBest(next)){
			if(Arcade::current()==Arcade::Breakout)breakBest=next;
			if(Arcade::current()==Arcade::Dodge)dodgeBest=next;
			if(!bestPending)bestAt=millis();
			bestPending=true;
		}
		if(!bestPending || (!force && millis()-bestAt<30000))return;
		if(breakBest!=storedBreak && prefs.putUShort("brkbest",breakBest))storedBreak=breakBest;
		if(dodgeBest!=storedDodge && prefs.putUShort("ddgbest",dodgeBest))storedDodge=dodgeBest;
		bestPending=breakBest!=storedBreak || dodgeBest!=storedDodge;
		bestAt=millis();
	}

	bool isGameSignal(Signal s) { return s >= RpsRock && s <= DiceRoll; }
	bool isPetSignal(Signal s) { return s >= PetFeed && s <= PetPlay; }

	uint32_t weatherPayload()
	{
		const auto &wb = Weather::brief();
		const uint32_t profile = (Schedule::female(sideB)?1u<<23:0u) | Schedule::encodeEnd(offWorkMin);
		if (!wb.valid) return (1u << 24) | profile;
		const uint8_t t = uint8_t(constrain(int(wb.temp), -50, 80) + 100);
		return (1u << 24) | profile | (uint32_t(wb.kind & 0x7u) << 16) | uint32_t(t);
	}

	void resetGame()
	{
		gameMode = GameMode::None;
		myMove = peerMove = -1;
		gameResult = false;
		gameAt = resultAt = 0;
	}

	int gameOutcome()
	{
		if (gameMode == GameMode::Rps)
		{
			if (myMove == peerMove)
				return 0;
			return ((myMove - peerMove + 3) % 3 == 2) ? 1 : -1;
		}
		if (gameMode == GameMode::Dice)
			return myMove > peerMove ? 1 : myMove < peerMove ? -1 : 0;
		return 0;
	}

	uint32_t gameResultRgb()
	{
		int res = gameOutcome();
		return res > 0 ? 0x38e57d : res < 0 ? 0x977bff : 0x51bcff;
	}

	void notice(const char *s, Notice source)
	{
		toastSource = source;
		toast = s;
		toastAt = millis();
		dirty = true;
	}

	void glow(Signal s)
	{
		effect = s;
		effectAt = millis();
	}

	void selectPage(Page p);

	void handleGamePacket(const Packet &p)
	{
		if (p.id == lastGameRx)
			return;
		lastGameRx = p.id;
		const GameMode inMode = (p.kind == DiceRoll) ? GameMode::Dice : GameMode::Rps;
		const int inMove = (inMode == GameMode::Dice) ? constrain(int(p.id & 0xFu), 1, 6) : int(p.kind - RpsRock);
		if (gameResult)
			resetGame();
		if (gameMode == inMode && myMove >= 0)
		{
			peerMove = inMove;
			gameResult = true;
			resultAt = millis();
			effectAt = resultAt;
			editing = false;
			gameHub = false;
			toast = nullptr;
			Board::beep();
			if (!unread() && !Arcade::active() && page != Game)
				selectPage(Game);
			if (!Arcade::active()) dirty = true;
			return;
		}
		if (myMove < 0)
		{
			gameMode = inMode;
			peerMove = inMove;
			gameAt = millis();
			gameHub = false;
			if (page == Game && editing)
				choice = gameMode == GameMode::Dice ? 3 : choice % 3;
			glow(p.kind);
			Board::beep();
			if (!unread() && !Arcade::active() && page != Game)
				selectPage(Game);
			if (!Arcade::active()) dirty = true;
		}
	}

	void playGame(int selection)
	{
		const bool isDice = (selection == 3);
		const GameMode mode = isDice ? GameMode::Dice : GameMode::Rps;
		const int move = isDice ? int(esp_random() % 6) + 1 : selection;
		const Signal sig = isDice ? DiceRoll : Signal(RpsRock + selection);
		const uint32_t id = isDice ? ((esp_random() & ~0xFu) | uint32_t(move)) : (esp_random() | 1u);
		if (!sendSignal(sig, id))
			return notice(offlineText, Notice(Link));
		if (gameMode == mode && peerMove >= 0 && !gameResult)
		{
			myMove = move;
			gameResult = true;
			resultAt = millis();
			effectAt = resultAt;
			dirty = true;
			return;
		}
		resetGame();
		gameMode = mode;
		myMove = move;
		gameAt = millis();
		glow(sig);
		dirty = true;
	}

	void network()
	{
		uint32_t ms = millis();
		bool up = linkReady();
		if (up != wasReady || (peer && ms - lastSeen > offlineMs))
		{
			peer = false;
			peerOffWorkMin=0;
			peerWeatherKind=0;
			if (page != Clock)
				dirty = true;
		}
		if (up && (!wasReady || ms - heartbeat >= heartbeatMs))
		{
			sendSignal(Hello, weatherPayload());
			Companion::sync();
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
			if (p.kind == Hello || p.kind == Alive)
			{
				if ((p.id >> 24) == 1u)
				{
					const uint16_t end=Schedule::decodeEnd(p.id);
					if (peerOffWorkMin != end)
					{
						peerOffWorkMin=end;
						if (page == Home) dirty = true;
					}
					const uint8_t wk = uint8_t((p.id >> 16) & 0x7u);
					const int8_t wt = int8_t(int(p.id & 0xFFu) - 100);
					if (wk <= 4 && (peerWeatherKind != wk || peerWeatherTemp != wt))
					{
						peerWeatherKind = wk;
						peerWeatherTemp = wt;
						if (page == Home) dirty = true;
					}
				}
				if (p.kind == Hello){
					sendSignal(Alive, weatherPayload());
					Companion::sync();
				}
				continue;
			}
			if(p.kind>=PetSync || isPetSignal(p.kind)){
				if(Companion::receive(p) && page==Home) dirty=true;
				if(Companion::takeChime() && !Arcade::active()){
					glow(PetPet);
					if(!myLcdClass.isNightMode())Board::beep();
				}
				continue;
			}
			if (!p.id)
				continue;
			if (isGameSignal(p.kind))
			{
				handleGamePacket(p);
				continue;
			}
			if (p.kind == Read && pending == p.id)
			{
				pending = 0;
				if (unread())
					readWhileBusy = true;
				else
				{
					notice(readNotice, pendingSource);
					glow(Read);
				}
			}
			if (p.kind >= Miss && p.id != lastRx && !unread())
			{
				lastRx = p.id;
				incoming = p;
				if (p.kind >= Rose && p.kind <= Gold) homeLampRgb = colors[p.kind];
				glow(p.kind);
				dirty = true;
			}
		}
		if (pending && ms - sentAt > replyMs)
		{
			pending = 0;
			notice(noReply, pendingSource);
		}
	}

	void transmit(Signal s)
	{
		uint32_t id = esp_random() | 1;
		if (!sendSignal(s, id))
			return notice(offlineText, Notice(Link));
		pending = id;
		pendingSource = Notice(s);
		sentAt = millis();
		glow(s);
		notice(sentText, pendingSource);
	}

	void selectPage(Page p)
	{
		if (p != page && !slideStep) slideStep = p > page ? 1 : -1;
		Companion::resetMenu();
		page = p;
		choice = 0;
		editing = false;
		gameHub = false;
		cdEditStep = 0;
		toast = nullptr;
		dirty = true;
	}

	void turn(int step,uint32_t at)
	{
		if (unread())
			return;
		if (!editing)
		{
			// Only direction and the fast-turn threshold are needed here.
			slideStep = int(constrain(int64_t(slideStep)+step,-32768LL,32767LL));
			selectPage(Page(rotaryIndex(page, step, PageCount)));
			return;
		}
		if(page==Home){
			Companion::turn(step,at);
			dirty=true;
			return;
		}
		if (page == Countdown)
		{
			if (cdEditStep == 1)
			{
				int slot = (int(editOffWorkMin) - int(kOffWorkMinFloor)) / int(kOffWorkSlotStep);
				slot = rotaryIndex(slot, step, kOffWorkSlotCount);
				editOffWorkMin = uint16_t(kOffWorkMinFloor + slot * kOffWorkSlotStep);
			}
			else if (cdEditStep == 2)
			{
				if (step & 1) editAvatarFemale = !editAvatarFemale;
			}
			dirty = true;
			return;
		}
		if(page==Game && !gameHub && peerMove>=0 && gameMode==GameMode::Dice) return;
		int count = page == Mail ? 10
								   : page == Game	 ? (gameHub ? 3 : (peerMove>=0 ? 3 : 4))
								   : page == Link	 ? 2
								   : page == Dial	 ? Desk::clockThemeCount
													 : 6;
		choice = rotaryIndex(choice, step, count);
		dirty = true;
	}

	void click()
	{
		if (unread())
		{
			const Notice source(incoming.kind);
			bool ok = sendSignal(Read, incoming.id);
			incoming = {};
			glow(Read);
			bool both = readWhileBusy;
			readWhileBusy = false;
			return notice(!ok ? failText : both ? bothText : replyText, source);
		}
		if (toast)
		{
			toast = nullptr;
			dirty = true;
			return;
		}
		if (page == Clock || page == Days)
			return selectPage(page == Clock ? Days : Clock);
		if (page == Game && gameResult)
		{
			resetGame();
			dirty = true;
			return;
		}
		dirty = true;
		if(page==Home){editing=Companion::click(peer && linkReady());return;}
		if (!editing)
		{
			if (page == Game && myMove >= 0 && peerMove < 0)
				return;
			editing = true;
			if (page == Game)
			{
				gameHub = (peerMove < 0);
				choice = (!gameHub && gameMode == GameMode::Dice) ? 3 : 0;
				return;
			}
			if (page == Countdown)
			{
				cdEditStep = 1;
				editOffWorkMin = offWorkMin;
				editAvatarFemale = avatarFemale;
				return;
			}
			if (page == Dial)
			{
				choice = constrain(Desk::menuIndex(myLcdClass.currentTheme()), 0, Desk::clockThemeCount - 1);
				return;
			}
			choice = page == Link ? int(sideB) : page == Light ? brightness
											   : page == Game && peerMove >= 0 && gameMode == GameMode::Dice ? 3
																											 : 0;
			return;
		}
		if (page == Game && gameHub)
		{
			if (choice == 0)
			{
				gameHub = false;
				choice = 0;
				return;
			}
			editing = false;
			gameHub = false;
			dirty = false;
			if (choice == 1) Arcade::start(Arcade::Breakout, breakBest);
			else Arcade::start(Arcade::Dodge, dodgeBest);
			return;
		}
		if (page == Countdown)
		{
			if (cdEditStep == 1)
			{
				cdEditStep = 2;
				return;
			}
			editing = false;
			cdEditStep = 0;
			bool ok = true;
			if (editOffWorkMin != offWorkMin) ok = ok && prefs.putUShort("offmin", editOffWorkMin);
			if (editAvatarFemale != avatarFemale) ok = ok && prefs.putBool(Schedule::avatarKey(sideB), editAvatarFemale);
			if (!ok) return notice(saveError, Notice(page));
			const bool notifyPeer=offWorkMin!=editOffWorkMin;
			offWorkMin = editOffWorkMin;
			if(notifyPeer && linkReady())sendSignal(Alive,weatherPayload());
			avatarFemale = editAvatarFemale;
			return;
		}
		editing = false;
		if (page == Mail)
		{
			if (choice >= 7 && choice < 10) homeLampRgb = colors[Miss + choice];
			transmit(Signal(Miss + choice));
		}
		if (page == Game)
			playGame(choice);
		if (page == Link && choice != sideB)
		{
			if (!prefs.putBool("side", choice))
				return notice(saveError, Notice(page));
			sideB = bool(choice);
			loadAvatar();
			peerOffWorkMin=0;
			selectLinkSide(sideB);
			Companion::switchSide(sideB);
			peerWeatherKind=0;
			// A receipt or a glow from the previous identity has no meaning here.
			peer = wasReady = readWhileBusy = false;
			lastSeen = heartbeat = pending = sentAt = lastRx = effectAt = 0;
			incoming = {};
			effect = Miss;
			resetGame();
			lastGameRx = 0;
		}
		if (page == Light)
		{
			if (choice != brightness && !prefs.putUChar("level", choice))
				return notice(saveError, Notice(page));
			brightness = choice;
			myLcdClass.setBrightness(brightness);
		}
		if (page == Dial)
		{
			const int idx = constrain(choice, 0, Desk::clockThemeCount - 1);
			myLcdClass.setTheme(Desk::menu[idx].theme, true);
			selectPage(Clock);
		}
	}

	// Navigation previews immediately. Only irreversible actions (send/save)
	// wait until the input task has ruled out a double click.
	void controls(uint32_t &navigationAt)
	{
		static uint32_t atPress;
		static bool pendingCommit, previewed;
		static Page before;
		static int beforeChoice;
		Input::Event e;
		for (int n=0; n<32 && Input::take(e); ++n)
		{
			lastActivityAt = millis();
			const bool wasNight = myLcdClass.isNightMode();
			if (Arcade::active())
			{
				pendingCommit = previewed = false;
				switch (e.kind)
				{
				case Input::Down: Ui::press(true); break;
				case Input::Up: Ui::press(false); break;
				case Input::Turn: Arcade::turn(e.delta); break;
				case Input::Tap: Arcade::click(); break;
				case Input::Hold:
				{
					saveBest(true);
					Arcade::stop();
					Cards::leave();
					dirty = true;
					break;
				}
				default: break;
				}
				continue;
			}
			if (unread()) pendingCommit = previewed = false;
			switch (e.kind)
			{
			case Input::Down:
				atPress = incoming.id;
				Ui::press(true);
				break;
			case Input::Up:
				Ui::press(false);
				break;
			case Input::Turn:
				if (!editing && !unread()) navigationAt=e.at;
				if (wasNight) myLcdClass.exitNightMode(false);
				turn(e.delta,e.at);
				break;
			case Input::Tap:
				if (wasNight && page == Clock && !unread() && !toast)
				{
					before = page;
					beforeChoice = choice;
					previewed = true;
					myLcdClass.exitNightMode(true);
					break;
				}
				if (wasNight) myLcdClass.exitNightMode(false);
				if (unread())
				{
					if (atPress == incoming.id) click();
				}
				else if (toast) click();
				else if (editing)
					pendingCommit = true;
				else
				{
					before = page;
					beforeChoice = choice;
					previewed = true;
					click();
				}
				break;
			case Input::Confirm:
				if (pendingCommit && editing && !unread() && !toast) click();
				pendingCommit = previewed = false;
				break;
			case Input::DoubleTap:
				if (wasNight) myLcdClass.exitNightMode(false);
				if (!unread() && !atPress && (previewed || pendingCommit))
				{
					if (previewed)
					{
						selectPage(before);
						choice = beforeChoice;
					}
					transmit(Miss);
				}
				else if (unread() && atPress == incoming.id)
					click();
				pendingCommit = previewed = false;
				break;
			case Input::Hold:
				if (wasNight) myLcdClass.exitNightMode(false);
				pendingCommit = previewed = false;
				if (!unread())
				{
					if (editing) selectPage(page);
					else if (page == Game && gameMode != GameMode::None)
					{
						resetGame();
						dirty = true;
					}
					else
					{
						selectPage(Mail);
						editing = true;
					}
				}
				break;
			}
		}
	}

	uint32_t daysTogetherCount()
	{
		tmElements_t start{};
		start.Year = CalendarYrToTm(firstYear);
		start.Month = firstMonth;
		start.Day = firstDay;
		time_t epoch = makeTime(start);
		time_t current = now();
		if (current < epoch) return 0;
		return uint32_t((current - epoch) / 86400 + 1);
	}

	String daysTogether()
	{
		const uint32_t d = daysTogetherCount();
		return d ? String(d) : String(syncText);
	}

	void draw(bool timerTick, time_t stamp)
	{
		const bool popup = unread() || toast;
		if(page!=Home || popup)HomeScene::leave();
		const bool preview = page==Light && editing && !popup;
		myLcdClass.setBrightness(preview ? choice : brightness);
		if (page==Clock && !popup)
		{
			Cards::leave();
			myLcdClass.restoreWeather();
			return;
		}
		if (page == Home && !popup)
		{
			Cards::leave();
			HomeScene::State st;
			st.status = peer ? 2 : linkReady() ? 1 : 0;
			const bool synced=timeStatus()!=timeNotSet && year(stamp)>=2024;
			st.hour=synced?hour(stamp):14;
			st.setPeople(sideB,synced?weekday(stamp):0,
				synced && Schedule::holiday(year(stamp),month(stamp),day(stamp)),
				synced?minute(stamp):0,offWorkMin,peerOffWorkMin);
			const auto &wb = Weather::brief();
			st.weatherKind = wb.valid ? wb.kind : 0;
			st.temp = wb.temp;
			st.weatherValid = wb.valid;
			st.peerWeather = peerWeatherKind;
			st.peerTemp = peerWeatherTemp;
			st.thunder=wb.valid && strstr(wb.sky,"雷");
			st.indoor=Room::temperatureC();
			st.daysTogether=daysTogetherCount();
			st.lampRgb=homeLampRgb;
			Companion::fill(st,millis());
			st.pageIndex = int(Home);
			st.pageCount = int(PageCount);
			HomeScene::draw(st);
			return;
		}
		View v;
		v.timerTick=timerTick;
		v.page=page;
		v.status=peer?2:linkReady()?1:0;
		v.title=titles[page];
		v.editing=editing;
		v.choice=choice;
		v.themeAccent=Face::themeAccent(myLcdClass.currentTheme());
		v.popup=popup;
		v.hint=chooseText;
		const char *connection=peer?onlineText:linkReady()?waitingText:offlineText;
		String value,detail,other,topLabelStr,bottomLabelStr,bottomValueStr,startStr,endStr;
		if (popup)
		{
			v.title=unread()?inboxText:postText;
			value=unread()?names[incoming.kind]:toast;
			v.hint=unread()?replyHint:closeHint;
			(unread() ? Notice(incoming.kind) : toastSource).apply(v);
		}
		else switch (page)
		{
		case Days:
			value=daysTogether();
			if(value!=syncText)
			{
				char date[24];
				snprintf(date,sizeof(date),"%04d.%02d.%02d",firstYear,firstMonth,firstDay);
				detail=date;
			}
			v.hint=clockHint;
			break;
		case Mail:
			value=names[Miss+choice];
			if(editing){ v.sticker=stickerFor(Signal(Miss+choice)); v.hint=sendHint; }
			else detail=connection;
			break;
		case Link:
			v.choice=editing?choice:int(sideB);
			detail=connection;
			if(editing)v.hint=saveHint;
			break;
		case Light:
		{
			const int level=preview?choice:brightness;
			v.percent=level?level*20:(Room::brightness()*100+127)/255;
			value=String(v.percent)+"%";
			detail=String(level?"手动":"自动")+"    "+Room::lightText();
			if(editing)v.hint=saveHint;
			break;
		}
		case Dial:
		{
			const int current = constrain(Desk::menuIndex(myLcdClass.currentTheme()), 0, Desk::clockThemeCount - 1);
			const int idx = editing ? constrain(choice, 0, Desk::clockThemeCount - 1) : current;
			v.choice = idx;
			value = Desk::menu[idx].name;
			detail = editing ? (idx == current ? "当前表盘" : "旋转预览") : "当前表盘";
			v.hint = editing ? "单击应用" : "单击切换";
			break;
		}
		case Game:
			v.dice=gameMode==GameMode::Dice;
			v.mine=myMove;
			v.theirs=peerMove;
			if(gameResult)
			{
				v.match=Reveal;
				v.result=gameOutcome();
				value=v.result>0?"你赢了":v.result<0?"你输了":"平局";
				detail=v.dice?String(myMove)+"点":String(names[RpsRock+myMove]);
				other=v.dice?String(peerMove)+"点":String(names[RpsRock+peerMove]);
				v.hint="单击返回";
			}
			else if(editing && gameHub)
			{
				v.match=Menu;
				v.hint="单击进入";
			}
			else if(editing)
			{
				v.match=Choosing;
				value=names[RpsRock+choice];
				v.hint=choice==3?"单击摇骰":"单击出拳";
			}
			else if(myMove>=0)
			{
				v.match=Waiting;
				value="等待对方应战";
				v.hint="长按取消";
			}
			else if(peerMove>=0)
			{
				v.match=Invited;
				value=v.dice?"对方已摇骰":"对方已出拳";
				v.hint="单击应战";
			}
			else { v.match=Lobby; v.hint="单击进入"; }
			break;
		case Countdown:
		{
			const uint16_t activeOff = editing ? editOffWorkMin : offWorkMin;
			v.avatarFemale = editing ? editAvatarFemale : avatarFemale;
			v.editField = editing ? cdEditStep : 0;
			char buf[32];
			snprintf(buf, sizeof(buf), "%02u:%02u", unsigned(workStartHour), unsigned(workStartMinute));
			startStr = buf;
			snprintf(buf, sizeof(buf), "%02u:%02u", unsigned(activeOff / 60), unsigned(activeOff % 60));
			endStr = buf;
			const time_t cur = stamp;
			const bool synced = (timeStatus() != timeNotSet && year(cur) >= 2024);
			bool isHolidayToday = false;
			const char *todayHolidayName = "";
			if (synced)
			{
				const int cy = year(cur), cm = month(cur), cd = day(cur);
				bool foundNext = false;
				for (const auto &h : Schedule::kHolidays)
				{
					if (int(h.y) == cy && int(h.m) == cm && int(h.d) == cd)
					{
						isHolidayToday = true;
						todayHolidayName = h.name;
						bottomLabelStr = h.name;
						bottomValueStr = "节日快乐！";
						foundNext = true;
						break;
					}
					tmElements_t te{};
					te.Year = CalendarYrToTm(h.y);
					te.Month = h.m;
					te.Day = h.d;
					const time_t target = makeTime(te);
					if (target > cur)
					{
						const long diff = long(target - cur);
						const long dd = diff / 86400L;
						const long hh = (diff % 86400L) / 3600L;
						const long mm = (diff % 3600L) / 60L;
						const long ss = diff % 60L;
						bottomLabelStr = String("距离") + h.name;
						snprintf(buf, sizeof(buf), "%02ld天 %02ld:%02ld:%02ld", dd, hh, mm, ss);
						bottomValueStr = buf;
						foundNext = true;
						break;
					}
				}
				if (!foundNext)
				{
					bottomLabelStr = "距离下个节日";
					bottomValueStr = "--";
				}
				const bool isWeekend = Schedule::weekend(weekday(cur));
				const long startSec = long(workStartHour) * 3600L + long(workStartMinute) * 60L;
				const long offSec = long(activeOff) * 60L;
				const long nowSec = long(hour(cur)) * 3600L + long(minute(cur)) * 60L + long(second(cur));
				if (isHolidayToday || isWeekend)
				{
					v.offWork = true;
					v.percent = 100;
					topLabelStr = isHolidayToday ? (String("今日状态 · ") + todayHolidayName) : String("今日状态 · 双休");
					value = isHolidayToday ? "节日快乐！" : "周末愉快！";
				}
				else if (nowSec < startSec)
				{
					v.offWork=true;
					v.percent=0;
					const long rem=startSec-nowSec;
					snprintf(buf,sizeof(buf),"%02ld:%02ld:%02ld",rem/3600L,(rem%3600L)/60L,rem%60L);
					topLabelStr=String("距离上班 · ")+startStr;
					value=buf;
				}
				else if (nowSec >= offSec)
				{
					v.offWork = true;
					v.percent = 100;
					topLabelStr = String("今日状态 · ") + endStr;
					value = "已下班！";
				}
				else
				{
					v.offWork = false;
					const long rem = offSec - nowSec;
					snprintf(buf, sizeof(buf), "%02ld:%02ld:%02ld", rem / 3600L, (rem % 3600L) / 60L, rem % 60L);
					topLabelStr = String("距离下班 · ") + endStr;
					value = buf;
					if (nowSec <= startSec || offSec <= startSec) v.percent = 0;
					else v.percent = constrain(int((nowSec - startSec) * 100L / (offSec - startSec)), 0, 100);
				}
			}
			else
			{
				v.offWork = true;
				v.percent = 0;
				topLabelStr = String("距离下班 · ") + endStr;
				value = syncText;
				bottomLabelStr = "距离节日";
				bottomValueStr = syncText;
			}
			if (editing)
			{
				if (cdEditStep == 1)
				{
					topLabelStr = "设置下班时间";
					value = endStr;
					v.hint = "旋转调时 · 下一步";
				}
				else
				{
					topLabelStr = "选择角色形象";
					value = v.avatarFemale ? "女生" : "男生";
					v.hint = "旋转选角 · 单击保存";
				}
			}
			else
			{
				v.hint = "单击设置";
			}
			break;
		}
		default: break;
		}
		v.value=value.c_str();
		v.detail=detail.c_str();
		v.peerValue=other.c_str();
		v.topLabel=topLabelStr.c_str();
		v.bottomLabel=bottomLabelStr.c_str();
		v.bottomValue=bottomValueStr.c_str();
		v.startText=startStr.c_str();
		v.endText=endStr.c_str();
		Cards::draw(v);
	}

	void animate(bool card, bool refresh)
	{
		if(card)
		{
			if (page == Home && !unread() && !toast) HomeScene::animate(millis());
			else Cards::animate(millis());
		}
		static uint32_t frame;
		uint32_t ms = millis();
		if (!refresh && ms - frame < 60)
			return;
		frame = ms;
#if WS2812_ON
		bool active = unread() || gameResult || (effectAt && ms - effectAt < glowMs);
		const bool petLight=page==Home && !unread() && Companion::pinkLight();
		const bool lampPreview = editing && page == Mail && choice >= 7;
		Signal s = unread() ? incoming.kind : editing && page == Mail ? Signal(Miss + choice)
										  : editing && page == Game	  ? Signal(RpsRock + choice)
										  : active					  ? effect
																	  : Miss;
#endif
		float wave = (1 + sinf(ms * 0.005f)) / 2;
#if WS2812_ON
		const uint32_t rgb = petLight ? 0xff7597 : (!unread() && gameResult) ? gameResultRgb() : colors[s];
		const bool quietNight = myLcdClass.isNightMode() && !unread() && !gameResult;
		const unsigned scale = (!quietNight && (active || lampPreview || petLight))
			? unsigned((12 + wave * 145) * (ledcRead(0) < 65 ? 0.2f : 1.f)) : 0;
		auto dim = [scale](uint8_t c) { return (uint32_t(c) * (scale+1)) >> 8; };
		Board::showColor((dim(rgb >> 16) << 16) | (dim(rgb >> 8) << 8) | dim(rgb));
#endif
	}
}

void MyLove::init()
{
	prefs.begin("love", false);
	sideB = prefs.getBool("side", false);
	brightness = prefs.getUChar("level", 0);
	if (brightness > 5)
		brightness = 0;
	uint16_t savedOff = prefs.getUShort("offmin", defaultOffWorkHour * 60 + defaultOffWorkMinute);
	if (savedOff >= kOffWorkMinFloor && savedOff <= 23 * 60 + 45 && (savedOff % kOffWorkSlotStep) == 0)
		offWorkMin = savedOff;
	loadAvatar();
	breakBest = prefs.getUShort("brkbest", 0);
	dodgeBest = prefs.getUShort("ddgbest", 0);
	storedBreak=breakBest;storedDodge=dodgeBest;
	Companion::begin(prefs,sideB);
	myLcdClass.setBrightness(brightness);
	startLink(sideB);
	lastActivityAt = millis();
	dirty = false;
}

bool MyLove::update()
{
	slideStep = 0;
	network();
	uint32_t navigationAt=millis();
	controls(navigationAt);
	const uint32_t nowMs = millis();
	if(Companion::update(nowMs,peer && linkReady(),prefs) && page==Home)dirty=true;
	if (Arcade::active())
	{
		lastActivityAt = nowMs;
		const bool finished=Arcade::ended();
		Arcade::tick(nowMs);
		saveBest(!finished && Arcade::ended());
#if WS2812_ON
		uint32_t fxRgb = 0;
		Board::showColor(Arcade::effectActive(millis(), fxRgb) ? fxRgb : 0);
#endif
		return true;
	}
	if(bestPending)saveBest(false);
	// Poll the cheap room snapshot for weather, clock and indoor temperature.
	// HomeScene only repaints layers whose displayed values changed.
	static uint32_t checkedRoom;
	if(page==Home && !unread() && !toast && nowMs-checkedRoom>=1000){
		checkedRoom=nowMs;
		dirty=true;
	}
	if (toast && nowMs - toastAt > LoveConfig::toastMs)
	{
		toast = nullptr;
		dirty = true;
	}
	if (!gameResult && gameMode != GameMode::None && nowMs - gameAt > replyMs)
	{
		const bool waitedPeer = (myMove >= 0 && peerMove < 0);
		resetGame();
		if (waitedPeer)
			notice("对方未应战", Notice(Game));
		else
			dirty = true;
	}
	if (gameResult && nowMs - resultAt > 12000)
	{
		resetGame();
		dirty = true;
	}
	const time_t stamp=now();
	static uint32_t shownDay;
	if (page == Days && shownDay != stamp / 86400)
	{
		shownDay = stamp / 86400;
		dirty = true;
	}
	static time_t shownSecond;
	bool timerTick=false;
	if (page == Countdown && !editing && !unread() && !toast && shownSecond != stamp)
	{
		timerTick=!dirty && shownSecond/86400==stamp/86400;
		shownSecond=stamp;
		dirty = true;
	}
	static uint32_t lightChecked;
	static String lastLight;
	if(page==Light && nowMs-lightChecked>=500)
	{
		lightChecked=nowMs;
		String latest=Room::lightText();
		if(latest!=lastLight){lastLight=latest;dirty=true;}
	}
	const bool busy = unread() || toast || gameMode != GameMode::None;
	if (busy)
	{
		lastActivityAt = nowMs;
		if (myLcdClass.isNightMode())
			myLcdClass.exitNightMode(false);
	}
	else if (!myLcdClass.inNightWindow())
	{
		if (myLcdClass.isNightMode())
			myLcdClass.exitNightMode(page == Clock);
	}
	else if (!myLcdClass.isNightMode() && nowMs - lastActivityAt >= nightIdleMs)
	{
		if (page != Clock)
		{
			editing = false;
			slideStep = -1;
			selectPage(Clock);
			myLcdClass.enterNightMode(false);
		}
		else
		{
			myLcdClass.enterNightMode(true);
		}
	}
	bool card = page != Clock || unread() || toast;
	static Page shown = Clock;
	bool refresh = dirty;
	if (dirty)
	{
		if (page != shown)
		{
			Ui::slide(slideStep ? slideStep : (page > shown ? 1 : -1),navigationAt);
			shown = page;
		}
		draw(timerTick,stamp);
		dirty = false;
	}
	animate(card, refresh);
	return card;
}
