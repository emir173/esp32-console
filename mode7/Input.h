#pragma once

#include <Arduino.h>

// Ilk kenar hemen kabul edilir, sonraki 20 ms titresim sayilir. Iki ayri ornek
// beklemek, OLED gonderilen uzun karelerde kisa pause basislarini kaybettiriyordu.
struct Mode7Button {
    int stable = HIGH;
    uint32_t changedMs = 0;

    void reset(int value, uint32_t now) {
        stable = value;
        changedMs = now;
    }

    bool update(int value, uint32_t now) {
        if (value == stable || now - changedMs < 20) return false;
        stable = value;
        changedMs = now;
        return stable == LOW;
    }

    bool down() const { return stable == LOW; }
};
