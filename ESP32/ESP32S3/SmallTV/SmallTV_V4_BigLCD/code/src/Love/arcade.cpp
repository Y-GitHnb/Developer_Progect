#include "arcade.h"
#include "Display/regions.h"
#include "Display/paint.h"
#include "Display/ui.h"
#include <Arduino.h>
#include <cmath>
#include <cstdio>

namespace Arcade
{
using namespace Paint;
namespace
{
	constexpr int kW = 320, kH = 240, kHudH = 32;
	constexpr Color kBg = 0x091326;
	constexpr Color kGrid = 0x0f1f3a;
	constexpr Color kCyan = 0x3be0ff;
	constexpr Color kPink = 0xff6b8b;
	constexpr Color kGold = 0xffd166;
	constexpr Color kPurple = 0xb47aff;
	constexpr Color kOrange = 0xff914d;
	constexpr Color kIvory = 0xfff8ea;
	constexpr Color kSoft = 0x9bb2cc;
	constexpr Color kDim = 0x22334a;

	constexpr uint32_t kFrameMs = 20; // ~50 FPS fixed physics step

	Mode mode = None;
	bool paused = false, gameOver = false, newBestFlag = false, bestDirty = false;
	uint16_t score = 0, bestScore = 0;
	int lives = 3, stage = 1;
	uint32_t gameTime = 0, lastTick = 0, fxStart = 0, fxDur = 0;
	uint32_t fxColor = 0;

	// ---------- Shared helpers ----------
	void softGlow(uint32_t rgb, uint32_t ms)
	{
		fxColor = rgb;
		fxStart = millis();
		fxDur = ms;
	}

	Ui::Regions<> marks;
	void markDirty(int x,int y,int w,int h) { marks.add(x,y,w,h); }

	void finishGame()
	{
		gameOver=true;
	}

	void addScore(uint16_t pts)
	{
		score = uint16_t(min<unsigned>(65535u, unsigned(score) + pts));
		if (score > bestScore)
		{
			bestScore = score;
			newBestFlag = true;
			bestDirty = true;
		}
	}

	void drawHeart(int cx, int cy, Color c)
	{
		dot(cx - 3, cy - 2, 3, c);
		dot(cx + 3, cy - 2, 3, c);
		box(cx - 5, cy - 1, 11, 4, 1, c);
		box(cx - 3, cy + 3, 7, 2, 0, c);
		box(cx - 1, cy + 5, 3, 2, 0, c);
	}

	void drawShield(int cx, int cy, Color c)
	{
		box(cx - 5, cy - 5, 11, 7, 2, c);
		box(cx - 3, cy + 2, 7, 3, 1, c);
		box(cx - 1, cy + 5, 3, 2, 0, c);
		dot(cx, cy - 1, 2, kBg);
	}

	void drawHud(bool invalidateHud = true)
	{
		box(0, 0, kW, kHudH - 1, 0, 0x071020);
		box(0, kHudH - 1, kW, 1, 0, kCyan, 190);
		char buf[40];
		snprintf(buf, sizeof(buf), "SCORE %04u", unsigned(score));
		text(buf, 12, 15, Body, kIvory);
		snprintf(buf, sizeof(buf), "BEST %04u", unsigned(bestScore));
		text(buf, 124, 15, Body, newBestFlag ? kGold : kSoft);
		for (int i = 0; i < 3; ++i)
		{
			const int cx = 258 + i * 22;
			const Color c = i < lives ? (mode == Breakout ? kPink : kCyan) : kDim;
			if (mode == Breakout) drawHeart(cx, 15, c);
			else drawShield(cx, 15, c);
		}
		if (invalidateHud) markDirty(0, 0, kW, kHudH);
	}

	void drawOverlay(const char *heading, const char *sub, const char *hint)
	{
		constexpr int ox = 54, oy = 76, ow = 212, oh = 96;
		box(ox - 2, oy - 2, ow + 4, oh + 4, 14, gameOver ? kPink : kCyan, 190);
		box(ox, oy, ow, oh, 12, 0x0b1628, 240);
		box(ox + 16, oy, 80, 2, 1, kCyan);
		box(ox + ow - 96, oy, 80, 2, 1, kPink);
		text(heading, kW / 2, oy + 26, Head, gameOver && newBestFlag ? kGold : kIvory, Center);
		if (sub && sub[0]) text(sub, kW / 2, oy + 54, Body, kSoft, Center);
		text(hint, kW / 2, oy + 78, Body, kCyan, Center);
		markDirty(ox - 2, oy - 2, ow + 4, oh + 4);
	}

