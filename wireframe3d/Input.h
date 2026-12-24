#pragma once
#include <Arduino.h>

// Retain each debounced press until the next game frame.
// Ilk kenar hemen kabul edilir, sonraki 20 ms titresim sayilir. Iki ayri ornek
// beklemek, OLED gonderilen uzun karelerde kisa basislari kaybettiriyordu.
struct WireframeButton {
    int stable = HIGH;
    uint32_t changedMs = 0;
    bool pending = false;

    void reset(int value, uint32_t now) {
        stable = value;
        changedMs = now;
        pending = false;
    }

    void update(int value, uint32_t now) {
        if (value == stable || now - changedMs < 20) return;
        stable = value;
        changedMs = now;
        if (stable == LOW) pending = true;
    }

    bool takePress() {
        bool pressed = pending;
        pending = false;
        return pressed;
    }
};
