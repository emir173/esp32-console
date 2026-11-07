#pragma once

#include <Arduino.h>
#include <math.h>
#include "hardware_config.h"

// Include the game's Config.h first; it supplies DIR_UP/RIGHT/DOWN/LEFT.

// ============================================================
//  Advanced Joystick Processor
//  4 improvements over the original EMA + hysteresis pipeline:
//
//    1. Radial Deadzone       — sqrt(jx^2 + jy^2) circular gate
//    2. Dynamic EMA Alpha     — flick=1.0 / stable=0.1 adaptive
//    3. Four-Way Gating       — atan2() with angular hysteresis
//    4. Auto-Center Drift     — silent background recalibration
// ============================================================

namespace JoySettings {
    constexpr int   DEADZONE_RADIUS    = 350;
    constexpr int   DEADZONE_RELEASE_RADIUS = 300;
    constexpr float EMA_ALPHA_MIN      = 0.10f;
    constexpr float EMA_ALPHA_MAX      = 1.00f;
    constexpr int   FLICK_THRESHOLD    = 350;
    constexpr float CONE_HALF_ANGLE    = 45.0f;
    constexpr float CONE_DEAD_DEG      = 5.0f;
    constexpr unsigned long DIR_COOLDOWN_MS      = 60;
    constexpr unsigned long AUTO_CAL_IDLE_MS     = 5000;
    constexpr unsigned long AUTO_CAL_INTERVAL_MS = 500;
    constexpr int   AUTO_CAL_MAX_DRIFT = 200;

    static_assert(DEADZONE_RELEASE_RADIUS > 0 &&
                  DEADZONE_RELEASE_RADIUS < DEADZONE_RADIUS,
                  "Joystick release radius must be positive and below the entry radius");
}

// Radians -> degrees (ESP32 Arduino.h already #defines RAD_TO_DEG)
constexpr float JOY_RAD2DEG = 180.0f / 3.14159265358979323846f;

struct JoystickProcessor {

    // ---- Center calibration ----
    int centerX, centerY;          // current (drift-adjusted) center
    int origCenterX, origCenterY;  // startup values (safety limit)

    // ---- EMA filter state ----
    float emaX, emaY;
    float alpha;                   // current adaptive alpha

    // ---- Auto-center drift ----
    unsigned long lastActiveMs;    // last time stick was deflected
    unsigned long lastCalCheckMs;  // last calibration step

    // ---- Direction state ----
    int currentDir;                // -1 = deadzone
    int prevDir;                   // caller-owned state for edge detection
    unsigned long lastDirChangeMs; // cooldown timer

    // ---- Init with startup calibration values ----
    void init(int cx, int cy) {
        centerX = cx;
        centerY = cy;
        origCenterX = cx;
        origCenterY = cy;
        reset();
    }

    // ---- Reset filter + direction (new game / state change) ----
    void reset() {
        unsigned long now = millis();
        emaX = 0.0f;
        emaY = 0.0f;
        alpha = JoySettings::EMA_ALPHA_MIN;
        currentDir = -1;
        prevDir = -1;
        lastActiveMs = now;
        lastCalCheckMs = now;
        lastDirChangeMs = now;
    }

    // ---- Main update: read -> filter -> deadzone -> angle -> direction ----
    // Enter at DEADZONE_RADIUS, release below DEADZONE_RELEASE_RADIUS.
    // The band between them retains the current active/neutral state.
    int update() {
        unsigned long now = millis();

        int rawX = analogRead(JOY_X) - centerX;
        int rawY = analogRead(JOY_Y) - centerY;
        const float deadzoneSq = (float)JoySettings::DEADZONE_RADIUS * JoySettings::DEADZONE_RADIUS;
        // Raw activity must also stop calibration while the filter catches up.
        if ((float)rawX * rawX + (float)rawY * rawY >= deadzoneSq) {
            lastActiveMs = now;
        }

        // ====== 2. Dynamic EMA Alpha (Adaptive Smoothing) ======
        float deltaX = (float)rawX - emaX;
        float deltaY = (float)rawY - emaY;
        float flickMag = sqrtf(deltaX * deltaX + deltaY * deltaY);

        float t = flickMag / (float)JoySettings::FLICK_THRESHOLD;
        if (t > 1.0f) t = 1.0f;
        alpha = JoySettings::EMA_ALPHA_MIN + (JoySettings::EMA_ALPHA_MAX - JoySettings::EMA_ALPHA_MIN) * t;

        emaX = alpha * (float)rawX + (1.0f - alpha) * emaX;
        emaY = alpha * (float)rawY + (1.0f - alpha) * emaY;

        // ====== 1. Radial Deadzone (Pythagorean) ======
        float mag = sqrtf(emaX * emaX + emaY * emaY);

        const int releaseOrEntryRadius = currentDir == -1
            ? JoySettings::DEADZONE_RADIUS
            : JoySettings::DEADZONE_RELEASE_RADIUS;
        if (mag < (float)releaseOrEntryRadius) {
            currentDir = -1;
        } else {
            lastActiveMs = now;

            // ====== 3. Four-Way Gating (atan2 — 4 equal cones) ======
            float angle = atan2f(emaY, emaX) * JOY_RAD2DEG;
            float absAngle = fabsf(angle);

            int newDir;
            if (currentDir == -1) {
                newDir = coneExact(absAngle, angle);
            } else {
                newDir = coneHysteresis(absAngle, angle);
            }

            // A fresh deflection must register immediately. Only changes
            // between active directions are subject to the cooldown.
            if (newDir != currentDir) {
                if (currentDir == -1 || now - lastDirChangeMs >= JoySettings::DIR_COOLDOWN_MS) {
                    currentDir = newDir;
                    lastDirChangeMs = now;
                }
            }
        }

        // ====== 4. Auto-Center Drift Calibration ======
        updateAutoCenter(now, mag);

        return currentDir;
    }

