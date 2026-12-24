#pragma once
#include "sim_manager.h"
#include <stdbool.h>

typedef enum { NO_EVENT, COLOR, BRIGHTNESS, NEXT_MODE } action_t;
typedef struct {
    bool raw, held, long_sent, pending;
    uint32_t edge, press, release;
} button_t;

typedef struct {
    uint32_t first, last, blocked;
    bool high, waiting, cooldown;
} taps_t;

action_t button_read(button_t *b, bool down, uint32_t now);
bool double_tap(taps_t *t, float impulse, uint32_t now);
bool settings_valid(settings_t s);
void apply_action(settings_t *s, action_t action);
