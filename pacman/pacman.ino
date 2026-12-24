// ============================================================
//  E-OS PACMAN — Moduler mimari
//  Setup, loop, state machine ve global degiskenler
// ============================================================

#include "Config.h"
#include "Player.h"
#include "Ghosts.h"
#include "Renderer.h"
#include "Input.h"

// ============================================================
//  Global degisken tanimlari
// ============================================================
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite canvas = TFT_eSprite(&tft);
bool soundEnabled = true;
bool showFps = false;
int currentFps = 0;

Actor pac;
Ghost ghosts[NUM_GHOSTS];
uint8_t gameMap[ROWS][COLS];

int score = 0;
int highScore = 0;
bool newRecord = false; // Bu oyunda rekor asildi mi
int lives = 3;
int dotsLeft = 0;
int level = 1;
int joyCenterX = ADC_CENTER;
int joyCenterY = ADC_CENTER;
uint32_t stateTimer = 0;
uint32_t soundEndTime = 0;
GameState state = TITLE;
PacmanButton buttonA, buttonB, buttonC, buttonJoy;
uint32_t pauseStarted = 0;
uint32_t pausedTotal = 0;   // Pause'da gecen toplam sure; Inky'nin saati bunu saymaz

void saveBestIfRecord() {
    if (score > highScore) {
        newRecord = true; // Ara kayittan sonra da korunur
        highScore = score;
        osSaveHighScore("hs_pacman", highScore);
    }
}

void enterGameMenu() {
    saveBestIfRecord();
    state = TITLE;
}

void resumeGame(uint32_t now) {
    for (int i = 0; i < NUM_GHOSTS; i++) {
        if (ghosts[i].mode == GHOST_SCARED)
            ghosts[i].scaredUntil += now - pauseStarted;
    }
    pausedTotal += now - pauseStarted;
    state = PLAYING;
    playSound(NOTE_D5, 40);
}

// ============================================================
//  OS Wrapper fonksiyonlari
// ============================================================
void playSound(uint16_t freq, uint32_t dur) {
    osPlaySoundManual(freq, dur, soundEnabled, soundEndTime);
}

void returnToOS() {
    saveBestIfRecord();
    osReturnToOS(tft, false);
}

// ============================================================
//  resetActors — Pacman ve hayaletleri baslangica koy
// ============================================================
void resetActors() {
    pac.x = 9 * TILE + HALF_TILE;
    pac.y = 11 * TILE + HALF_TILE;
    pac.dx = -1; pac.dy = 0;
    pac.ndx = -1; pac.ndy = 0;
    pac.speed = PAC_BASE_SPEED + (level * PAC_SPEED_PER_LV);

    uint16_t ghostColors[] = {COL_GHOST_RED, COL_GHOST_PINK, COL_GHOST_CYAN};
    for (int i = 0; i < NUM_GHOSTS; i++) {
        ghosts[i].a.x = (8 + i) * TILE + HALF_TILE;
        ghosts[i].a.y = 7 * TILE + HALF_TILE;
        ghosts[i].a.dx = (i == 1) ? 1 : -1;
        ghosts[i].a.dy = 0;
        ghosts[i].a.speed = GHOST_BASE_SPEED + (level * GHOST_SPEED_PER_LV);
        ghosts[i].type = i;
        ghosts[i].mode = GHOST_CHASE;
        ghosts[i].scaredUntil = 0;
        ghosts[i].color = ghostColors[i];
        ghosts[i].lastTileC = -1;
        ghosts[i].lastTileR = -1;
    }
}

// ============================================================
//  resetLevel — Bolumu veya tum oyunu sifirla
//  fullReset: true ise skor/can/level sifirlanir (yeni oyun)
// ============================================================
void resetLevel(bool fullReset) {
    if (fullReset) {
        score = 0;
        newRecord = false;
        lives = 3;
        level = 1;
    }

    if (fullReset || dotsLeft == 0) {
        dotsLeft = 0;
        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                gameMap[r][c] = MAP_TEMPLATE[r][c];
                if (gameMap[r][c] == CELL_DOT || gameMap[r][c] == CELL_POWER) dotsLeft++;
            }
        }
    }

    resetActors();
    state = READY;
    stateTimer = millis();
}