	// =========================================================================
	// Game 1: Neon Breakout (Silent & Flicker-Free)
	// =========================================================================
	namespace Brk
	{
		constexpr int kCols = 10, kRows = 4;
		constexpr int kBrickW = 28, kBrickH = 12, kGap = 3;
		constexpr int kOriginX = (kW - (kCols * (kBrickW + kGap) - kGap)) / 2;
		constexpr int kOriginY = 44;
		constexpr int kBrickZoneBottom = kOriginY + kRows * (kBrickH + kGap);
		constexpr int kPadW = 64, kPadH = 10, kPadY = 218;
		constexpr int kBallR = 4;
		constexpr int kTrailLen = 3;
		constexpr int kMaxSparks = 10;
		constexpr Color kRowColors[kRows] = {kPink, kCyan, kGold, kPurple};
		constexpr uint16_t kRowPts[kRows] = {40, 30, 20, 10};

		uint8_t bricks[kRows][kCols];
		int bricksLeft = 0;
		int padX = (kW - kPadW) / 2, oldPadX = (kW - kPadW) / 2;
		float bx = kW / 2.f, by = kPadY - kBallR - 2.f;
		float vx = 2.2f, vy = -2.8f;
		int oldBx = kW / 2, oldBy = kPadY - kBallR - 2;
		int trailX[kTrailLen], trailY[kTrailLen];
		bool launched = false;

		struct Spark { float x, y, vx, vy; int ox, oy; uint8_t life; Color c; };
		Spark sparks[kMaxSparks];

		void clearRectRaw(int x, int y, int w, int h)
		{
			if (x < 0) { w += x; x = 0; }
			if (y < kHudH) { h -= (kHudH - y); y = kHudH; }
			if (x + w > kW) w = kW - x;
			if (y + h > kH) h = kH - y;
			if (w <= 0 || h <= 0) return;
			box(x, y, w, h, 0, kBg);
			for (int gx = ((x + 19) / 20) * 20; gx < x + w; gx += 20)
				box(gx, y, 1, h, 0, kGrid);
			for (int gy = ((y + 19) / 20) * 20; gy < y + h; gy += 20)
				box(x, gy, w, 1, 0, kGrid);
		}

		void drawBrick(int r, int c, bool dirty)
		{
			const int x = kOriginX + c * (kBrickW + kGap);
			const int y = kOriginY + r * (kBrickH + kGap);
			if (bricks[r][c])
			{
				const Color col = kRowColors[r];
				box(x, y, kBrickW, kBrickH, 3, col);
				box(x + 2, y + 2, kBrickW - 4, kBrickH - 4, 2, col, 180);
				box(x + 3, y + 2, kBrickW - 6, 2, 1, kIvory, 145);
			}
			else
			{
				clearRectRaw(x, y, kBrickW, kBrickH);
			}
			if (dirty) markDirty(x, y, kBrickW, kBrickH);
		}

		// Redraw any intact bricks overlapping an erased dirty rectangle.
		void repairBricks(int x, int y, int w, int h)
		{
			if (y >= kBrickZoneBottom || y + h <= kOriginY) return;
			for (int r = 0; r < kRows; ++r)
			{
				const int ry = kOriginY + r * (kBrickH + kGap);
				if (ry >= y + h || ry + kBrickH <= y) continue;
				for (int c = 0; c < kCols; ++c)
				{
					if (!bricks[r][c]) continue;
					const int rx = kOriginX + c * (kBrickW + kGap);
					if (rx >= x + w || rx + kBrickW <= x) continue;
					drawBrick(r, c, true);
				}
			}
		}

		void clearRect(int x, int y, int w, int h)
		{
			clearRectRaw(x, y, w, h);
			markDirty(x, y, w, h);
			repairBricks(x, y, w, h);
		}

		void drawPaddle(int x)
		{
			box(x, kPadY, kPadW, kPadH, 5, kCyan);
			box(x + 4, kPadY + 2, kPadW - 8, 3, 1, kIvory, 180);
			box(x + 8, kPadY + 6, kPadW - 16, 2, 1, 0x0b1628, 120);
		}

