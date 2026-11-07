#pragma once
#include "Config.h"

// DOOM'a yerel gecis korumasi; oyun ici tekrar/cooldown davranisini degistirmez.
static uint8_t doomBlockedButtons = 0;
static bool doomWeaponButtonWasReleased = true;
static const int doomButtonPins[] = {BTN_A, BTN_B, BTN_C, BTN_D, JOY_SW};

inline void blockHeldDoomButtons() {
    doomBlockedButtons = 0;
    for (int i = 0; i < 5; ++i)
        if (!digitalRead(doomButtonPins[i])) doomBlockedButtons |= (1u << i);
    doomWeaponButtonWasReleased = true;
}

// digitalRead gibi: true=birakildi. Her okumada tum tuslarin birakilisini izle.
inline bool doomButtonReleased(int pin) {
    bool released = true;
    for (int i = 0; i < 5; ++i) {
        bool rawReleased = digitalRead(doomButtonPins[i]);
        if (rawReleased) doomBlockedButtons &= ~(1u << i);
        if (doomButtonPins[i] == pin)
            released = rawReleased || (doomBlockedButtons & (1u << i));
    }
    return released;
}
