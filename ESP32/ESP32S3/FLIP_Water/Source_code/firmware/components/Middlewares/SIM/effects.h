#pragma once
#include "sim_manager.h"
typedef struct {
    uint8_t r, g, b;
} pixel_t;
// Input is the column-major FLIP density image. Output is row-major.
const pixel_t *effects_frame(frame_input_t input, const float *grid);