		void resetBall()
		{
			launched = false;
			bx = padX + kPadW * 0.5f;
			by = kPadY - kBallR - 2.f;
			const float speed = 2.7f + min(stage - 1, 5) * 0.35f;
			vx = (esp_random() & 1) ? speed * 0.72f : -speed * 0.72f;
			vy = -speed;
			oldBx = int(bx);
			oldBy = int(by);
			for (int i = 0; i < kTrailLen; ++i) { trailX[i] = oldBx; trailY[i] = oldBy; }
		}

		void resetBricks()
		{
			bricksLeft = kRows * kCols;
			for (int r = 0; r < kRows; ++r)
				for (int c = 0; c < kCols; ++c)
					bricks[r][c] = 1;
		}

		void spawnSparks(int cx, int cy, Color col)
		{
			int spawned = 0;
			for (auto &s : sparks)
			{
				if (s.life) continue;
				const float ang = (spawned * 1.57f) + 0.4f;
				s.x = float(cx); s.y = float(cy);
				s.ox = cx; s.oy = cy;
				s.vx = cosf(ang) * 2.0f;
				s.vy = sinf(ang) * 2.0f;
				s.life = 7;
				s.c = col;
				if (++spawned >= 4) break;
			}
		}

		void redrawFull()
		{
			clearRectRaw(0, kHudH, kW, kH - kHudH);
			drawHud(false);
			for (int r = 0; r < kRows; ++r)
				for (int c = 0; c < kCols; ++c)
					if (bricks[r][c]) drawBrick(r, c, false);
			drawPaddle(padX);
			dot(int(bx), int(by), kBallR, kIvory);
			if (!launched && !paused && !gameOver)
				text("单击发球", kW / 2, 162, Body, kSoft, Center);
			Ui::invalidate();
		}

		void init()
		{
			score = 0;
			lives = 3;
			stage = 1;
			paused = false;
			gameOver = false;
			newBestFlag = false;
			padX = oldPadX = (kW - kPadW) / 2;
			for (auto &s : sparks) s.life = 0;
			resetBricks();
			resetBall();
			redrawFull();
		}

		void movePaddle(int step)
		{
			padX = constrain(padX + step * 18, 4, kW - kPadW - 4);
		}

		bool rebuild, hudDirty;
		uint16_t removed[kRows]{};

		void advance()
		{
			for(auto &s:sparks) if(s.life) { s.x+=s.vx; s.y+=s.vy; --s.life; }
			if (!launched)
			{
				bx = padX + kPadW * 0.5f;
				by = kPadY - kBallR - 2.f;
			}
			else
			{
				for (int i = kTrailLen - 1; i > 0; --i) { trailX[i] = trailX[i - 1]; trailY[i] = trailY[i - 1]; }
				trailX[0] = int(bx); trailY[0] = int(by);

				// Subdivide faster motion so a thin edge cannot be skipped.
				const int parts = 1 + int(max(fabsf(vx),fabsf(vy))/3);
				for(int sub=0;sub<parts;++sub)
				{
					bx += vx/parts;
					by += vy/parts;

					// Wall collisions
					if (bx <= kBallR + 1) { bx = kBallR + 1; vx = fabsf(vx); }
					if (bx >= kW - kBallR - 1) { bx = kW - kBallR - 1; vx = -fabsf(vx); }
					if (by <= kHudH + kBallR + 1) { by = kHudH + kBallR + 1; vy = fabsf(vy); }

					// Paddle collision
					if (vy > 0 && by + kBallR >= kPadY && by - kBallR <= kPadY + kPadH &&
						bx + kBallR >= padX && bx - kBallR <= padX + kPadW)
					{
						by = kPadY - kBallR - 0.5f;
						const float offset = ((bx - (padX + kPadW * 0.5f)) / (kPadW * 0.5f));
						const float speed = sqrtf(vx * vx + vy * vy);
						vx = max(-speed * 0.85f, min(offset * speed * 0.92f, speed * 0.85f));
						vy = -sqrtf(max(1.2f, speed * speed - vx * vx));
					}

					// Brick collisions
					if (by - kBallR <= kBrickZoneBottom && by + kBallR >= kOriginY)
					{
						bool hit = false;
						for (int r = 0; r < kRows && !hit; ++r)
						{
							const int ry = kOriginY + r * (kBrickH + kGap);
							if (by + kBallR < ry || by - kBallR > ry + kBrickH) continue;
							for (int c = 0; c < kCols; ++c)
							{
								if (!bricks[r][c]) continue;
								const int rx = kOriginX + c * (kBrickW + kGap);
								if (bx + kBallR < rx || bx - kBallR > rx + kBrickW) continue;
								bricks[r][c] = 0;
								--bricksLeft;
								removed[r] |= 1u << c;
								spawnSparks(rx + kBrickW / 2, ry + kBrickH / 2, kRowColors[r]);
								addScore(kRowPts[r]);
								hudDirty = true;
								const float overlapL = (bx + kBallR) - rx;
								const float overlapR = (rx + kBrickW) - (bx - kBallR);
								const float overlapT = (by + kBallR) - ry;
								const float overlapB = (ry + kBrickH) - (by - kBallR);
								if (min(overlapL, overlapR) < min(overlapT, overlapB)) vx = -vx;
								else vy = -vy;
								hit = true;
								break;
							}
						}
					}

				}

				// Stage clear -> next stage
				if (bricksLeft <= 0)
				{
					++stage;
					addScore(100);
					softGlow(0x664810, 420);
					resetBricks();
					resetBall();
					rebuild=true;
					return;
				}

				// Missed ball
				if (by - kBallR > kH)
				{
					--lives;
					hudDirty = true;
					softGlow(0x781018, lives <= 0 ? 520 : 340);
					if (lives <= 0)
					{
						finishGame();
						return;
					}
					resetBall();
					rebuild=true;
				}
			}
		}

