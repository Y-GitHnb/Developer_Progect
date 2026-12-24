#include "effects.h"
#include "panel_config.h"
#include <math.h>
#include <stdbool.h>
#include <string.h>

#define W PANEL_WIDTH
#define H PANEL_HEIGHT
#define N PANEL_LED_COUNT
#define MAXV PANEL_LED_VALUE_MAX

static pixel_t pixels[N];
static uint8_t grains[N], foam[N], previous[N];
static uint32_t seed = 173, frame;
static float up_x, up_y = -1, energy;

static unsigned rnd(void) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static int cell(int x, int y) { return x >= 0 && x < W && y >= 0 && y < H ? y * W + x : -1; }

static pixel_t mix(pixel_t a, pixel_t b, float t) {
    t = fminf(1, fmaxf(0, t));
    return (pixel_t){a.r + (b.r - a.r) * t + .5f, a.g + (b.g - a.g) * t + .5f,
                     a.b + (b.b - a.b) * t + .5f};
}

static pixel_t tint(pixel_t c, int palette) {
    if (palette == 1) return (pixel_t){c.b, c.r, c.g};
    if (palette == 2) return (pixel_t){c.g, c.b, c.r};
    return c;
}

static void sand(frame_input_t in, bool reset) {
    if (reset) {
        for (int i = 0; i < N; ++i)
            grains[i] = i < N * 2 / 5 ? 1 + rnd() % 4 : 0;
    }
    // Scan from the downhill edge so each grain moves at most once.
    bool horizontal = fabsf(in.gx) > fabsf(in.gy);
    int dx = horizontal ? (in.gx > 0 ? 1 : -1) : 0;
    int dy = horizontal ? 0 : (in.gy > 0 ? 1 : -1);
    int side = (horizontal ? in.gy : in.gx) >= 0 ? 1 : -1;
    float slope = fabsf(horizontal ? in.gy : in.gx);
    if (hypotf(in.gx, in.gy) > .08f) {
        for (int k = 0; k < N; ++k) {
            int x = dx > 0 ? W - 1 - k % W : k % W;
            int y = dy > 0 ? H - 1 - k / W : k / W;
            int i = y * W + x;
            if (!grains[i]) continue;
            int first = slope < .08f ? (rnd() & 1 ? 1 : -1) : side;
            int moves[3] = {0, first, -first};
            if (rnd() % 100 < slope * 100) {
                moves[0] = first;
                moves[1] = 0;
            }
            for (int j = 0; j < 3; ++j) {
                int d = moves[j];
                int dest = cell(x + dx + (horizontal ? 0 : d), y + dy + (horizontal ? d : 0));
                if (dest >= 0 && !grains[dest]) {
                    grains[dest] = grains[i];
                    grains[i] = 0;
                    break;
                }
            }
        }
    }
    const pixel_t colors[] = {{0}, {19, 6, 0}, {17, 12, 1}, {9, 2, 14}, {0, 9, 14}};
    for (int i = 0; i < N; ++i)
        pixels[i] = tint(colors[grains[i]], in.settings.palette);
}

typedef struct {
    float x, y, vx, vy;
    int life;
    bool bubble;
} particle_t;
static particle_t particles[16];

static void spawn(int x, int y, bool bubble) {
    for (unsigned i = 0; i < 16; ++i) {
        if (particles[i].life) continue;
        float spread = ((int)(rnd() % 17) - 8) * .025f;
        particles[i] = (particle_t){
            x, y, .58f * up_x - spread * up_y, .58f * up_y + spread * up_x, bubble ? 85 : 17, bubble};
        break;
    }
}

static void animate(const float *grid, int palette) {
    for (int i = 0; i < 16; ++i) {
        particle_t *p = &particles[i];
        if (!p->life) continue;
        --p->life;
        if (p->bubble) {
            p->vx = .17f * up_x + .03f * sinf((frame + i) * .4f);
            p->vy = .17f * up_y;
        } else {
            p->vx -= .075f * up_x;
            p->vy -= .075f * up_y;
        }
        p->x += p->vx;
        p->y += p->vy;
        int x = lroundf(p->x), y = lroundf(p->y);
        int index = cell(x, y);
        if (index < 0 || (grid[x * H + y] > 4) != p->bubble) {
            p->life = 0;
            continue;
        }
        pixels[index] = tint(p->bubble ? (pixel_t){4, 14, 17} : (pixel_t){8, 19, 20}, palette);
    }
}

// Each ramp runs from deep water to the free surface. The FLIP grid
// already includes density gamma correction; avoid applying it twice.
static const pixel_t ramps[6][2] = {{{0, 0, 6}, {0, 18, 20}}, {{2, 0, 6}, {13, 3, 20}},
                                    {{5, 0, 0}, {20, 8, 0}},  {{6, 1, 0}, {20, 14, 1}},
                                    {{0, 3, 1}, {1, 20, 5}},  {{0, 2, 5}, {0, 18, 12}}};

const pixel_t *effects_frame(frame_input_t in, const float *grid) {
    static int last = -1;
    int mode = in.settings.mode, pal = in.settings.palette;
    bool reset = last != mode;
    last = mode;
    ++frame;
    if (reset) {
        memset(particles, 0, sizeof particles);
        memset(foam, 0, sizeof foam);
        memset(previous, 0, sizeof previous);
        energy = 0;
    }
    if (mode == SAND) {
        sand(in, reset);
        return pixels;
    }
    float mag = hypotf(in.gx, in.gy);
    if (mag > .08f) {
        up_x = -in.gx / mag;
        up_y = -in.gy / mag;
    }
    energy = fmaxf(energy * .94f, fminf(1, in.shake));
    memset(pixels, 0, sizeof pixels);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            int i = y * W + x;
            float v = grid[x * H + y];
            bool fresh = !previous[i];
            previous[i] = v > 4;
            if (foam[i]) --foam[i];
            if (v <= 2) continue;
            // Cast toward air, not toward the screen top. A solid wall is
            // never counted as a foam-producing free surface.
            int depth = 8;
            for (int d = 1; d <= 8; ++d) {
                int a = x + lroundf(up_x * d), b = y + lroundf(up_y * d);
                if (cell(a, b) < 0) break;
                if (grid[a * H + b] <= 4) {
                    depth = d - 1;
                    break;
                }
            }
            float t = 1 - depth / 8.f;
            pixel_t c = mix(ramps[mode][0], ramps[mode][1], t * t);
            if (mode == GLOW) c = mix(c, (pixel_t){8, 20, 12}, energy);
            if (mode == STARS && rnd() % 200 == 0) foam[i] = 12;
            if (mode == LAVA || mode == HONEY) {
                if (!depth) c = mix(c, (pixel_t){20, 17, 4}, .5f);
            } else if (mode != STARS) {
                bool wall = x == 0 || x == W - 1 || y == 0 || y == H - 1;
                if (!depth && ((fresh && !reset && wall) || rnd() % 100 < energy * 28)) {
                    foam[i] = 18;
                    if (energy > .28f && rnd() % 4 == 0) spawn(x, y, false);
                }
                if (depth > 2 && v > 10 && rnd() % (mode == SODA ? 360 : 3200) == 0) spawn(x, y, true);
            }
            if (foam[i]) c = mix(c, (pixel_t){18, 20, 20}, foam[i] / 14.f);
            pixels[i] = tint(mix((pixel_t){0}, c, v / (MAXV * .50f)), pal);
        }
    animate(grid, pal);
    return pixels;
}
