#include "control.h"
#include "effects.h"
#include "panel_config.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void gestures(void) {
    for (int k = 0; k < 3; ++k) {
        button_t b = {0};
        int actions = 0;
        for (uint32_t t = 0; t < 2200; t += 10) {
            bool down =
                t < 10 || (t >= 50 && t < (k == 2 ? 1500 : 150)) || (k == 1 && t >= 300 && t < 400);
            action_t a = button_read(&b, down, t);
            if (a) {
                ++actions;
                assert((int)a == k + 1);
            }
        }
        assert(actions == 1);
    }
    taps_t taps = {0};
    int hits = 0;
    for (int t = 0; t < 2000; t += 20)
        hits += double_tap(&taps, (t == 100 || t == 340) ? 1 : 0, t);
    assert(hits == 1);
    for (int t = 2000; t < 4000; t += 20)
        assert(!double_tap(&taps, t % 160 == 0 ? 1 : 0, t));
    settings_t s = {0};
    for (int i = 0; i < MODE_COUNT; ++i) {
        apply_action(&s, COLOR);
        apply_action(&s, BRIGHTNESS);
        apply_action(&s, NEXT_MODE);
        assert(settings_valid(s));
    }
    assert(s.mode == OCEAN);
    s.mode = 255;
    assert(!settings_valid(s));
}

int main(void) {
    gestures();
    float grid[256] = {0};
    frame_input_t in = {.gy = 1};
    for (int x = 0; x < 16; ++x)
        for (int y = 8; y < 16; ++y)
            grid[x * 16 + y] = 18;
    const pixel_t *p = effects_frame(in, grid);
    assert(p[8 * 16 + 4].g > p[15 * 16 + 4].g && !p[0].b);
    in.gy = -1;
    for (int i = 0; i < 256; ++i)
        grid[i] = i % 16 < 8 ? 18 : 0;
    p = effects_frame(in, grid);
    assert(p[7 * 16 + 4].g > p[4].g && !p[255].b);
    for (int m = 0; m <= SAND; ++m) {
        in.settings.mode = m;
        for (int t = 0; t < 600; ++t) {
            in.settings.palette = t % 3;
            in.gx = sinf(t * .04f);
            in.gy = cosf(t * .04f);
            in.shake = t % 100 < 30;
            p = effects_frame(in, grid);
            int lit = 0;
            for (int i = 0; i < 256; ++i) {
                assert(p[i].r <= 20 && p[i].g <= 20 && p[i].b <= 20);
                lit += !!(p[i].r || p[i].g || p[i].b);
            }
            if (m == SAND) assert(lit == 102);
        }
    }
    puts("PASS gestures, settings, inverted depth, 4200 frames, RGB caps, grain conservation");
}