		void frame(unsigned steps)
		{
			if(!launched && oldPadX==padX) return;
			// Only erase the last displayed state, even when physics catches up.
			for(int i=0;i<kTrailLen;i++) clearRect(trailX[i]-3,trailY[i]-3,7,7);
			clearRect(oldBx-5,oldBy-5,10,10);
			for(auto &s:sparks) if(s.life) clearRect(s.ox-2,s.oy-2,5,5);
			if(padX!=oldPadX) clearRect(oldPadX,kPadY,kPadW,kPadH);
			oldPadX=padX;
			rebuild=hudDirty=false;
			for(auto &mask:removed)mask=0;
			while(steps-- && !gameOver && !rebuild) advance();
			if(rebuild){
				for(auto &s:sparks)s.life=0;
				redrawFull();
				return;
			}
			for(int r=0;r<kRows;++r) if(removed[r])
				for(int c=0;c<kCols;++c) if(removed[r]&(1u<<c))drawBrick(r,c,true);
			drawPaddle(padX);
			markDirty(padX,kPadY,kPadW,kPadH);
			for(auto &s:sparks) if(s.life) {
				s.ox=int(s.x); s.oy=int(s.y);
				if(s.oy<=kHudH+2){s.life=0;continue;}
				box(s.ox-1,s.oy-1,3,3,0,s.c);
				markDirty(s.ox-2,s.oy-2,5,5);
			}
			// Draw trail & ball
			if (launched)
			{
				for (int i = kTrailLen - 1; i >= 0; --i)
				{
					const int r = max(1, kBallR - 1 - i);
					dot(trailX[i], trailY[i], r, kCyan, 120 - i * 32);
					markDirty(trailX[i] - r - 1, trailY[i] - r - 1, r * 2 + 2, r * 2 + 2);
				}
			}
			oldBx = int(bx);
			oldBy = int(by);
			dot(oldBx, oldBy, kBallR, kIvory);
			markDirty(oldBx - kBallR - 1, oldBy - kBallR - 1, kBallR * 2 + 2, kBallR * 2 + 2);

			if (hudDirty) drawHud(true);
		}
	}

	// =========================================================================
	// Game 2: Star Fighter (Auto-Fire Shoot 'Em Up, Silent & Flicker-Free)
	// =========================================================================
	namespace Ddg
	{
		constexpr int kShipY = 206;
		constexpr int kMaxEnemies = 7, kMaxBullets = 12, kMaxEBullets = 6, kMaxStars = 2, kMaxSparks = 12, kBgStars = 24;

		struct Enemy
		{
			float x, y, vx, vy;
			int ox, oy;
			uint8_t r, hp;
			bool fighter; // true=enemy plane, false=asteroid
			bool active;
		};
		struct Bullet { float x, y, vy; int ox, oy; bool active; };
		struct Pickup { float x, y, vy; int ox, oy; bool active; };
		struct Spark { float x, y, vx, vy; int ox, oy; uint8_t life; Color c; };
		struct BgStar { int16_t x, y; uint8_t bright; };

		Enemy enemies[kMaxEnemies];
		Bullet bullets[kMaxBullets];
		Bullet eBullets[kMaxEBullets];
		Pickup pickups[kMaxStars];
		Spark sparks[kMaxSparks];
		BgStar bgStars[kBgStars];