// ============================================================
//  setup — E-OS baslatma sablonu
// ============================================================
void setup() {
    // 1) Buzzer sustur
    osInitBuzzer();

    // 2) OLED kapat (acilis flicker onleme)
    Wire.begin(I2C_SDA, I2C_SCL);
    osOLEDOff();

    // 3) Boot partition OS'e yonlendir
    const esp_partition_t *os_part = esp_ota_get_next_update_partition(NULL);
    if (os_part) esp_ota_set_boot_partition(os_part);

    // 4) Buton pinleri
    osInitButtons();

    // 5) NVS ayarlari yukle
    soundEnabled = osLoadSoundSetting(true);
    Preferences prefs;
    if (prefs.begin("os", true)) {
        showFps = prefs.getBool("show_fps", false);
        prefs.end();
    }
    highScore = osLoadHighScore("hs_pacman", 0);

    // 6) SPI baslat
    SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI, -1);

    // 7) Dev Tools
    initDevTools(tft);

    // 8) TFT baslat
    tft.init();
    tft.setRotation(1);
    tft.startWrite();
    tft.writecommand(0x36);
    tft.writedata(0xA0);
    tft.endWrite();
    setScreenshotMode(SCR_RGB_SWAP);
    tft.setSwapBytes(true);
    tft.fillScreen(TFT_BLACK);

    // 9) Canvas sprite (double buffer)
    canvas.setColorDepth(16);
    if (!canvas.createSprite(SCR_W, SCR_H)) {
        tft.setTextColor(TFT_RED);
        tft.setCursor(8, 50); tft.print("Canvas memory error");
        tft.setCursor(8, 65); tft.print("[C] OS Menu");
        while (true) {
            if (digitalRead(BTN_C) == LOW) returnToOS();
            delay(10);
        }
    }

    // 10) Joystick kalibrasyon: kol birakilana kadar bekle (C: OS)
    bool warn = false;
    while (analogRead(JOY_X) < 1400 || analogRead(JOY_X) > 2600 ||
           analogRead(JOY_Y) < 1400 || analogRead(JOY_Y) > 2600) {
        if (!warn) {
            tft.fillScreen(TFT_BLACK);
            tft.setTextColor(TFT_RED); tft.setTextSize(1);
            tft.setCursor(23, 60); tft.print("RELEASE JOYSTICK!");
            warn = true;
        }
        if (digitalRead(BTN_C) == LOW) returnToOS();
        delay(50);
    }
    if (warn) { tft.fillScreen(TFT_BLACK); delay(300); }
    osCalibrateJoystick(joyCenterX, joyCenterY);

    uint32_t inputNow = millis();
    buttonA.reset(digitalRead(BTN_A), inputNow);
    buttonB.reset(digitalRead(BTN_B), inputNow);
    buttonC.reset(digitalRead(BTN_C), inputNow);
    buttonJoy.reset(digitalRead(JOY_SW), inputNow);

    // 11) Rastgele tohum
    randomSeed(analogRead(JOY_Y) ^ (analogRead(JOY_X) << 8) ^ micros());
}

