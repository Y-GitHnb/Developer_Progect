#pragma once
#include <stdint.h>

typedef enum { OCEAN, STARS, LAVA, HONEY, GLOW, SODA, SAND, CLASSIC, FIRE, MODE_COUNT } fluid_mode_t;

typedef struct {
    uint8_t mode, palette, brightness;
} settings_t;

typedef struct {
    settings_t settings;
    uint8_t limit;
    float gx, gy, shake;
} frame_input_t;

void sim_start(void);
void sim_update(frame_input_t input);