		int shipX = kW / 2, oldShipX = kW / 2;
		uint32_t invulnUntil = 0, twinUntil = 0;
		uint32_t nextFireAt = 0, nextEnemyAt = 0, nextStarAt = 0, nextEnemyFireAt = 0;
		uint8_t flamePhase = 0;

		void initBgStars()
		{
			uint32_t s = 0x51a7c3d1u;
			for (auto &st : bgStars)
			{
				s = s * 1664525u + 1013904223u;
				st.x = 6 + int16_t((s >> 16) % (kW - 12));
				s = s * 1664525u + 1013904223u;
				st.y = kHudH + 6 + int16_t((s >> 16) % (kH - kHudH - 12));
				st.bright = uint8_t(70 + ((s >> 8) % 130));
			}
		}

		void clearSpace(int x, int y, int w, int h)
		{
			if (x < 0) { w += x; x = 0; }
			if (y < kHudH) { h -= (kHudH - y); y = kHudH; }
			if (x + w > kW) w = kW - x;
			if (y + h > kH) h = kH - y;
			if (w <= 0 || h <= 0) return;
			box(x, y, w, h, 0, kBg);
			for (const auto &st : bgStars)
				if (st.x >= x && st.x < x + w && st.y >= y && st.y < y + h)
					box(st.x, st.y, 2, 2, 0, kSoft, st.bright);
		}

		void drawShip(int cx, bool blinkHide, bool twin)
		{
			if (blinkHide) return;
			const Color wingAccent = twin ? kGold : kCyan;
			// Thruster flame
			const int fh = 6 + (flamePhase & 3);
			box(cx - 3, kShipY + 10, 6, fh, 2, wingAccent, 190);
			box(cx - 1, kShipY + 10, 2, fh - 2, 1, kIvory);
			// Wings
			box(cx - 11, kShipY + 2, 22, 7, 2, 0x30507a);
			box(cx - 12, kShipY + 3, 4, 9, 1, wingAccent);
			box(cx + 8, kShipY + 3, 4, 9, 1, wingAccent);
			// Fuselage
			box(cx - 5, kShipY - 8, 10, 18, 4, kIvory);
			box(cx - 3, kShipY - 12, 6, 7, 3, wingAccent);
			// Cockpit
			box(cx - 2, kShipY - 5, 4, 7, 2, 0x102848);
			box(cx - 1, kShipY - 4, 2, 3, 1, kCyan);
		}

		void drawEnemyPlane(int cx, int cy)
		{
			// Downward-facing neon pink enemy fighter
			box(cx - 11, cy - 5, 22, 6, 2, 0x5c2448);
			box(cx - 12, cy - 7, 4, 7, 1, kPink);
			box(cx + 8, cy - 7, 4, 7, 1, kPink);
			box(cx - 5, cy - 8, 10, 15, 4, kPink);
			box(cx - 3, cy + 5, 6, 5, 2, kOrange);
			box(cx - 2, cy - 3, 4, 5, 1, 0x1a0d24);
		}

		void drawRock(int cx, int cy, int r)
		{
			dot(cx, cy, r, kPurple, 215);
			dot(cx, cy, r - 2, 0x3b3152);
			dot(cx - r / 3, cy - r / 4, max(2, r / 4), 0x261f38);
			dot(cx + r / 4, cy + r / 3, max(1, r / 5), 0x261f38);
			dot(cx - r / 3, cy - r / 3, max(1, r / 6), 0x6f5a8c);
		}

		void drawPickup(int cx, int cy)
		{
			star(cx, cy, 8, kGold, 255);
			dot(cx, cy, 2, kIvory);
		}

		void spawnSparks(int cx, int cy, Color col)
		{
			int spawned = 0;
			for (auto &s : sparks)
			{
				if (s.life) continue;
				const float ang = spawned * 1.25f + 0.3f;
				s.x = float(cx); s.y = float(cy);
				s.ox = cx; s.oy = cy;
				s.vx = cosf(ang) * 2.4f;
				s.vy = sinf(ang) * 2.4f;
				s.life = 7;
				s.c = col;
				if (++spawned >= 5) break;
			}
		}

		void spawnPlayerBullet(int x, int y)
		{
			for (auto &b : bullets)
			{
				if (b.active) continue;
				b.x = float(x);
				b.y = float(y);
				b.ox = x;
				b.oy = y;
				b.vy = -7.2f;
				b.active = true;
				break;
			}
		}