// ============================================================
//  loop — Ana oyun dongusu (60 FPS delta-time)
// ============================================================
void loop() {
    // Ton sure kontrolu
    uint32_t now = millis();
    osUpdateSound(soundEndTime);
    buttonA.update(digitalRead(BTN_A), now);
    buttonB.update(digitalRead(BTN_B), now);
    buttonC.update(digitalRead(BTN_C), now);
    buttonJoy.update(digitalRead(JOY_SW), now);

    // Delta-time + 60 FPS frame kilidi
    static uint32_t lastFrame = 0;
    float dt = (now - lastFrame) / 1000.0f;
    if (dt > DT_CAP) dt = DT_CAP;
    if (dt < FRAME_SEC) return;
    lastFrame = now;

    // 1 saniyelik FPS sayaci
    static uint32_t fpsTimer = 0;
    static uint32_t fpsFrames = 0;
    fpsFrames++;
    if (now - fpsTimer >= 1000) {
        currentFps = fpsFrames * 1000 / (now - fpsTimer);
        fpsFrames = 0;
        fpsTimer = now;
    }

    bool pressA = buttonA.takePress();
    bool pressB = buttonB.takePress();
    bool pressC = buttonC.takePress();
    bool pressJoy = buttonJoy.takePress();

    if (state == PLAYING && pressJoy) {
        state = PAUSE;
        pauseStarted = now;
        playSound(NOTE_G4, 50);
        pressA = pressB = pressC = pressJoy = false;
    }

    // ============================================================
    //  STATE: TITLE — Baslik/acilis ekrani
    // ============================================================
    if (state == TITLE) {
        canvas.fillSprite(COL_BG);

        canvas.setTextSize(2);
        canvas.setTextColor(COL_TITLE_SHADOW);
        canvas.setCursor(45, 11);
        canvas.print("PACMAN");
        canvas.setTextColor(TFT_YELLOW);
        canvas.setCursor(44, 10);
        canvas.print("PACMAN");

        bool mouthOpen = (millis() / 200) % 2 == 0;
        canvas.fillCircle(80, 50, 15, COL_PAC);
        if (mouthOpen) canvas.fillTriangle(80, 50, 100, 35, 100, 65, TFT_BLACK);

        canvas.setTextSize(1);
        canvas.setTextColor(TFT_WHITE);
        canvas.setCursor(10, 95);
        canvas.print("[A] Start");

        canvas.setTextColor(COL_LIGHTGREY);
        canvas.setCursor(90, 95);
        canvas.print("[C] OS Menu");

        canvas.setTextColor(TFT_GREEN);
        canvas.setCursor(10, 110);
        canvas.print("[JOY] Move");

        canvas.setTextColor(TFT_YELLOW);
        char best[18];
        snprintf(best, sizeof(best), "Best: %d", highScore);
        int bestX = 92;
        int maxX = SCR_W - 2 - canvas.textWidth(best);
        if (bestX > maxX) bestX = maxX;   // Uzun rekor sag kenari tasmasin
        canvas.setCursor(bestX, 110);
        canvas.print(best);

        checkScreenshot(canvas);
        canvas.pushSprite(0, 0);
        if (pressA) {
            playSound(NOTE_E5, 50);
            resetLevel(true);
        }
        else if (pressC) {
            returnToOS();
        }
        return;
    }

    // ============================================================
    //  STATE: GAMEOVER / WIN — Sonuc ekrani
    // ============================================================
    if (state == GAMEOVER || state == WIN) {
        canvas.fillSprite(TFT_BLACK);

        // Ortak OS game-over/win ekrani; rozet yalniz rekor asildiysa
        char scoreText[16], bestText[16];
        snprintf(scoreText, sizeof(scoreText), "%d", score);
        snprintf(bestText, sizeof(bestText), "%d", highScore);
        OsStat rows[2] = {
            { "Score", scoreText, TFT_WHITE, TFT_YELLOW },
            { "Best",  bestText,  TFT_WHITE, TFT_GREEN  },
        };
        osDrawGameOver(canvas, state == WIN, rows, 2,
                       newRecord ? "NEW BEST!" : nullptr);

        checkScreenshot(canvas);
        canvas.pushSprite(0, 0);
        if (pressA) {
            playSound(NOTE_D5, 50);
            resetLevel(true);
        }
        else if (pressB) {
            enterGameMenu();
        }
        else if (pressC) {
            returnToOS();
        }
        return;
    }

    // ============================================================
    //  STATE: READY — "HAZIR!" geri sayim sonra PLAYING
    // ============================================================
    if (state == READY) {
        drawMap(); drawHUD();
        drawPacman(pac.x, pac.y, pac.dx, pac.dy);
        for (int i = 0; i < NUM_GHOSTS; i++) drawGhost(ghosts[i]);
        canvas.setTextColor(TFT_YELLOW); canvas.setTextSize(1);
        canvas.setCursor(65, 80); canvas.print("READY!");
        checkScreenshot(canvas);
        canvas.pushSprite(0, 0);
        if (now - stateTimer > READY_DURATION) state = PLAYING;
        return;
    }

    // ============================================================
    //  STATE: DYING — Pacman olum animasyonu
    // ============================================================
    if (state == DYING) {
        drawMap(); drawHUD();
        int r = 3 - (int)((now - stateTimer) / DYING_STEP);
        if (r > 0) canvas.fillCircle(pac.x, pac.y + MAP_Y, r, COL_PAC);
        checkScreenshot(canvas);
        canvas.pushSprite(0, 0);
        if (now - stateTimer > DYING_DURATION) {
            lives--;
            if (lives <= 0) {
                saveBestIfRecord();
                state = GAMEOVER;
                playSound(NOTE_E3, 120);
            } else {
                resetActors();
                state = READY;
                stateTimer = now;
            }
        }
        return;
    }

    // ============================================================
    //  STATE: PLAYING — Aktif oynanis
    // ============================================================
    if (state == PLAYING) {
        applyPacmanInput();
        movePacman(dt);

        int pc = (int)pac.x / TILE;
        int pr = (int)pac.y / TILE;
        if (pr >= 0 && pr < ROWS && pc >= 0 && pc < COLS) {
            if (gameMap[pr][pc] == CELL_DOT) {
                gameMap[pr][pc] = CELL_EMPTY; score += 10; dotsLeft--;
                playSound(NOTE_E5, 20);
            } else if (gameMap[pr][pc] == CELL_POWER) {
                gameMap[pr][pc] = CELL_EMPTY; score += 50; dotsLeft--;
                playSound(NOTE_G5, 40);
                for (int i = 0; i < NUM_GHOSTS; i++) {
                    if (ghosts[i].mode != GHOST_EATEN) {
                        ghosts[i].mode = GHOST_SCARED;
                        ghosts[i].scaredUntil = now + SCARED_DURATION;
                    }
                }
            }
        }

        if (dotsLeft == 0) {
            level++;
            if (lives < 5) lives++;   // Seviye gecisinde +1 can (max 5)
            resetLevel(false);
            return;
        }

        for (int i = 0; i < NUM_GHOSTS; i++) {
            moveGhost(ghosts[i], dt);

            // Tunel agzinda mesafe ekran sarmasi uzerinden olculur
            float ddx = abs(pac.x - ghosts[i].a.x);
            if (ddx > SCR_W / 2) ddx = SCR_W - ddx;
            if (ddx < 5.0f && abs(pac.y - ghosts[i].a.y) < 5.0f) {
                if (ghosts[i].mode == GHOST_SCARED) {
                    ghosts[i].mode = GHOST_EATEN;
                    score += 200;
                    playSound(NOTE_D5, 40);
                } else if (ghosts[i].mode == GHOST_CHASE) {
                    state = DYING;
                    stateTimer = now;
                    playSound(NOTE_G3, 150);
                    break;
                }
            }
        }

        drawMap(); drawHUD();
        drawPacman(pac.x, pac.y, pac.dx, pac.dy);
        for (int i = 0; i < NUM_GHOSTS; i++) drawGhost(ghosts[i]);
        checkScreenshot(canvas);
        canvas.pushSprite(0, 0);
        return;
    }

    // ============================================================
    //  STATE: PAUSE — Duraklatilmis, karartma + menu
    // ============================================================
    if (state == PAUSE) {
        drawMap(); drawHUD();
        drawPacman(pac.x, pac.y, pac.dx, pac.dy);
        for (int i = 0; i < NUM_GHOSTS; i++) drawGhost(ghosts[i]);

        // Ortak OS pause kutusu (EN metin, pac-man sarisi vurgu)
        osDrawPause(canvas, TFT_YELLOW);

        checkScreenshot(canvas);
        canvas.pushSprite(0, 0);

        if (now - pauseStarted < PAUSE_LOCK_MS) return;
        if (pressA || pressJoy) {
            resumeGame(now);
        }
        else if (pressB) {
            enterGameMenu();
        }
        else if (pressC) {
            returnToOS();
        }
        return;
    }
}
