#pragma once

#include "Config.h"

// CP0 is the start/finish line at the top of the track. All cars must visit
// CP1..CP7 before returning to CP0 to complete a lap.
inline Vec2 trackPoint(float rad) {
    float wob = TRK_WOB(rad);
    return {MAP_W / 2.0f + (MAP_W / 2.0f - 26) * wob * cosf(rad),
            MAP_H / 2.0f + (MAP_H / 2.0f - 26) * wob * sinf(rad)};
}

inline bool advanceCheckpoint(const Racer& racer, int& nextCP, int& lap) {
    const Checkpoint& cp = checkpoints[nextCP];
    float dx = racer.x - cp.x;
    float dy = racer.y - cp.y;
    if (dx * dx + dy * dy >= cp.radius * cp.radius) return false;

    bool completedLap = (nextCP == 0);
    nextCP = (nextCP + 1) % NUM_CHECKPOINTS;
    if (completedLap) ++lap;
    return completedLap;
}

// Pist merkezine gore aci farki, -PI..PI (+ = a, b noktasinin ilerisinde)
inline float trackAngleDiff(float ax, float ay, float bx, float by) {
    float d = atan2f(ay - MAP_H / 2.0f, ax - MAP_W / 2.0f) - atan2f(by - MAP_H / 2.0f, bx - MAP_W / 2.0f);
    if (d > M_PI)  d -= 2.0f * M_PI;
    if (d < -M_PI) d += 2.0f * M_PI;
    return d;
}

// Arac pist yonunun tersine mi gidiyor
inline bool isWrongWay(const Racer& r) {
    if (r.speed < 3.0f) return false;
    float a = atan2f(r.y - MAP_H / 2.0f, r.x - MAP_W / 2.0f);
    Vec2 p = trackPoint(a - 0.05f), q = trackPoint(a + 0.05f);
    return cosf(r.angle - atan2f(q.y - p.y, q.x - p.x)) < -0.5f;
}

// Siradaki checkpoint alinmadan yanindan gecildi mi. missed: onceki karenin sonucu;
// oyuncu ona dogru geri donerken uyari surer, checkpoint'in gerisine gecince silinir.
inline bool isCheckpointMissed(const Racer& r, int nextCP, bool wrongWay, bool missed) {
    float d = trackAngleDiff(r.x, r.y, checkpoints[nextCP].x, checkpoints[nextCP].y);
    if (missed) return d > 0.0f && d < 2.4f;
    return !wrongWay && d > 0.30f && d < 1.0f;
}

inline int checkpointProgress(int nextCP) {
    return nextCP == 0 ? NUM_CHECKPOINTS : nextCP;
}

// Siralama olcutu: tur -> checkpoint ilerlemesi -> siradaki checkpoint'e uzaklik.
inline bool isAhead(const Racer& a, int aLap, int aCP,
                    const Racer& b, int bLap, int bCP) {
    if (aLap != bLap) return aLap > bLap;
    int aProgress = checkpointProgress(aCP);
    int bProgress = checkpointProgress(bCP);
    if (aProgress != bProgress) return aProgress > bProgress;
    const Checkpoint& cp = checkpoints[bCP];
    float ax = a.x - cp.x, ay = a.y - cp.y;
    float bx = b.x - cp.x, by = b.y - cp.y;
    return ax * ax + ay * ay < bx * bx + by * by;
}

inline int racePosition(const Racer& player, int playerLap, int playerNextCP,
                        const Racer* aiCars, const int* aiLap, const int* aiCP) {
    int pos = 1;
    for (int i = 0; i < NUM_AI; ++i) {
        if (isAhead(aiCars[i], aiLap[i], aiCP[i], player, playerLap, playerNextCP)) ++pos;
    }
    return pos;
}