		void spawnEnemyBullet(int x, int y, float vy)
		{
			for (auto &b : eBullets)
			{
				if (b.active) continue;
				b.x = float(x);
				b.y = float(y);
				b.ox = x;
				b.oy = y;
				b.vy = vy;
				b.active = true;
				break;
			}
		}

		void paintActors()
		{
			const bool twin=gameTime<twinUntil;
			for(auto &s:sparks) if(s.life){
				s.ox=int(s.x); s.oy=int(s.y);
				if(s.oy<=kHudH+2){s.life=0;continue;}
				box(s.ox-1,s.oy-1,3,3,0,s.c);
				markDirty(s.ox-2,s.oy-2,5,5);
			}
			for(const auto &b:bullets) if(b.active){
				box(b.ox-1,b.oy-4,3,9,1,twin?kGold:kCyan);
				box(b.ox,b.oy-3,1,5,0,kIvory);
				markDirty(b.ox-2,b.oy-5,5,11);
			}
			for(const auto &b:eBullets) if(b.active){
				dot(b.ox,b.oy,3,kOrange); dot(b.ox,b.oy,1,kIvory);
				markDirty(b.ox-3,b.oy-3,7,7);
			}
			for(const auto &pk:pickups) if(pk.active){
				drawPickup(pk.ox,pk.oy);
				markDirty(pk.ox-9,pk.oy-9,19,19);
			}
			for(const auto &e:enemies) if(e.active){
				if(e.fighter)drawEnemyPlane(e.ox,e.oy);
				else drawRock(e.ox,e.oy,e.r);
				int pad=e.r+3;
				markDirty(e.ox-pad,e.oy-pad,2*pad,2*pad);
			}
			drawShip(shipX, gameTime<invulnUntil && ((gameTime/90)&1), twin);
			markDirty(shipX-14,kShipY-14,28,34);
			oldShipX=shipX;
		}

		void redrawFull()
		{
			clearSpace(0,kHudH,kW,kH-kHudH);
			drawHud(false);
			paintActors();
			marks.count=0;
			Ui::invalidate();
		}

		void init()
		{
			score = 0;
			lives = 3;
			stage = 1;
			paused = false;
			gameOver = false;
			newBestFlag = false;
			shipX = oldShipX = kW / 2;
			invulnUntil = 0;
			twinUntil = 0;
			const uint32_t now = gameTime;
			nextFireAt = now + 180;
			nextEnemyAt = now + 450;
			nextEnemyFireAt = now + 1500;
			nextStarAt = now + 4200;
			for (auto &e : enemies) e.active = false;
			for (auto &b : bullets) b.active = false;
			for (auto &b : eBullets) b.active = false;
			for (auto &pk : pickups) pk.active = false;
			for (auto &s : sparks) s.life = 0;
			initBgStars();
			redrawFull();
		}

		void moveShip(int step)
		{
			shipX = constrain(shipX + step * 16, 16, kW - 16);
		}

		bool damageShip(uint32_t nowMs)
		{
			--lives;
			spawnSparks(shipX, kShipY, kPink);
			softGlow(0x781018, lives <= 0 ? 520 : 340);
			if (lives <= 0)
			{
				finishGame();
				return true;
			}
			invulnUntil = nowMs + 1200;
			return false;
		}

