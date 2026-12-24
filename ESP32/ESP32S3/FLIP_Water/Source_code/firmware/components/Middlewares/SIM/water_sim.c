#include "water_sim.h"

#include <math.h>
#include <stdint.h>

#include "effects.h"
#include "flip.h"
#include "panel_config.h"
#include "rgb.h"

#define W PANEL_WIDTH
#define H PANEL_HEIGHT
#define LED_COUNT PANEL_LED_COUNT

#define SIM_FPS 30

#define LED_VAL_MAX_I PANEL_LED_VALUE_MAX
#define LED_VAL_MAX_F ((float)PANEL_LED_VALUE_MAX)
#define LED_LEVELS (LED_VAL_MAX_I + 1)

#define PAL_N 6
#define PALETTE_COUNT 3

typedef struct {
    uint8_t r, g, b;
} rgb8_t;

static rgb8_t s_pal_lut[PALETTE_COUNT][LED_LEVELS];
static uint8_t s_lut_ready[PALETTE_COUNT];

static const rgb8_t PALETTES[PALETTE_COUNT][PAL_N] = {
    {
        {0, 0, 0},
        {102, 255, 255},
        {0, 255, 255},
        {0, 204, 255},
        {0, 153, 255},
        {0, 102, 255},
    },
    {
        {0, 0, 0},
        {255, 153, 255},
        {255, 102, 255},
        {255, 51, 204},
        {255, 51, 153},
        {255, 0, 102},
    },
    {
        {0, 0, 0},
        {20, 255, 30},
        {15, 255, 20},
        {10, 255, 10},
        {5, 255, 5},
        {0, 255, 0},
    },
};

static inline rgb8_t lerp_rgb(rgb8_t a, rgb8_t b, float t) {
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }

    rgb8_t o;
    o.r = (uint8_t)lrintf((float)a.r + ((float)b.r - (float)a.r) * t);
    o.g = (uint8_t)lrintf((float)a.g + ((float)b.g - (float)a.g) * t);
    o.b = (uint8_t)lrintf((float)a.b + ((float)b.b - (float)a.b) * t);
    return o;
}

static void build_palette_lut(uint8_t pal_idx) {
    const rgb8_t *pal = PALETTES[pal_idx];

    for (int lv = 0; lv < LED_LEVELS; lv++) {
        float t = (LED_VAL_MAX_F > 0.0f) ? ((float)lv / LED_VAL_MAX_F) : 0.0f;
        float p = t * (float)(PAL_N - 1);
        int i0 = (int)p;
        int i1 = (i0 + 1 < PAL_N) ? (i0 + 1) : i0;
        float ft = p - (float)i0;

        rgb8_t c = lerp_rgb(pal[i0], pal[i1], ft);
        uint8_t m = c.r;
        if (c.g > m) {
            m = c.g;
        }
        if (c.b > m) {
            m = c.b;
        }

        if (m > 0) {
            float k = (float)lv / (float)m;
            c.r = (uint8_t)lrintf((float)c.r * k);
            c.g = (uint8_t)lrintf((float)c.g * k);
            c.b = (uint8_t)lrintf((float)c.b * k);
        } else {
            c.r = 0;
            c.g = 0;
            c.b = 0;
        }

        s_pal_lut[pal_idx][lv] = c;
    }

    s_lut_ready[pal_idx] = 1;
}

static inline float grid_get(const float *grid, int x, int y) { return grid[x * H + y]; }

void water_frame(FlipFluid *f, frame_input_t in, int pressure) {
    static float grid[LED_COUNT];

    if (in.settings.mode != SAND) {
        float speed = in.settings.mode == HONEY ? 0.40f : in.settings.mode == LAVA ? 0.65f : 1.0f;
        float ratio = in.settings.mode == HONEY ? 0.15f : in.settings.mode == LAVA ? 0.5f : 0.9f;
        flip_set_solver_quality(f, 1, pressure, ratio);
        flip_step(f, speed / SIM_FPS, in.gx, in.gy);
        flip_get_led_grid(f, grid);
    }
    uint8_t palette = in.settings.palette;
    if (in.settings.mode == CLASSIC) {
        if (!s_lut_ready[palette]) build_palette_lut(palette);
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                int lv = (int)(grid_get(grid, x, y) + 0.5f);
                if (lv < 0 || lv >= LED_LEVELS) lv = 0;
                rgb8_t c = s_pal_lut[palette][lv];
                rgb_set(panel_led_index(x, y), c.r, c.g, c.b);
            }
        }
    } else {
        const pixel_t *pixels = effects_frame(in, grid);
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                pixel_t c = pixels[y * W + x];
                rgb_set(panel_led_index(x, y), c.r, c.g, c.b);
            }
        }
    }
}
