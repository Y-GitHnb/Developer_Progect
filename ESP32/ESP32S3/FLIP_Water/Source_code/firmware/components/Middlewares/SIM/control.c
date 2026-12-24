#include "control.h"

action_t button_read(button_t *b, bool down, uint32_t now) {
    if (down != b->raw) {
        b->raw = down;
        b->edge = now;
    }
    if (b->held != down && now - b->edge >= 30) {
        b->held = down;
        if (down) {
            b->press = now;
            b->long_sent = false;
        } else if (!b->long_sent) {
            if (b->pending) {
                b->pending = false;
                return BRIGHTNESS;
            }
            b->release = now;
            b->pending = true;
        }
    }
    if (b->held && !b->long_sent && now - b->press >= 1000) {
        b->long_sent = true;
        b->pending = false;
        return NEXT_MODE;
    }
    if (b->pending && !b->held && now - b->release >= 300) {
        b->pending = false;
        return COLOR;
    }
    return NO_EVENT;
}

// Require two short, isolated accelerometer impulses with a quiet gap.
// Reject continuous shaking and wait for the second tap to settle.
bool double_tap(taps_t *t, float impulse, uint32_t now) {
    if (t->cooldown && now - t->blocked >= 1000) t->cooldown = false;
    if (t->cooldown) return false;
    if (impulse > 0.60f && !t->high) {
        t->high = true;
        if (t->waiting || (t->first && now - t->first < 130)) {
            t->cooldown = true;
            t->blocked = now;
            t->waiting = false;
            t->first = 0;
        } else if (t->first && now - t->first <= 420) {
            t->waiting = true;
            t->first = 0;
        } else {
            t->first = now;
        }
        t->last = now;
    }
    if (impulse < 0.20f) t->high = false;
    if (t->high && now - t->last > 80) {
        t->waiting = false;
        t->first = 0;
    }
    if (t->waiting && !t->high && now - t->last >= 180) {
        t->waiting = false;
        t->cooldown = true;
        t->blocked = now;
        return true;
    }
    return false;
}

bool settings_valid(settings_t s) { return s.mode < MODE_COUNT && s.palette < 3 && s.brightness < 4; }

void apply_action(settings_t *s, action_t action) {
    if (action == NEXT_MODE) {
        s->mode = (s->mode + 1) % MODE_COUNT;
        s->palette = 0;
    } else if (action == COLOR) {
        s->palette = (s->palette + 1) % 3;
    } else if (action == BRIGHTNESS) {
        s->brightness = (s->brightness + 1) % 4;
    }
}