		bool hudDirty;
		void advance(uint32_t nowMs)
		{
			++flamePhase;
			const bool twin = nowMs < twinUntil;
			const float diff = min(2.2f, float(score) / 450.f);

			// Auto-fire player lasers
			if (nowMs >= nextFireAt)
			{
				if (twin)
				{
					spawnPlayerBullet(shipX - 9, kShipY - 8);
					spawnPlayerBullet(shipX + 9, kShipY - 8);
				}
				else
				{
					spawnPlayerBullet(shipX, kShipY - 14);
				}
				nextFireAt = nowMs + (twin ? 190 : 220);
			}

			// Spawn enemy planes & asteroids
			if (nowMs >= nextEnemyAt)
			{
				for (auto &e : enemies)
				{
					if (e.active) continue;
					e.fighter = (esp_random() % 10) < 6; // 60% enemy fighters, 40% asteroids
					e.r = e.fighter ? 12 : uint8_t(10 + (esp_random() % 2) * 3);
					e.hp = e.fighter ? 1 : 2;
					e.x = float(e.r + 8 + (esp_random() % (kW - 2 * (e.r + 8))));
					e.y = float(kHudH + e.r + 2);
					e.ox = int(e.x);
					e.oy = int(e.y);
					e.vx = e.fighter ? (float(int(esp_random() % 5) - 2) * 0.35f) : 0.f;
					e.vy = (e.fighter ? 1.55f : 1.35f) + diff * 0.65f + float(esp_random() % 6) * 0.12f;
					e.active = true;
					break;
				}
				nextEnemyAt = nowMs + uint32_t(max(360.f, 880.f - diff * 190.f));
			}

			// Occasional enemy fighter shot
			if (nowMs >= nextEnemyFireAt)
			{
				for (auto &e : enemies)
				{
					if (e.active && e.fighter && e.y > kHudH + 14 && e.y < 140)
					{
						spawnEnemyBullet(int(e.x), int(e.y) + 10, 3.2f + diff * 0.5f);
						break;
					}
				}
				nextEnemyFireAt = nowMs + uint32_t(max(850.f, 1750.f - diff * 300.f));
			}

			// Spawn golden star powerup (+50 score + 5s twin laser)
			if (nowMs >= nextStarAt)
			{
				for (auto &pk : pickups)
				{
					if (pk.active) continue;
					pk.x = float(20 + (esp_random() % (kW - 40)));
					pk.y = float(kHudH + 10);
					pk.ox = int(pk.x);
					pk.oy = int(pk.y);
					pk.vy = 1.9f;
					pk.active = true;
					break;
				}
				nextStarAt = nowMs + 5500 + (esp_random() % 2500);
			}

			for(auto &s:sparks) if(s.life){s.x+=s.vx; s.y+=s.vy; --s.life;}

			// Update player bullets
			for (auto &b : bullets)
			{
				if (!b.active) continue;

				b.y += b.vy;
				if (b.y < kHudH + 4) { b.active = false; continue; }

				// Check hit against enemies
				bool hit = false;
				for (auto &e : enemies)
				{
					if (!e.active) continue;
					if (fabsf(b.x - e.x) < e.r + 3.f && fabsf(b.y - e.y) < e.r + 5.f)
					{
						b.active = false;
						hit = true;
						if (e.hp > 1)
						{
							--e.hp;
							spawnSparks(int(b.x), int(b.y), kIvory);
						}
						else
						{

							spawnSparks(int(e.x), int(e.y), e.fighter ? kPink : kPurple);
							e.active = false;
							addScore(e.fighter ? 30 : 20);
							hudDirty = true;
						}
						break;
					}
				}
				if (hit) continue;

				b.ox = int(b.x);
				b.oy = int(b.y);

			}

			// Update pickups
			for (auto &pk : pickups)
			{
				if (!pk.active) continue;

				pk.y += pk.vy;
				if (pk.y > kH + 10) { pk.active = false; continue; }
				if (fabsf(pk.x - shipX) < 18.f && fabsf(pk.y - kShipY) < 18.f)
				{
					pk.active = false;
					addScore(50);
					twinUntil = nowMs + 5000;
					hudDirty = true;
					softGlow(0x554010, 260);
					spawnSparks(shipX, kShipY - 8, kGold);
					continue;
				}
				pk.ox = int(pk.x);
				pk.oy = int(pk.y);

			}

			// Update enemy bullets
			for (auto &b : eBullets)
			{
				if (!b.active) continue;

				b.y += b.vy;
				if (b.y > kH - 2) { b.active = false; continue; }
				if (nowMs >= invulnUntil && fabsf(b.x - shipX) < 11.f && fabsf(b.y - kShipY) < 11.f)
				{
					b.active = false;
					hudDirty = true;
					if (damageShip(nowMs)) return;
					continue;
				}
				b.ox = int(b.x);
				b.oy = int(b.y);

			}

			// Update enemies
			for (auto &e : enemies)
			{
				if (!e.active) continue;

				e.x += e.vx;
				if (e.x < e.r + 6) { e.x = float(e.r + 6); e.vx = fabsf(e.vx); }
				if (e.x > kW - e.r - 6) { e.x = float(kW - e.r - 6); e.vx = -fabsf(e.vx); }
				e.y += e.vy;
				if (e.y - e.r > kH) { e.active = false; continue; }

				if (nowMs >= invulnUntil)
				{
					const float dx = e.x - shipX;
					const float dy = e.y - kShipY;
					const float hitR = e.r + 8.5f;
					if (dx * dx + dy * dy < hitR * hitR)
					{
						e.active = false;
						hudDirty = true;
						if (damageShip(nowMs)) return;
						continue;
					}
				}
				e.ox = int(e.x);
				e.oy = int(e.y);

			}

		}

