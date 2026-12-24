#pragma once
// ============================================================
//  Ghosts.h — Hayalet yapisi ve AI hareket mantigi
// ============================================================

#include "Config.h"
#include "Player.h"

// ============================================================
//  Ghost — Hayalet yapisi
//  type:  Blinky(chase), Pinky(oncelmeli), Inky(karisik)
//  mode:  chase (kovar), scared (kacar), eaten (eve doner)
// ============================================================
struct Ghost {
    Actor a;
    int type;
    int mode;
    uint32_t scaredUntil;
    uint16_t color;
    int lastTileC;
    int lastTileR;
};

extern Ghost ghosts[NUM_GHOSTS];

// Hayalet kafesinin ici (2x2); kapisi ustte, 7. satirda
inline bool inCage(int c, int r) { return c >= 9 && c <= 10 && r >= 8 && r <= 9; }

// ============================================================
//  moveGhost — Hayaletin AI hareket mantigi
//  Kare merkezlerinde hedefe en kisa mesafe secilir.
//  Geri donus (180°) yasaktir.
//
//  CHASE:  tip'e gore hedef (Blinky/Pinky/Inky); kafesteyse once kapidan cikar, geri girmez
//  SCARED: rastgele kacar
//  EATEN:  eve (9,9) doner, varinca chase'e gecer
// ============================================================
inline void moveGhostStep(Ghost &g, float dt) {
    int cx = ((int)g.a.x / TILE) * TILE + HALF_TILE;
    int cy = ((int)g.a.y / TILE) * TILE + HALF_TILE;
    int curC = cx / TILE;
    int curR = cy / TILE;

    if (abs(g.a.x - cx) <= SNAP_TOLERANCE && abs(g.a.y - cy) <= SNAP_TOLERANCE) {
        if (g.lastTileC != curC || g.lastTileR != curR) {
            // Oyuncu kafese girerse kapi kurali kalkar; kafes siginak olmasin
            const bool doorRule = !inCage((int)pac.x / TILE, (int)pac.y / TILE);
            g.lastTileC = curC;
            g.lastTileR = curR;
            g.a.x = cx; g.a.y = cy;

            int bestDx = g.a.dx, bestDy = g.a.dy;
            float minDist = 99999.0f;
            int tc = 0, tr = 0;

            // Hedef belirle
            if (g.mode == GHOST_EATEN) {
                tc = 9; tr = 9;
                if (((int)g.a.x / TILE) == 9 && ((int)g.a.y / TILE) == 9) g.mode = GHOST_CHASE;
            } else if (g.mode == GHOST_SCARED) {
                tc = random(0, COLS); tr = random(0, ROWS);
            } else {
                if (g.type == GHOST_TYPE_BLINKY) {
                    tc = (int)pac.x / TILE; tr = (int)pac.y / TILE;
                } else if (g.type == GHOST_TYPE_PINKY) {
                    tc = ((int)pac.x / TILE) + pac.dx * 3;
                    tr = ((int)pac.y / TILE) + pac.dy * 3;
                } else if (((millis() - pausedTotal) / 3000) % 2 == 0) {
                    // Inky: 3 sn oyuncuyu kovalar, 3 sn sol ust koseye yonelir
                    tc = (int)pac.x / TILE; tr = (int)pac.y / TILE;
                } else {
                    tc = 1; tr = 1;
                }
                // Oyuncu kafesin altindayken iceride donup durmasin
                if (doorRule && inCage(curC, curR)) { tc = curC; tr = 0; }
            }

            // 4 yonu dene
            int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            bool foundMove = false;
            for (int i = 0; i < 4; i++) {
                int dx = dirs[i][0]; int dy = dirs[i][1];
                if (dx == -g.a.dx && dy == -g.a.dy && (g.a.dx != 0 || g.a.dy != 0)) continue;
                int nc = ((int)g.a.x / TILE) + dx;
                int nr = ((int)g.a.y / TILE) + dy;
                if (isWall(nc, nr)) continue;
                if (doorRule && g.mode == GHOST_CHASE && inCage(nc, nr) && !inCage(curC, curR)) continue;
                float dist = sq(nc - tc) + sq(nr - tr);
                if (dist < minDist) {
                    minDist = dist;
                    bestDx = dx; bestDy = dy;
                    foundMove = true;
                }
            }
            if (!foundMove) {
                bestDx = -g.a.dx; bestDy = -g.a.dy;
                if (isWall(curC + bestDx, curR + bestDy)) bestDx = bestDy = 0;
            }
            g.a.dx = bestDx; g.a.dy = bestDy;
        }
    }

    float spd = g.a.speed;
    if (g.mode == GHOST_SCARED) spd *= SCARED_SPEED_MUL;
    if (g.mode == GHOST_EATEN)  spd *= EATEN_SPEED_MUL;

    g.a.x += g.a.dx * spd * dt;
    g.a.y += g.a.dy * spd * dt;
    if (g.a.x < 0) g.a.x += SCR_W;
    if (g.a.x >= SCR_W) g.a.x -= SCR_W;
}

inline void moveGhost(Ghost &g, float dt) {
    // Sure koridor ortasinda da biter; uint32 millis tasmasina dayanir.
    if (g.mode == GHOST_SCARED && (int32_t)(millis() - g.scaredUntil) >= 0)
        g.mode = GHOST_CHASE;
    float maxSpeed = g.a.speed * EATEN_SPEED_MUL;
    if (maxSpeed <= 0 || dt <= 0) return;
    while (dt > 0) {
        float step = fminf(dt, MOVE_STEP / maxSpeed);
        moveGhostStep(g, step);
        dt -= step;
    }
}