    int coneExact(float absAngle, float angle) const {
        if (absAngle < JoySettings::CONE_HALF_ANGLE) {
            return DIR_RIGHT;
        } else if (absAngle < 3.0f * JoySettings::CONE_HALF_ANGLE) {
            return (angle > 0.0f) ? DIR_DOWN : DIR_UP;
        } else {
            return DIR_LEFT;
        }
    }

    int coneHysteresis(float absAngle, float angle) const {
        const float inner = JoySettings::CONE_HALF_ANGLE - JoySettings::CONE_DEAD_DEG;
        const float outer = JoySettings::CONE_HALF_ANGLE + JoySettings::CONE_DEAD_DEG;
        const float farInner = 3.0f * JoySettings::CONE_HALF_ANGLE - JoySettings::CONE_DEAD_DEG;
        const float farOuter = 3.0f * JoySettings::CONE_HALF_ANGLE + JoySettings::CONE_DEAD_DEG;

        // Retain only the current direction's expanded cone. A boundary
        // between two other directions must never keep an unrelated direction.
        if ((currentDir == DIR_RIGHT && absAngle <= outer) ||
            (currentDir == DIR_LEFT && absAngle >= farInner) ||
            (currentDir == DIR_DOWN && angle >= inner && angle <= farOuter) ||
            (currentDir == DIR_UP && angle <= -inner && angle >= -farOuter)) {
            return currentDir;
        }
        return coneExact(absAngle, angle);
    }

    void updateAutoCenter(unsigned long now, float currentMag) {
        // The radial hysteresis band may still represent an active gesture.
        if (currentDir != -1) return;
        if (currentMag >= (float)JoySettings::DEADZONE_RADIUS) return;
        if (now - lastActiveMs < JoySettings::AUTO_CAL_IDLE_MS) return;
        if (now - lastCalCheckMs < JoySettings::AUTO_CAL_INTERVAL_MS) return;
        lastCalCheckMs = now;

        long sumX = 0, sumY = 0;
        for (int i = 0; i < 4; i++) {
            int sampleX = analogRead(JOY_X);
            int sampleY = analogRead(JOY_Y);
            float dx = (float)(sampleX - centerX);
            float dy = (float)(sampleY - centerY);
            const float deadzoneSq = (float)JoySettings::DEADZONE_RADIUS * JoySettings::DEADZONE_RADIUS;
            // Never calibrate a deflection hidden by EMA or averaging.
            if (dx * dx + dy * dy >= deadzoneSq) {
                lastActiveMs = now;
                return;
            }
            sumX += sampleX;
            sumY += sampleY;
        }
        int avgX = sumX / 4;
        int avgY = sumY / 4;

        // Accept only small drift around the startup calibration. A sustained
        // partial deflection farther away must not pull the center toward it.
        if (abs(avgX - origCenterX) > JoySettings::AUTO_CAL_MAX_DRIFT ||
            abs(avgY - origCenterY) > JoySettings::AUTO_CAL_MAX_DRIFT) return;

        int oldCenterX = centerX;
        int oldCenterY = centerY;

        if (avgX > centerX && centerX < origCenterX + JoySettings::AUTO_CAL_MAX_DRIFT)
            centerX++;
        else if (avgX < centerX && centerX > origCenterX - JoySettings::AUTO_CAL_MAX_DRIFT)
            centerX--;

        if (avgY > centerY && centerY < origCenterY + JoySettings::AUTO_CAL_MAX_DRIFT)
            centerY++;
        else if (avgY < centerY && centerY > origCenterY - JoySettings::AUTO_CAL_MAX_DRIFT)
            centerY--;

        // EMA contains offsets from center; rebase it when that center moves.
        emaX -= (float)(centerX - oldCenterX);
        emaY -= (float)(centerY - oldCenterY);
    }
};