		void erase(int x,int y,int w,int h){
			clearSpace(x,y,w,h);
			markDirty(x,y,w,h);
		}

		void frame(unsigned steps)
		{
			erase(oldShipX-14,kShipY-14,28,34);
			for(auto &s:sparks) if(s.life)erase(s.ox-2,s.oy-2,5,5);
			for(auto &b:bullets) if(b.active)erase(b.ox-2,b.oy-5,5,11);
			for(auto &b:eBullets) if(b.active)erase(b.ox-3,b.oy-3,7,7);
			for(auto &pk:pickups) if(pk.active)erase(pk.ox-9,pk.oy-9,19,19);
			for(auto &e:enemies) if(e.active){
				int pad=e.r+3;
				erase(e.ox-pad,e.oy-pad,2*pad,2*pad);
			}
			hudDirty=false;
			while(steps-- && !gameOver){
				gameTime+=kFrameMs;
				advance(gameTime);
			}
			paintActors();
			if(hudDirty)drawHud();
		}
	}
}

void start(Mode m, uint16_t best)
{
	mode = m;
	bestScore = best;
	bestDirty = false;
	lastTick = millis();
	gameTime=0;
	marks.count=0;
	Ui::settle();
	if (mode == Breakout) Brk::init();
	else if (mode == Dodge) Ddg::init();
}

void stop()
{
	mode = None;
	paused = false;
	gameOver = false;
	fxDur = 0;
}

bool active() { return mode != None; }
Mode current() { return mode; }
uint16_t best() { return bestScore; }

bool consumeNewBest(uint16_t &outBest)
{
	if (!bestDirty) return false;
	bestDirty = false;
	outBest = bestScore;
	return true;
}

void turn(int step)
{
	if (mode == None || paused || gameOver) return;
	if (mode == Breakout) Brk::movePaddle(step);
	else if (mode == Dodge) Ddg::moveShip(step);
}

void click()
{
	if (mode == None) return;
	if (gameOver)
	{
		gameTime=0;
		lastTick=millis();
		if (mode == Breakout) Brk::init();
		else if (mode == Dodge) Ddg::init();
		return;
	}
	if (mode == Breakout && !Brk::launched && !paused)
	{
		Brk::launched = true;
		Brk::clearRectRaw(100, 148, 120, 28);
		Ui::invalidate(100, 148, 120, 28);
		return;
	}
	paused = !paused;
	if (paused)
	{
		drawOverlay("暂停", nullptr, "单击继续 · 长按退出");
		marks.submit();
	}
	else
	{
		lastTick = millis();
		if (mode == Breakout) Brk::redrawFull();
		else if (mode == Dodge) Ddg::redrawFull();
	}
}

bool ended(){return gameOver;}

void tick(uint32_t nowMs)
{
	if (mode == None || paused || gameOver) return;
	const uint32_t elapsed=nowMs-lastTick;
	if(elapsed<kFrameMs)return;
	// Fixed simulation clock. Pause freezes both motion and power-up timers.
	// Limit catch-up after a stall to avoid an unbounded burst of collision work.
	const unsigned steps=min<uint32_t>(4,elapsed/kFrameMs);
	lastTick=nowMs-elapsed%kFrameMs;
	if(mode==Breakout) Brk::frame(steps);
	else Ddg::frame(steps);
	if(gameOver){
		char sub[32];
		snprintf(sub,sizeof(sub),"SCORE %u  BEST %u",unsigned(score),unsigned(bestScore));
		drawOverlay(newBestFlag?"新纪录!":"游戏结束",sub,"单击重开 · 长按退出");
	}
	marks.submit();
}

bool effectActive(uint32_t nowMs, uint32_t &rgb)
{
	if (!fxDur) return false;
	const uint32_t elapsed = nowMs - fxStart;
	if (elapsed >= fxDur) { fxDur = 0; return false; }
	const uint32_t scale = ((fxDur - elapsed) * 255u) / fxDur;
	const uint32_t r = (((fxColor >> 16) & 0xffu) * scale) >> 8;
	const uint32_t g = (((fxColor >> 8) & 0xffu) * scale) >> 8;
	const uint32_t b = ((fxColor & 0xffu) * scale) >> 8;
	rgb = (r << 16) | (g << 8) | b;
	return true;
}
}
