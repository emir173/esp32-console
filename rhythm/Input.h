#pragma once
#include <Arduino.h>

// Poll every loop; retain a debounced press until the next rendered frame.
struct RhythmButton {
    int raw = HIGH;
    int stable = HIGH;
    uint32_t changedMs = 0;
    uint32_t pressMs = 0;      // son basisin ilk goruldugu an
    bool pending = false;

    void reset(int value, uint32_t now) {
        raw = stable = value;
        changedMs = now;
        pressMs = now;
        pending = false;
    }

    void update(int value, uint32_t now) {
        if (value != raw) {
            raw = value;
            changedMs = now;
        }
        if (stable != raw && now - changedMs >= 8) {
            stable = raw;
            if (stable == LOW) {
                pending = true;
                pressMs = changedMs;
            }
        }
    }

    bool takePress() {
        bool pressed = pending;
        pending = false;
        return pressed;
    }
};
