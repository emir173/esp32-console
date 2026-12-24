// ============================================================
//  EMİR DOOM V8.0 — MODÜLER REFACTOR
//  Dosyalar: Config.h (sabitler), Renderer.h (çizim),
//            Player.h (oyuncu), Enemies.h (düşman AI)
// ============================================================
#pragma GCC optimize ("O3")
#pragma GCC optimize ("unroll-loops")

#include "Config.h"
#include "Renderer.h"
#include "Input.h"
#include "Player.h"
#include "Enemies.h"

// ════════════════════════════════════════════════════════════
//  GLOBAL NESNE TANIMLARI
// ════════════════════════════════════════════════════════════
TFT_eSPI tft = TFT_eSPI();
U8G2_SH1106_128X64_NONAME_F_SW_I2C oled(U8G2_R0, 9, 8, U8X8_PIN_NONE);

// ════════════════════════════════════════════════════════════
//  TRIPLE BUFFER & RAYCASTING
// ════════════════════════════════════════════════════════════
uint16_t* fb[3];
volatile int8_t fb_render = 0;
volatile int8_t fb_ready = -1;
volatile int8_t fb_display = 1;
SemaphoreHandle_t fb_swap_mutex;
SemaphoreHandle_t displayMutex;

float zBuffer[SW];
float camXTable[SW];

// ════════════════════════════════════════════════════════════
//  TEXTURE ATLAS
// ════════════════════════════════════════════════════════════
uint16_t *tex[MAX_TEX];
bool sdReady = false;

// ════════════════════════════════════════════════════════════
//  MUTEX & HARİTA
// ════════════════════════════════════════════════════════════
SemaphoreHandle_t gameMutex;
uint8_t MAP[MH][MW];

// ════════════════════════════════════════════════════════════
//  SPRITE DİZİSİ
// ════════════════════════════════════════════════════════════
Sprite sprites[NUM_SPRITES];

// ════════════════════════════════════════════════════════════
//  OYUNCU & KAMERA
// ════════════════════════════════════════════════════════════
float px = 1.5, py = 1.5;
float dirX = 1, dirY = 0;
float planeX = 0, planeY = 0.66;
int joyCenterX = 2048, joyCenterY = 2048;
volatile int joyRawX = 0, joyRawY = 0;

// ════════════════════════════════════════════════════════════
//  ZAMANLAMA & İSTATİSTİK
// ════════════════════════════════════════════════════════════
uint32_t lastFrame = 0, fpsTimer = 0;
int fps = 0, frameCount = 0;
int hp = 100, ammo = 75, armor = 0;
int currentLevel = 1;
bool hasKey = false;

uint32_t fireT = 0, lastDamageTime = 0, sonKullanma = 0;
uint32_t shieldSawTime = 0, lastEnemyFire = 0;
uint32_t shieldStartTime = 0;
bool lastShieldState = false;
uint32_t meleeTimer = 0;

int lastAmmo = -1, lastHp = -1, lastArmor = -1, lastFps = -1;
bool lastInfState = false;

bool soundEnabled = true;
bool showFps = false;   // ayarlardan ("os"/"show_fps") yuklenir

// ════════════════════════════════════════════════════════════
//  OYUN DURUMU & MENÜ
// ════════════════════════════════════════════════════════════
std::atomic<GameState> gameState{STATE_BOOT};
uint16_t *titlePicBuf = nullptr;

int menuSelection = 0;
int levelSelectIdx = 0;
bool inLevelSelect = false;
bool menuDrawn = false;

int weaponType = 0;

int skill = SKILL_NORMAL;        // menüden seçilir, NVS'te "doom"/"skill"
static int savedSkill = SKILL_NORMAL;
bool keyMsgOn = false;
uint32_t keyMsgMs = 0;

// Yalnız oyun başlarken ve seçim değiştiyse yazılır (flash aşınmasın).
static void saveSkill() {
    if (skill == savedSkill) return;
    Preferences prefs;
    if (prefs.begin("doom", false)) { prefs.putUChar("skill", (uint8_t)skill); prefs.end(); }
    savedSkill = skill;
}

// ════════════════════════════════════════════════════════════
//  SEVİYE İSTATİSTİKLERİ (orijinal Doom tarzı intermission)
// ════════════════════════════════════════════════════════════
volatile bool levelDone = false;
int levelItemTotal = 0;

// ════════════════════════════════════════════════════════════
//  KAPI ANİMASYONU & ÇIKIŞ SWITCH'İ
// ════════════════════════════════════════════════════════════
DoorAnim doorAnims[DOOR_ANIM_MAX];
int doorAnimCount = 0;
bool exitPressed = false;
bool elevatorPending = false;
int8_t elevSrcX = 0, elevSrcY = 0;

// startDoorAnim — kapıyı animasyon listesine ekler. Liste doluysa
// eski davranışa düşer (anında açılır) — oyun asla kilitlenmez.
void startDoorAnim(int x, int y) {
    if (doorAnimCount >= DOOR_ANIM_MAX) { MAP[y][x] = 0; return; }
    doorAnims[doorAnimCount].x = (int8_t)x;
    doorAnims[doorAnimCount].y = (int8_t)y;
    doorAnims[doorAnimCount].t = 0.0f;
    doorAnimCount++;
}

// updateDoorAnims — açılan kapıları ilerletir; t>=1'de hücre boşalır.
// TaskEngine'de gameMutex altında çağrılır.
static void updateDoorAnims(float dt) {
    for (int i = 0; i < doorAnimCount; ) {
        doorAnims[i].t += DOOR_OPEN_SPEED * dt;
        if (doorAnims[i].t >= 1.0f) {
            MAP[doorAnims[i].y][doorAnims[i].x] = 0;
            doorAnims[i] = doorAnims[doorAnimCount - 1];
            doorAnimCount--;
        } else i++;
    }
}
uint32_t levelPlayMs = 0;
int totalKills = 0, totalKillTotal = 0;
uint32_t totalTimeMs = 0;

// isMonsterType / isItemType artık Config.h'de (ortak yardımcılar).

// Cesetler haritada kaldığı için (state=1, ANIM_DEAD) kill sayısı sprite
// dizisinden türetilir — oyun mantığındaki 6 ölüm noktasına sayaç gerekmez.
int countLevelMonsters() {
    int n = 0;
    for (int i = 0; i < NUM_SPRITES; i++)
        if (sprites[i].state != 0 && isMonsterType(sprites[i].type)) n++;
    return n;
}

int countLevelKills() {
    int n = 0;
    for (int i = 0; i < NUM_SPRITES; i++)
        if (sprites[i].state != 0 && isMonsterType(sprites[i].type) &&
            (sprites[i].animState == ANIM_DYING || sprites[i].animState == ANIM_DEAD)) n++;
    return n;
}

int countLevelItemsLeft() {
    int n = 0;
    for (int i = 0; i < NUM_SPRITES; i++)
        if (sprites[i].state != 0 && isItemType(sprites[i].type)) n++;
    return n;
}

#ifdef EOS_TEST
// Cihaz testi (tests/cihaz): "durum" komutuna DOOM bilgileri
void eosTestDurum(Print& p) {
    p.printf(" oyun=%d menu=%d secim=%d bolumsec=%d seviye=%d can=%d mermi=%d zirh=%d anahtar=%d "
             "x=%.2f y=%.2f yonx=%.2f yony=%.2f oldurme=%d dusman=%d esya=%d dfps=%d sd=%d zorluk=%d",
             (int)gameState.load(), (int)inLevelSelect, menuSelection, levelSelectIdx, currentLevel,
             hp, ammo, armor, (int)hasKey, px, py, dirX, dirY,
             countLevelKills(), countLevelMonsters(), countLevelItemsLeft(), fps, (int)sdReady, skill);
    // Bot (tests/cihaz/doom_bot.py): en yakin gorunen dusman ve yerdeki anahtar
    float enD = 99.0f, ex = 0, ey = 0, kx = 0, ky = 0;
    for (int i = 0; i < NUM_SPRITES; i++) {
        const Sprite& s = sprites[i];
        if (s.type == ST_KEY && s.state == 1) { kx = s.x; ky = s.y; }
        if (!isMonsterType(s.type) || !isAliveTarget(s)) continue;
        const float dx = s.x - px, dy = s.y - py, d = sqrtf(dx * dx + dy * dy);
        if (d > 0.1f && d < enD && checkLOS(px, py, dx, dy, d)) { enD = d; ex = s.x; ey = s.y; }
    }
    p.printf(" dmes=%.2f dx=%.2f dy=%.2f kx=%.2f ky=%.2f", enD, ex, ey, kx, ky);
}
#endif

// ════════════════════════════════════════════════════════════
//  WRAPPER FONKSİYONLARI (Platform API)
// ════════════════════════════════════════════════════════════
void playSound(uint16_t freq, uint32_t dur) {
    osPlaySound(freq, dur, soundEnabled);
}

void returnToOS() {
    // TaskDisplay'in devam eden SPI aktarımı bitmeden OS ekranına geçme.
    setGameState(STATE_BOOT);
    if (osReturnToOS(tft, false)) return;   // normalde restart; buraya donulmez
    // Donus basarisiz: DOOM menusune dus (BOOT'ta kalirsa TaskEngine kilitlenir).
    // setGameState basili B/C'yi kilitler; menude hemen yeniden denenmez.
    menuDrawn = false;
    inLevelSelect = false;
    setGameState(STATE_MENU);
}

// Yalnızca TaskEngine/setup çağırır; gameMutex tutulurken çağırma.
// Display kilidi, eski kare aktarımının bitmesini garanti eder. Oyun dururken
// bekleyen kareyi sil; resume/asansör sonrası eski sahne geri basılmasın.
void setGameState(GameState state) {
    xSemaphoreTake(displayMutex, portMAX_DELAY);
    if (state != STATE_PLAYING) {
        xSemaphoreTake(fb_swap_mutex, portMAX_DELAY);
        fb_ready = -1;
        xSemaphoreGive(fb_swap_mutex);
    }
    blockHeldDoomButtons();
    gameState.store(state);
    xSemaphoreGive(displayMutex);
}

// ════════════════════════════════════════════════════════════
//  loadLevel — Seviye yükleme: harita + sprite başlatma
// ════════════════════════════════════════════════════════════
void loadLevel(int level) {
    xSemaphoreTake(gameMutex, portMAX_DELAY);
    lastAmmo = -1; lastHp = -1; lastArmor = -1; lastFps = -1; lastInfState = false;
    hasKey = false;
    doorAnimCount = 0;      // yarım kalmış kapı animasyonları temizlenir
    exitPressed = false;    // çıkış switch'i normal haline döner
    elevatorPending = false;
    keyMsgOn = false;
    for (int i = 0; i < NUM_SPRITES; i++) initSprite(i, 0, 0, 0, 0);
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
        if (level == 1)      MAP[y][x] = LEVEL1[y][x];
        else if (level == 2) MAP[y][x] = LEVEL2[y][x];
        else if (level == 3) MAP[y][x] = LEVEL3[y][x];
    }

    if (level == 1) {
        px = 4.5; py = 28.5; dirX = 0; dirY = -1; planeX = 0.66; planeY = 0;
        // E1 HANGAR: baslangic -> zigzag depo (ANAHTAR) -> ana salon -> kuzey
        // kanat -> kilitli cikis. Ambar ile dongu; T(25,20) gizli odayi acar (pusu).
        initSprite(0, 6.5, 25.5, 5, 1); initSprite(1, 3.5, 29.5, 5, 1); initSprite(2, 8.5, 29.5, 15, 1);
        initSprite(3, 2.5, 24.5, ST_LAMP, 1); initSprite(4, 7.5, 27.5, ST_CORPSE, 1); initSprite(5, 2.5, 30.5, 9, 1);
        initSprite(6, 9.5, 30.5, 10, 1); initSprite(7, 7.5, 13.5, 17, 1); initSprite(8, 11.5, 16.5, 17, 1);
        initSprite(9, 3.5, 14.5, 17, 1); initSprite(10, 10.5, 12.5, 5, 1); initSprite(11, 6.5, 16.5, 5, 1);
        initSprite(12, 2.5, 16.5, 11, 1); initSprite(13, 2.5, 13.5, 10, 1); initSprite(14, 12.5, 17.5, 9, 1);
        initSprite(15, 4.5, 17.5, 15, 1); initSprite(16, 8.5, 14.5, ST_CORPSE, 1); initSprite(17, 12.5, 12.5, ST_LAMP, 1);
        initSprite(18, 17.5, 13.5, ST_PILLAR, 1); initSprite(19, 24.5, 13.5, ST_PILLAR, 1); initSprite(20, 17.5, 17.5, ST_PILLAR, 1);
        initSprite(21, 24.5, 17.5, ST_PILLAR, 1); initSprite(22, 16.5, 12.5, 5, 1); initSprite(23, 22.5, 16.5, 5, 1);
        initSprite(24, 26.5, 12.5, 5, 1); initSprite(25, 19.5, 18.5, 5, 1); initSprite(26, 21.5, 13.5, 17, 1);
        initSprite(27, 15.5, 18.5, 17, 1); initSprite(28, 21.5, 15.5, 14, 1); initSprite(29, 14.5, 11.5, 15, 1);
        initSprite(30, 27.5, 11.5, 15, 1); initSprite(31, 14.5, 19.5, 15, 1); initSprite(32, 27.5, 19.5, 15, 1);
        initSprite(33, 16.5, 19.5, 9, 1); initSprite(34, 26.5, 18.5, 9, 1); initSprite(35, 20.5, 11.5, 9, 1);
        initSprite(36, 22.5, 11.5, 10, 1); initSprite(37, 18.5, 15.5, ST_CORPSE, 1); initSprite(38, 23.5, 18.5, ST_CORPSE, 1);
        initSprite(39, 27.5, 12.5, ST_SKULLS, 1); initSprite(40, 14.5, 15.5, ST_LAMP, 1); initSprite(41, 27.5, 15.5, ST_LAMP, 1);
        initSprite(42, 21.5, 9.5, ST_LAMP, 1); initSprite(43, 15.5, 4.5, 5, 1); initSprite(44, 20.5, 6.5, 5, 1);
        initSprite(45, 25.5, 4.5, 5, 1); initSprite(46, 23.5, 5.5, 14, 1); initSprite(47, 14.5, 7.5, 15, 1);
        initSprite(48, 26.5, 3.5, 15, 1); initSprite(49, 14.5, 3.5, 9, 1); initSprite(50, 20.5, 3.5, 10, 1);
        initSprite(51, 26.5, 4.5, ST_CBRA, 1); initSprite(52, 26.5, 6.5, ST_CBRA, 1); initSprite(53, 17.5, 6.5, ST_CORPSE, 1);
        initSprite(54, 15.5, 7.5, ST_SKULLS, 1); initSprite(55, 28.5, 6.5, 10, 1); initSprite(56, 30.5, 6.5, 9, 1);
        initSprite(57, 28.5, 3.5, ST_CBRA, 1); initSprite(58, 14.5, 24.5, 5, 1); initSprite(59, 21.5, 27.5, 5, 1);
        initSprite(60, 23.5, 23.5, 5, 1); initSprite(61, 17.5, 26.5, 17, 1); initSprite(62, 13.5, 28.5, 15, 1);
        initSprite(63, 15.5, 28.5, 15, 1); initSprite(64, 22.5, 28.5, 15, 1); initSprite(65, 24.5, 26.5, 15, 1);
        initSprite(66, 13.5, 23.5, 15, 1); initSprite(67, 24.5, 29.5, 9, 1); initSprite(68, 13.5, 29.5, 9, 1);
        initSprite(69, 18.5, 29.5, 10, 1); initSprite(70, 19.5, 24.5, ST_CORPSE, 1); initSprite(71, 16.5, 23.5, ST_LAMP, 1);
        initSprite(72, 29.5, 14.5, 43, 1); initSprite(73, 30.5, 13.5, 9, 1); initSprite(74, 29.5, 13.5, ST_SKULLS, 1);
        initSprite(75, 29.5, 15.5, 5, -1); initSprite(76, 30.5, 15.5, 5, -1);
    } else if (level == 2) {
        px = 15.5; py = 27.5; dirX = 0; dirY = -1; planeX = 0.66; planeY = 0;
        // E2 DEIMOS: merkez hub + 4 kanat. Anahtar bati kislada, kilit kuzeyde.
        // Yemekhane dongusu; T(30,16) dogu ambarindaki gizli odayi acar (pusu).
        initSprite(0, 13.5, 28.5, ST_CORPSE, 1); initSprite(1, 12.5, 25.5, ST_LAMP, 1); initSprite(2, 19.5, 25.5, ST_LAMP, 1);
        initSprite(3, 18.5, 26.5, 5, 1); initSprite(4, 12.5, 29.5, 9, 1); initSprite(5, 3.5, 24.5, 5, 1);
        initSprite(6, 8.5, 27.5, 5, 1); initSprite(7, 5.5, 29.5, 5, 1); initSprite(8, 9.5, 24.5, 17, 1);
        initSprite(9, 2.5, 23.5, 15, 1); initSprite(10, 10.5, 29.5, 15, 1); initSprite(11, 2.5, 29.5, 10, 1);
        initSprite(12, 6.5, 23.5, 9, 1); initSprite(13, 6.5, 26.5, ST_CORPSE, 1); initSprite(14, 2.5, 26.5, ST_CBRA, 1);
        initSprite(15, 3.5, 12.5, 17, 1); initSprite(16, 6.5, 18.5, 17, 1); initSprite(17, 6.5, 12.5, 5, 1);
        initSprite(18, 2.5, 18.5, 5, 1); initSprite(19, 3.5, 15.5, 14, 1); initSprite(20, 2.5, 15.5, 11, 1);
        initSprite(21, 7.5, 11.5, 10, 1); initSprite(22, 2.5, 11.5, 9, 1); initSprite(23, 5.5, 15.5, ST_CORPSE, 1);
        initSprite(24, 2.5, 19.5, ST_SKULLS, 1); initSprite(25, 13.5, 13.5, 5, 1); initSprite(26, 18.5, 18.5, 5, 1);
        initSprite(27, 18.5, 13.5, 17, 1); initSprite(28, 12.5, 19.5, 15, 1); initSprite(29, 19.5, 12.5, 15, 1);
        initSprite(30, 14.5, 17.5, ST_PILLAR, 1); initSprite(31, 17.5, 14.5, ST_PILLAR, 1); initSprite(32, 14.5, 14.5, ST_LAMP, 1);
        initSprite(33, 17.5, 17.5, ST_LAMP, 1); initSprite(34, 12.5, 12.5, 10, 1); initSprite(35, 16.5, 22.5, ST_LAMP, 1);
        initSprite(36, 24.5, 13.5, 15, 1); initSprite(37, 25.5, 13.5, 15, 1); initSprite(38, 24.5, 14.5, 15, 1);
        initSprite(39, 28.5, 17.5, 15, 1); initSprite(40, 29.5, 18.5, 15, 1); initSprite(41, 26.5, 18.5, 15, 1);
        initSprite(42, 27.5, 12.5, 5, 1); initSprite(43, 23.5, 17.5, 5, 1); initSprite(44, 28.5, 14.5, 5, 1);
        initSprite(45, 25.5, 16.5, 17, 1); initSprite(46, 23.5, 12.5, 9, 1); initSprite(47, 29.5, 13.5, 9, 1);
        initSprite(48, 23.5, 19.5, 9, 1); initSprite(49, 29.5, 19.5, 43, 1); initSprite(50, 26.5, 12.5, ST_CORPSE, 1);
        initSprite(51, 24.5, 19.5, ST_SKULLS, 1); initSprite(52, 23.5, 16.5, ST_LAMP, 1); initSprite(53, 13.5, 5.5, 14, 1);
        initSprite(54, 18.5, 5.5, 14, 1); initSprite(55, 12.5, 6.5, 5, 1); initSprite(56, 19.5, 6.5, 5, 1);
        initSprite(57, 12.5, 7.5, 10, 1); initSprite(58, 19.5, 7.5, 9, 1); initSprite(59, 12.5, 3.5, ST_CBRA, 1);
        initSprite(60, 19.5, 3.5, ST_CBRA, 1); initSprite(61, 15.5, 6.5, ST_CORPSE, 1); initSprite(62, 16.5, 6.5, ST_SKULLS, 1);
        initSprite(63, 15.5, 9.5, ST_LAMP, 1); initSprite(64, 25.5, 9.5, 43, 1); initSprite(65, 26.5, 9.5, 10, 1);
        initSprite(66, 24.5, 9.5, 9, 1); initSprite(67, 24.5, 10.5, 5, -1); initSprite(68, 27.5, 10.5, 5, -1);
    } else if (level == 3) {
        px = 15.5; py = 28.5; dirX = 0; dirY = -1; planeX = 0.66; planeY = 0;
        // E3 INFERNO: narteks -> koridor -> tapinak halkasi + ic mabet. Anahtar
        // bati sapelinde, final apsiste. T(23,7) gizli hucreyi acar (PUSU BARONU).
        initSprite(0, 13.5, 28.5, ST_CORPSE, 1); initSprite(1, 12.5, 26.5, ST_LAMP, 1); initSprite(2, 19.5, 26.5, ST_LAMP, 1);
        initSprite(3, 12.5, 29.5, 9, 1); initSprite(4, 19.5, 29.5, 10, 1); initSprite(5, 17.5, 26.5, 5, 1);
        initSprite(6, 15.5, 23.5, ST_CBRA, 1); initSprite(7, 16.5, 21.5, ST_CBRA, 1); initSprite(8, 7.5, 9.5, 5, 1);
        initSprite(9, 24.5, 9.5, 5, 1); initSprite(10, 7.5, 18.5, 5, 1); initSprite(11, 24.5, 18.5, 5, 1);
        initSprite(12, 15.5, 9.5, 5, 1); initSprite(13, 9.5, 14.5, 17, 1); initSprite(14, 22.5, 12.5, 17, 1);
        initSprite(15, 15.5, 18.5, 17, 1); initSprite(16, 21.5, 9.5, 14, 1); initSprite(17, 6.5, 8.5, 15, 1);
        initSprite(18, 25.5, 8.5, 15, 1); initSprite(19, 6.5, 19.5, 15, 1); initSprite(20, 25.5, 19.5, 15, 1);
        initSprite(21, 10.5, 10.5, ST_LAMP, 1); initSprite(22, 21.5, 10.5, ST_LAMP, 1); initSprite(23, 10.5, 17.5, ST_LAMP, 1);
        initSprite(24, 21.5, 17.5, ST_LAMP, 1); initSprite(25, 6.5, 13.5, 9, 1); initSprite(26, 25.5, 13.5, 9, 1);
        initSprite(27, 8.5, 11.5, ST_CORPSE, 1); initSprite(28, 23.5, 16.5, ST_CORPSE, 1); initSprite(29, 12.5, 18.5, ST_CORPSE, 1);
        initSprite(30, 6.5, 9.5, ST_SKULLS, 1); initSprite(31, 25.5, 18.5, ST_SKULLS, 1); initSprite(32, 14.5, 13.5, 14, 1);
        initSprite(33, 17.5, 13.5, 14, 1); initSprite(34, 15.5, 14.5, 43, 1); initSprite(35, 12.5, 12.5, ST_CBRA, 1);
        initSprite(36, 19.5, 12.5, ST_CBRA, 1); initSprite(37, 16.5, 14.5, ST_SKULLS, 1); initSprite(38, 12.5, 15.5, 10, 1);
        initSprite(39, 19.5, 15.5, 9, 1); initSprite(40, 2.5, 13.5, 11, 1); initSprite(41, 3.5, 11.5, 17, 1);
        initSprite(42, 3.5, 15.5, 17, 1); initSprite(43, 2.5, 10.5, ST_CBRA, 1); initSprite(44, 2.5, 16.5, 10, 1);
        initSprite(45, 3.5, 13.5, ST_CORPSE, 1); initSprite(46, 28.5, 11.5, 5, 1); initSprite(47, 28.5, 16.5, 5, 1);
        initSprite(48, 29.5, 14.5, 17, 1); initSprite(49, 27.5, 10.5, 9, 1); initSprite(50, 30.5, 17.5, 10, 1);
        initSprite(51, 27.5, 17.5, 15, 1); initSprite(52, 30.5, 10.5, ST_LAMP, 1); initSprite(53, 29.5, 10.5, ST_SKULLS, 1);
        initSprite(54, 29.5, 7.5, 43, 1); initSprite(55, 28.5, 7.5, 9, 1); initSprite(56, 30.5, 7.5, 10, 1);
        initSprite(57, 29.5, 6.5, 14, -1); initSprite(58, 28.5, 6.5, ST_SKULLS, 1); initSprite(59, 12.5, 4.5, 14, 1);
        initSprite(60, 19.5, 4.5, 14, 1); initSprite(61, 11.5, 5.5, 5, 1); initSprite(62, 20.5, 5.5, 5, 1);
        initSprite(63, 15.5, 5.5, 5, 1); initSprite(64, 16.5, 3.5, 5, 1); initSprite(65, 10.5, 3.5, 15, 1);
        initSprite(66, 21.5, 3.5, 15, 1); initSprite(67, 10.5, 6.5, 10, 1); initSprite(68, 21.5, 6.5, 9, 1);
        initSprite(69, 13.5, 3.5, ST_CBRA, 1); initSprite(70, 18.5, 3.5, ST_CBRA, 1);
    }

    levelItemTotal = countLevelItemsLeft();   // intermission ITEMS x/y payı
    levelPlayMs = 0;
    levelDone = false;
    lastShieldState = false;
    shieldStartTime = 0;
    meleeTimer = 0;
    xSemaphoreGive(gameMutex);
}

// ════════════════════════════════════════════════════════════
//  TaskRadar — OLED mini harita (Core 1, düşük öncelik)
//  Dirty flag: sadece harita/dusman/oyuncu degistiginde sendBuffer
// ════════════════════════════════════════════════════════════
void TaskRadar(void * pvParameters) {
    oled.begin();
    Wire.setClock(400000);
    uint8_t r_lastMap[MH][MW] = {{0}};
    float r_lastPx = -1, r_lastPy = -1, r_lastDX = 0, r_lastDY = 0;
    Sprite r_lastSprites[NUM_SPRITES] = {};
    bool radarShown = false;

    for (;;) {
        if (gameState != STATE_PLAYING) {
            // Oyundan menuye donulunce eski radar OLED'de kalmasin
            if (gameState == STATE_MENU && radarShown) {
                oled.clearBuffer();
                oled.sendBuffer();
                radarShown = false;
                r_lastPx = -1;   // sonraki oyunun ilk karesi mutlaka gonderilsin
            }
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }
        radarShown = true;
        oled.setPowerSave(0);

        xSemaphoreTake(gameMutex, portMAX_DELAY);
        float r_px = px, r_py = py, r_dirX = dirX, r_dirY = dirY;
        uint8_t r_map[MH][MW];
        memcpy(r_map, MAP, sizeof(MAP));
        Sprite r_sprites[NUM_SPRITES];
        memcpy(r_sprites, sprites, sizeof(sprites));

        // Dirty kontrol: harita/oyuncu/sprites degisti mi?
        bool dirty = (memcmp(r_lastMap, r_map, sizeof(r_map)) != 0);
        if (!dirty) {
            dirty = (fabsf(r_lastPx - r_px) > 0.3f || fabsf(r_lastPy - r_py) > 0.3f ||
                     fabsf(r_lastDX - r_dirX) > 0.1f || fabsf(r_lastDY - r_dirY) > 0.1f);
        }
        if (!dirty) {
            dirty = (memcmp(r_lastSprites, r_sprites, sizeof(r_sprites)) != 0);
        }
        if (!dirty) {
            xSemaphoreGive(gameMutex);
            vTaskDelay(pdMS_TO_TICKS(80));
            continue;
        }
        memcpy(r_lastMap, r_map, sizeof(r_map));
        r_lastPx = r_px; r_lastPy = r_py;
        r_lastDX = r_dirX; r_lastDY = r_dirY;
        memcpy(r_lastSprites, r_sprites, sizeof(r_sprites));
        xSemaphoreGive(gameMutex);

        oled.clearBuffer();

        int bs = 2, ox = 32;

        for (int y = 0; y < MH; y++) {
            for (int x = 0; x < MW; x++) {
                // Gizli duvar (31) radarda da normal duvar gibi gorunur
                if ((r_map[y][x] > 0 && r_map[y][x] <= 5) || r_map[y][x] == 31)
                    oled.drawBox(ox + x * bs, y * bs, bs - 1, bs - 1);
                else if (r_map[y][x] >= 6 && r_map[y][x] <= 9)
                    oled.drawFrame(ox + x * bs, y * bs, bs - 1, bs - 1);
            }
        }
        for (int i = 0; i < NUM_SPRITES; i++) {
            if (r_sprites[i].state >= 1 && r_sprites[i].animState != ANIM_DEAD) {
                if (isMonsterType(r_sprites[i].type))
                    oled.drawBox(ox + (int)r_sprites[i].x * bs, (int)r_sprites[i].y * bs, 2, 2);
                else if (!isDecorType(r_sprites[i].type))   // dekor radarı kirletmesin
                    oled.drawPixel(ox + (int)r_sprites[i].x * bs + 1, (int)r_sprites[i].y * bs + 1);
            }
        }
        int rx = ox + r_px * bs, ry = r_py * bs;
        oled.drawDisc(rx, ry, 1);
        oled.drawLine(rx, ry, rx + r_dirX * 3, ry + r_dirY * 3);
        oled.sendBuffer();
        vTaskDelay(pdMS_TO_TICKS(80));
    }
}

// ════════════════════════════════════════════════════════════
//  TaskEngine — Ana oyun motoru (Core 0, IRAM_ATTR)
//  Menü, duraklatma ve oyun döngüsünü yürütür.
// ════════════════════════════════════════════════════════════
void IRAM_ATTR TaskEngine(void * pvParameters) {
    bool joySw_prev = true;
    for (;;) {
        uint32_t current_ms = millis();
        if (gameState != STATE_PLAYING) joySw_prev = true;

        // ==========================================
        // DOOM İÇ MENÜSÜ (STATE_MENU)
        // ==========================================
        if (gameState == STATE_MENU) {
            int jy_menu = joyRawY - joyCenterY;
            static uint32_t lastMenuMove = 0;
            static int lvlRowsSel = -1;   // bolum seciminde zeminleri cizilmis secim (-1 = yeniden ciz)
            uint32_t mnow = millis();

            if (!inLevelSelect) {
                int jx_menu = joyRawX - joyCenterX;
                if ((abs(jy_menu) > 500 || abs(jx_menu) > 500) && (mnow - lastMenuMove > 250)) {
                    int oldSel = menuSelection, oldSkill = skill;
                    if (abs(jy_menu) >= abs(jx_menu))
                        menuSelection = constrain(menuSelection + (jy_menu < 0 ? -1 : 1), 0, 2);
                    else if (menuSelection == 2)
                        skill = constrain(skill + (jx_menu < 0 ? -1 : 1), 0, SKILL_COUNT - 1);
                    lastMenuMove = mnow;
                    if (menuSelection != oldSel || skill != oldSkill) playSound(NOTE_F4, 25);
                }

                if (!menuDrawn) {
                    if (titlePicBuf) tft.pushImage(0, 0, 160, 128, titlePicBuf);
                    else { tft.fillScreen(TFT_BLACK); }

                    for (int y = 0; y < 28; y++) {
                        if (y > 10) {
                            uint8_t a8 = min((uint32_t)255, (uint32_t)(y - 10) * 20);
                            uint16_t darkRow = COL_RGB(
                                (uint8_t)(10 * (255 - a8) / 255), 0, 0);
                            tft.drawFastHLine(0, 100 + y, 160, darkRow);
                        }
                    }
                    tft.fillRect(0, 110, 160, 18, COL_RGB(0, 0, 0));
                    tft.drawFastHLine(0, 100, 160, COL_RGB(180, 0, 0));
                    tft.drawFastHLine(0, 101, 160, COL_RGB(80, 0, 0));
                    // Menu satirlarinin zemini bir kez temizlenir; metin her turda
                    // opak (siyah zeminli) yazilir → silip yeniden cizme titremesi yok.
                    tft.fillRect(0, 102, 160, 26, COL_RGB(0, 0, 0));
                    menuDrawn = true;
                }

                const uint16_t menuBg = COL_RGB(0, 0, 0);
                {
                    bool sel = (menuSelection == 0);
                    tft.setTextSize(1);
                    tft.setCursor(50, 104);
                    if (sel) {
                        uint8_t pulse = (uint8_t)(128 + 127 * sin(mnow * 0.008f));
                        tft.setTextColor(COL_RGB(255, pulse / 2, 0), menuBg);
                        tft.print("> ");
                        tft.setTextColor(COL_RGB(255, 200, 0), menuBg);
                        tft.print("NEW GAME");
                    } else {
                        tft.setTextColor(TFT_WHITE, menuBg);
                        tft.print("  NEW GAME");
                    }
                }
                {
                    bool sel = (menuSelection == 1);
                    tft.setTextSize(1);
                    tft.setCursor(44, 112);
                    if (sel) {
                        uint8_t pulse = (uint8_t)(128 + 127 * sin(mnow * 0.008f));
                        tft.setTextColor(COL_RGB(255, pulse / 2, 0), menuBg);
                        tft.print("> ");
                        tft.setTextColor(COL_RGB(255, 200, 0), menuBg);
                        tft.print("SELECT LVL");
                    } else {
                        tft.setTextColor(TFT_WHITE, menuBg);
                        tft.print("  SELECT LVL");
                    }
                }
                {
                    // Zorluk: joystick sag/sol veya A degistirir
                    bool sel = (menuSelection == 2);
                    tft.setTextSize(1);
                    tft.setCursor(32, 120);
                    if (sel) {
                        uint8_t pulse = (uint8_t)(128 + 127 * sin(mnow * 0.008f));
                        tft.setTextColor(COL_RGB(255, pulse / 2, 0), menuBg);
                        tft.print("> ");
                        tft.setTextColor(COL_RGB(255, 200, 0), menuBg);
                    } else {
                        tft.setTextColor(TFT_WHITE, menuBg);
                        tft.print("  ");
                    }
                    tft.printf(sel ? "SKILL <%s>" : "SKILL  %s ", SKILLS[skill].name);
                }

                if (!doomButtonReleased(BTN_A)) {
                    playSound(NOTE_E5, 50);
                    delay(200);
                    if (menuSelection == 2) {
                        skill = (skill + 1) % SKILL_COUNT;
                        blockHeldDoomButtons();      // basili tutunca donup durmasin
                    } else if (menuSelection == 0) {
                        saveSkill();
                        currentLevel = 1;
                        hp = 100; ammo = 75; armor = 0; hasKey = false; weaponType = 0;
                        totalKills = 0; totalKillTotal = 0; totalTimeMs = 0;
                        loadLevel(1);
                        tft.fillScreen(TFT_BLACK);
                        drawStaticHUD();
                        lastFrame = millis(); fpsTimer = millis();
                        setGameState(STATE_PLAYING);
                        menuDrawn = false;
                    } else {
                        blockHeldDoomButtons();
                        inLevelSelect = true;
                        levelSelectIdx = 0;
                        menuDrawn = false;
                    }
                }

                else if (!doomButtonReleased(BTN_B)) {
                    playSound(NOTE_G4, 50);
                    delay(200);
                    returnToOS();
                }
            } else {
                if (abs(jy_menu) > 500 && (mnow - lastMenuMove > 250)) {
                    if (jy_menu < 0) { levelSelectIdx--; if (levelSelectIdx < 0) levelSelectIdx = 2; }
                    else             { levelSelectIdx++; if (levelSelectIdx > 2) levelSelectIdx = 0; }
                    lastMenuMove = mnow;
                    playSound(NOTE_F4, 25);
                }

                if (!menuDrawn) {
                    if (titlePicBuf) {
                        uint16_t* darkBuf = (uint16_t*)heap_caps_malloc(160 * 128 * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
                        if (darkBuf) {
                            for (int py = 0; py < 128; py++) {
                                for (int px2 = 0; px2 < 160; px2++) {
                                    uint16_t c = titlePicBuf[py * 160 + px2];
                                    uint8_t r = ((c >> 11) & 0x1F) * 35 / 100;
                                    uint8_t g = ((c >> 5)  & 0x3F) * 35 / 100;
                                    uint8_t b = ( c        & 0x1F) * 35 / 100;
                                    darkBuf[py * 160 + px2] = (r << 11) | (g << 5) | b;
                                }
                            }
                            tft.pushImage(0, 0, 160, 128, darkBuf);
                            free(darkBuf);
                        } else {
                            tft.fillScreen(COL_RGB(8, 0, 0));
                        }
                    } else {
                        tft.fillScreen(COL_RGB(8, 0, 0));
                    }
                    menuDrawn = true;
                    lvlRowsSel = -1;   // arka plan yenilendi: satir zeminleri yeniden cizilsin
                }

                const struct { const char* ep; const char* name; } levels[3] = {
                    { "EP.1", "PHOBOS" },
                    { "EP.2", "DEIMOS" },
                    { "EP.3", "INFERNO" },
                };

                // Satir zeminleri yalniz secim degisince cizilir; metin her turda
                // satir rengiyle opak yazilir (secili/secisiz metin uzunlugu ayni).
                bool redrawRows = (lvlRowsSel != levelSelectIdx);
                for (int i = 0; i < 3; i++) {
                    int yRow = 48 + i * 17;
                    bool sel = (i == levelSelectIdx);
                    uint16_t rowBg = sel ? COL_RGB(30, 5, 0) : COL_RGB(5, 0, 0);

                    if (redrawRows) {
                        tft.fillRect(14, yRow - 1, 132, 15, rowBg);
                        if (sel) {
                            tft.drawFastHLine(14, yRow - 1,  132, COL_RGB(120, 30, 0));
                            tft.drawFastHLine(14, yRow + 13, 132, COL_RGB(80, 15, 0));
                        }
                    }

                    tft.setTextSize(1);
                    tft.setCursor(17, yRow + 2);
                    if (sel) {
                        uint8_t blink = ((mnow / 300) % 2) ? 255 : 180;
                        tft.setTextColor(COL_RGB(blink, blink / 3, 0), rowBg);
                        tft.print("> ");
                    } else {
                        tft.setTextColor(COL_RGB(40, 8, 0), rowBg);
                        tft.print("  ");
                    }

                    if (sel) tft.setTextColor(COL_MENU_TITLE, rowBg);
                    else    tft.setTextColor(COL_RGB(50, 10, 0), rowBg);
                    tft.print(levels[i].ep);
                    tft.print(" ");

                    if (sel) tft.setTextColor(COL_RGB(255, 210, 0), rowBg);
                    else    tft.setTextColor(COL_RGB(80, 20, 0), rowBg);
                    tft.print(levels[i].name);
                }
                lvlRowsSel = levelSelectIdx;

                if (!doomButtonReleased(BTN_A)) {
                    playSound(NOTE_E5, 50);
                    delay(200);
                    saveSkill();
                    currentLevel = levelSelectIdx + 1;
                    hp = 100; ammo = 75; armor = 0; hasKey = false; weaponType = 0;
                    totalKills = 0; totalKillTotal = 0; totalTimeMs = 0;
                    loadLevel(currentLevel);
                    tft.fillScreen(TFT_BLACK);
                    drawStaticHUD();
                    lastFrame = millis(); fpsTimer = millis();
                    setGameState(STATE_PLAYING);
                    menuDrawn = false;
                    inLevelSelect = false;
                }
                else if (!doomButtonReleased(BTN_B)) {
                    playSound(NOTE_G4, 50);
                    delay(200);
                    blockHeldDoomButtons();
                    inLevelSelect = false;
                    menuDrawn = false;
                }
            }

            vTaskDelay(pdMS_TO_TICKS(30));
            continue;
        }

        // ==========================================
        // DOOM PAUSE MENÜSÜ (STATE_PAUSE)
        // ==========================================
        if (gameState == STATE_PAUSE) {
            static uint32_t pauseShownMs = 0;
            if (!menuDrawn) {
                vTaskDelay(pdMS_TO_TICKS(100));
                // Ortak OS pause kutusu (doom kirmizi temasi). menuDrawn ile
                // sadece bir kez cizilir → pause sirasinda render durur, FPS'e etki yok.
                osDrawPause(tft, COL_RGB(255, 50, 50));
                menuDrawn = true;
                pauseShownMs = millis();
            }
            // Pause oncesi/aninda basilan tus menu komutu sayilmasin: kilit
            // suresince basili tuslar yeniden kilitlenir (birakilip basilmali).
            if (millis() - pauseShownMs < PAUSE_LOCK_MS) {
                blockHeldDoomButtons();
                vTaskDelay(pdMS_TO_TICKS(50));
                continue;
            }

            if (!doomButtonReleased(BTN_A)) {
                playSound(NOTE_D5, 40);
                delay(200);
                lastFrame = millis();
                fpsTimer = millis(); frameCount = 0;   // pause süresi FPS'i düşük göstermesin
                setGameState(STATE_PLAYING);
            }
            else if (!doomButtonReleased(BTN_B)) {
                playSound(NOTE_G4, 50);
                delay(200);
                setGameState(STATE_MENU);
                menuDrawn = false;
            }
            else if (!doomButtonReleased(BTN_C)) {
                playSound(NOTE_G4, 50);
                delay(200);
                returnToOS();
            }
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        // ==========================================
        // OYUN DURUMU (STATE_PLAYING)
        // ==========================================
        if (gameState != STATE_PLAYING) {
            vTaskDelay(pdMS_TO_TICKS(30));
            continue;
        }
        uint32_t now = millis();
        float dt = (now - lastFrame) / 1000.0f;
        lastFrame = now;
        if (dt > 0.1f) dt = 0.1f;
        levelPlayMs += (uint32_t)(dt * 1000.0f);   // intermission TIME (pause hariç)

        xSemaphoreTake(gameMutex, portMAX_DELAY);

        bool joySw_curr = doomButtonReleased(JOY_SW);
        if (joySw_prev && !joySw_curr) {
            menuDrawn = false;
            joySw_prev = joySw_curr;
            xSemaphoreGive(gameMutex);
            setGameState(STATE_PAUSE);
            playSound(NOTE_G4, 50);
            continue;
        }
        joySw_prev = joySw_curr;

        updateAnimations(now);

        if (hp <= 0) {
            xSemaphoreGive(gameMutex);

            setGameState(STATE_BOOT);   // oyun mantigini dondur
            vTaskDelay(pdMS_TO_TICKS(100));

            // Doom'a özel game-over ekranı (mavi renk ve boşluk hatalarını çözer)
            tft.fillScreen(COL_NEARBLACK);
            tft.drawRect(15, 15, 130, 98, COL_DARKRED);

            tft.setTextSize(2);
            tft.setTextColor(COL_GAMEOVER);
            tft.setCursor(80 - tft.textWidth("GAME OVER") / 2, 23);
            tft.print("GAME OVER");

            tft.setTextSize(1);
            tft.setTextColor(COL_WHITE);
            {
                char gbuf[20];
                snprintf(gbuf, sizeof(gbuf), "KILLS %d/%d", countLevelKills(), countLevelMonsters());
                tft.setCursor(80 - tft.textWidth(gbuf) / 2, 42);
                tft.print(gbuf);
            }
            int16_t menuX = 80 - tft.textWidth("[A] Play Again") / 2;
            tft.setCursor(menuX, 57);
            tft.print("[A] Play Again");
            tft.setCursor(menuX, 70);
            tft.print("[B] Game Menu");
            tft.setCursor(menuX, 83);
            tft.print("[C] OS Menu");
            playSound(NOTE_E3, 150);

            // Olum anindaki A basili kalintisini yut: once birakilmasini bekle.
            vTaskDelay(pdMS_TO_TICKS(1500));
            while (!digitalRead(BTN_A) || !digitalRead(BTN_B) || !digitalRead(BTN_C)) { vTaskDelay(pdMS_TO_TICKS(50)); }

            while (1) {
                if (!doomButtonReleased(BTN_A)) {          // [A] Play Again → ayni seviyeyi bastan
                    playSound(NOTE_D5, 50);
                    delay(300);
                    hp = 100; ammo = 75; armor = 0; hasKey = false; weaponType = 0;
                    loadLevel(currentLevel);
                    tft.fillScreen(TFT_BLACK);      // game-over kutusunu tamamen sil
                    drawStaticHUD();                // HUD cercevesini yeniden ciz
                    lastFrame = millis(); fpsTimer = millis();
                    setGameState(STATE_PLAYING);
                    menuDrawn = false;
                    break;
                }
                if (!doomButtonReleased(BTN_B)) {          // [B] Game Menu
                    playSound(NOTE_G4, 50);
                    delay(200);
                    setGameState(STATE_MENU);
                    menuDrawn = false;
                    break;
                }
                if (!doomButtonReleased(BTN_C)) {          // [C] OS Menu → launcher'a don
                    playSound(NOTE_G4, 50);
                    delay(200);
                    returnToOS();
                    break;                                  // basarisizsa menu durumuna gecildi
                }
                vTaskDelay(pdMS_TO_TICKS(100));
            }
            continue;
        }

        updateShieldState(now);
        dusukCanKalpAtisi(now);
        updateMovement(dt);
        updateDoorAnims(dt);
        handleUseAction(now, dt);

        // Çıkış kapısı kullanıldıysa frame'in kalanı atlanır: çıkışa ulaşan
        // oyuncu aynı karede artık hasar alamaz.
        if (levelDone) {
            levelDone = false;
            xSemaphoreGive(gameMutex);

            setGameState(STATE_BOOT);   // oyun mantigini dondur (game-over kalibi)
            vTaskDelay(pdMS_TO_TICKS(100));

            // Switch'in basılı hali kısa süre gösterilir (orijinal Doom'daki
            // switch flip). Oyun donduğu için state güvenli; TaskDisplay
            // STATE_BOOT'ta uyuduğundan pushImage'ı burada yapıyoruz.
            {
                uint16_t* flipFB = fb[fb_render];
                renderWalls(flipFB, 0);
                renderSprites(flipFB, 0);
                renderWeapon(flipFB, 0, millis());
                tft.pushImage(0, 0, SW, SH, flipFB);
                playSound(NOTE_B3, 60);   // switch klik
                vTaskDelay(pdMS_TO_TICKS(450));

                // Asansör bitişi: kanatlar kapanır + motor gürültüsü,
                // seviye asansörle terk edilir, sonra intermission gelir.
                int prevW = 0;
                for (int s = 1; s <= 8; s++) {
                    int curW = (SW / 2) * s / 8;
                    for (int y = 0; y < SH; y++)
                        for (int x = prevW; x < curW; x++) {
                            flipFB[y * SW + x] = COL_NEARBLACK;
                            flipFB[y * SW + (SW - 1 - x)] = COL_NEARBLACK;
                        }
                    prevW = curW;
                    tft.pushImage(0, 0, SW, SH, flipFB);
                    if (s & 1) playSound(NOTE_E3, 40);
                    vTaskDelay(pdMS_TO_TICKS(45));
                }
                playSound(NOTE_G3, 160); vTaskDelay(pdMS_TO_TICKS(200));
                playSound(NOTE_E3, 160); vTaskDelay(pdMS_TO_TICKS(300));
            }

            // İstatistikler sprite dizisinden türetilir (loadLevel henüz çağrılmadı)
            int kills = countLevelKills();
            int killTotal = countLevelMonsters();
            int items = levelItemTotal - countLevelItemsLeft();
            uint32_t tsec = levelPlayMs / 1000;
            totalKills += kills; totalKillTotal += killTotal;
            totalTimeMs += levelPlayMs;
            bool victory = (currentLevel == 3);

            char buf[24];
            tft.fillScreen(COL_NEARBLACK);
            tft.drawRect(15, 15, 130, 98, COL_DARKRED);

            if (victory) {
                tft.setTextSize(2);
                tft.setTextColor(COL_RGB(255, 210, 0));
                tft.setCursor(80 - tft.textWidth("YOU WIN!") / 2, 23);
                tft.print("YOU WIN!");

                tft.setTextSize(1);
                tft.setTextColor(COL_WHITE);
                uint32_t vsec = totalTimeMs / 1000;
                snprintf(buf, sizeof(buf), "KILLS %d/%d", totalKills, totalKillTotal);
                tft.setCursor(80 - tft.textWidth(buf) / 2, 46);
                tft.print(buf);
                snprintf(buf, sizeof(buf), "TIME %u:%02u", (unsigned)(vsec / 60), (unsigned)(vsec % 60));
                tft.setCursor(80 - tft.textWidth(buf) / 2, 57);
                tft.print(buf);

                int16_t menuX = 80 - tft.textWidth("[A] Play Again") / 2;
                tft.setCursor(menuX, 74); tft.print("[A] Play Again");
                tft.setCursor(menuX, 86); tft.print("[B] Game Menu");
                tft.setCursor(menuX, 98); tft.print("[C] OS Menu");

                // Zafer fanfarı (platform ses tabanı >= NOTE_E3/165Hz)
                playSound(NOTE_E4, 90);  vTaskDelay(pdMS_TO_TICKS(110));
                playSound(NOTE_A4, 90);  vTaskDelay(pdMS_TO_TICKS(110));
                playSound(NOTE_C5, 90);  vTaskDelay(pdMS_TO_TICKS(110));
                playSound(NOTE_E5, 200);
            } else {
                tft.setTextSize(1);
                tft.setTextColor(COL_AMMO_VAL);
                const char* epname = (currentLevel == 1) ? "EP.1 PHOBOS" : "EP.2 DEIMOS";
                tft.setCursor(80 - tft.textWidth(epname) / 2, 20);
                tft.print(epname);

                tft.setTextSize(2);
                tft.setTextColor(COL_GAMEOVER);
                tft.setCursor(80 - tft.textWidth("FINISHED") / 2, 31);
                tft.print("FINISHED");

                tft.setTextSize(1);
                tft.setTextColor(COL_WHITE);
                tft.setCursor(38, 53); tft.print("KILLS");
                snprintf(buf, sizeof(buf), "%d/%d", kills, killTotal);
                tft.setCursor(122 - tft.textWidth(buf), 53); tft.print(buf);

                tft.setCursor(38, 64); tft.print("ITEMS");
                snprintf(buf, sizeof(buf), "%d/%d", items, levelItemTotal);
                tft.setCursor(122 - tft.textWidth(buf), 64); tft.print(buf);

                tft.setCursor(38, 75); tft.print("TIME");
                snprintf(buf, sizeof(buf), "%u:%02u", (unsigned)(tsec / 60), (unsigned)(tsec % 60));
                tft.setCursor(122 - tft.textWidth(buf), 75); tft.print(buf);

                tft.setTextColor(COL_AMMO_VAL);
                tft.setCursor(80 - tft.textWidth("[A] CONTINUE") / 2, 89);
                tft.print("[A] CONTINUE");
                // B/C da calisiyor; ekranda yazili olsun (Game Over ile tutarli)
                tft.setTextColor(COL_WHITE);
                tft.setCursor(80 - tft.textWidth("[B] Menu  [C] OS") / 2, 100);
                tft.print("[B] Menu  [C] OS");

                playSound(NOTE_C5, 70);
                vTaskDelay(pdMS_TO_TICKS(90));
                playSound(NOTE_E5, 120);
            }

            // Kapıyı açarken basılı kalan B'yi (ve olası A'yı) yut.
            vTaskDelay(pdMS_TO_TICKS(victory ? 800 : 400));
            while (!digitalRead(BTN_A) || !digitalRead(BTN_B) || !digitalRead(BTN_C)) { vTaskDelay(pdMS_TO_TICKS(50)); }

            while (1) {
                if (!doomButtonReleased(BTN_A)) {
                    playSound(NOTE_D5, 50);
                    delay(200);
                    if (victory) {      // [A] Play Again → NEW GAME gibi baştan
                        totalKills = 0; totalKillTotal = 0; totalTimeMs = 0;
                        currentLevel = 1;
                        hp = 100; ammo = 75; armor = 0; hasKey = false; weaponType = 0;
                    } else {            // [A] CONTINUE → hp/ammo sonraki seviyeye taşınır
                        currentLevel++;
                    }
                    loadLevel(currentLevel);
                    tft.fillScreen(TFT_BLACK);
                    drawStaticHUD();
                    lastFrame = millis(); fpsTimer = millis();
                    setGameState(STATE_PLAYING);
                    menuDrawn = false;
                    break;
                }
                if (!doomButtonReleased(BTN_B)) {
                    playSound(NOTE_G4, 50);
                    delay(200);
                    setGameState(STATE_MENU);
                    menuDrawn = false;
                    break;
                }
                if (!doomButtonReleased(BTN_C)) {   // [C] OS Menu → launcher
                    playSound(NOTE_G4, 50);
                    delay(200);
                    returnToOS();
                    break;                          // basarisizsa menu durumuna gecildi
                }
                vTaskDelay(pdMS_TO_TICKS(100));
            }
            continue;
        }

        // Asansör kullanıldıysa kabin sekansı: kanatlar kapanır, motor
        // gürültüsü, haritadaki diğer asansörün önüne ışınlanma, kanatlar
        // açılır. Oyun exit-flip kalıbıyla dondurulur (STATE_BOOT →
        // TaskDisplay/TaskRadar uyur, pushImage burada yapılır).
        if (elevatorPending) {
            elevatorPending = false;
            int destX = -1, destY = -1;
            for (int y = 0; y < MH && destX < 0; y++)
                for (int x = 0; x < MW; x++)
                    if (MAP[y][x] == 9 && !(x == elevSrcX && y == elevSrcY)) { destX = x; destY = y; break; }
            int ax = -1, ay = -1;
            if (destX >= 0) {
                const int8_t NBX[4] = {0, 0, -1, 1}, NBY[4] = {-1, 1, 0, 0};
                for (int k = 0; k < 4; k++) {
                    int cx = destX + NBX[k], cy = destY + NBY[k];
                    if (cx >= 0 && cx < MW && cy >= 0 && cy < MH && MAP[cy][cx] == 0) { ax = cx; ay = cy; break; }
                }
            }
            if (ax >= 0) {
                xSemaphoreGive(gameMutex);
                setGameState(STATE_BOOT);
                vTaskDelay(pdMS_TO_TICKS(100));

                // Kapanış: mevcut sahnenin üstüne iki kanat ortada birleşir
                uint16_t* efb = fb[fb_render];
                renderWalls(efb, 0);
                renderSprites(efb, 0);
                renderWeapon(efb, 0, millis());
                int prevW = 0;
                for (int s = 1; s <= 8; s++) {
                    int curW = (SW / 2) * s / 8;
                    for (int y = 0; y < SH; y++)
                        for (int x = prevW; x < curW; x++) {
                            efb[y * SW + x] = COL_NEARBLACK;
                            efb[y * SW + (SW - 1 - x)] = COL_NEARBLACK;
                        }
                    prevW = curW;
                    tft.pushImage(0, 0, SW, SH, efb);
                    if (s & 1) playSound(NOTE_E3, 40);   // kanat takırtısı
                    vTaskDelay(pdMS_TO_TICKS(45));
                }

                // Kabin hareket halinde: karanlıkta motor gürültüsü
                playSound(NOTE_G3, 160); vTaskDelay(pdMS_TO_TICKS(200));
                playSound(NOTE_E3, 160); vTaskDelay(pdMS_TO_TICKS(200));
                playSound(NOTE_G3, 160); vTaskDelay(pdMS_TO_TICKS(240));

                // Işınlanma: hedef asansörün önündeki boş hücre, kabinden dışarı bakar
                xSemaphoreTake(gameMutex, portMAX_DELAY);
                px = ax + 0.5f; py = ay + 0.5f;
                float ndx = (float)(ax - destX), ndy = (float)(ay - destY);
                dirX = ndx; dirY = ndy;
                planeX = -ndy * 0.66f; planeY = ndx * 0.66f;
                xSemaphoreGive(gameMutex);

                playSound(NOTE_C5, 50);                  // varış zili
                for (int s = 8; s >= 0; s--) {           // açılış (sahne her adım tazelenir)
                    int curW = (SW / 2) * s / 8;
                    renderWalls(efb, 0);
                    renderSprites(efb, 0);
                    renderWeapon(efb, 0, millis());
                    for (int y = 0; y < SH; y++)
                        for (int x = 0; x < curW; x++) {
                            efb[y * SW + x] = COL_NEARBLACK;
                            efb[y * SW + (SW - 1 - x)] = COL_NEARBLACK;
                        }
                    tft.pushImage(0, 0, SW, SH, efb);
                    vTaskDelay(pdMS_TO_TICKS(45));
                }

                // B kalıntısı varış asansörünü tetiklemesin
                while (!digitalRead(BTN_B)) { vTaskDelay(pdMS_TO_TICKS(30)); }
                sonKullanma = millis();
                lastFrame = millis();
                setGameState(STATE_PLAYING);
                continue;
            }
            // Eşi olmayan/önü kapalı asansör: sessizce yok sayılır
        }

        bool isParrying = lastShieldState && (now - shieldStartTime < 300);
        updateAllEnemies(dt, now, isParrying);
        handleWeaponSwitch(now);
        handleShooting(now);

        xSemaphoreGive(gameMutex);

        // ===== RENDERING =====
        uint16_t* activeFB = fb[fb_render];
        static uint32_t lcg = 12345;
        lcg = lcg * 1103515245 + 12345;
        int pitch = (now - lastDamageTime < 200 && !lastShieldState) ? (int)(lcg % 13) - 6 : 0;

        renderWalls(activeFB, pitch);
        renderSprites(activeFB, pitch);
        renderWeapon(activeFB, pitch, now);
        renderDamageEffect(activeFB, now);
        renderKeyMessage(activeFB, now);

        if (xSemaphoreTake(fb_swap_mutex, pdMS_TO_TICKS(5)) == pdTRUE) {
            int8_t old_ready = fb_ready;
            fb_ready = fb_render;
            if (old_ready >= 0) {
                fb_render = old_ready;
            } else {
                fb_render = 3 - fb_render - fb_display;
                if (fb_render == fb_display) fb_render = (fb_display + 1) % 3;
            }
            xSemaphoreGive(fb_swap_mutex);
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

// ════════════════════════════════════════════════════════════
//  TaskDisplay — Framebuffer'ı TFT'ye basar (Core 1)
//  checkScreenshotFB her frame'de pushImage ÖNCESİ çağrılır.
// ════════════════════════════════════════════════════════════
void IRAM_ATTR TaskDisplay(void * pvParameters) {
    for (;;) {
        if (gameState != STATE_PLAYING) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        xSemaphoreTake(displayMutex, portMAX_DELAY);
        // Durum kilidi beklerken değişmiş olabilir.
        if (gameState != STATE_PLAYING) {
            xSemaphoreGive(displayMutex);
            continue;
        }
        {
            int8_t toDisplay = -1;
            if (xSemaphoreTake(fb_swap_mutex, pdMS_TO_TICKS(2)) == pdTRUE) {
                if (fb_ready >= 0) {
                    fb_display = fb_ready;
                    fb_ready = -1;
                    toDisplay = fb_display;
                }
                xSemaphoreGive(fb_swap_mutex);
            }
            if (toDisplay >= 0) {
                xSemaphoreTake(gameMutex, portMAX_DELAY);
                int displayAmmo = ammo, displayHp = hp, displayArmor = armor;
                bool displayKey = hasKey, displayShield = lastShieldState;
                uint32_t displayMelee = meleeTimer;
                xSemaphoreGive(gameMutex);
                // Tampon 160x128 ayrilir; yakalama yalniz tam boyu kabul eder (alt 24 satir siyah, HUD TFT'de)
                checkScreenshotFB(fb[toDisplay], SCR_W, SCR_H);

                tft.pushImage(0, 0, SW, SH, fb[toDisplay]);

                uint32_t now = millis();
                int hy = SH;
                bool currentInfState = (displayShield || (now - displayMelee < 300));
                if (currentInfState != lastInfState || displayAmmo != lastAmmo) {
                    tft.setTextColor(COL_AMMO_VAL, COL_HUDBG);
                    if (currentInfState) {
                        tft.setCursor(15, hy + 14); tft.print("INF");
                    } else {
                        tft.setCursor(15, hy + 14); tft.printf("%03d", displayAmmo);
                    }
                    lastInfState = currentInfState; lastAmmo = displayAmmo;
                }

                if (displayHp != lastHp) {
                    tft.setTextColor(displayHp > 25 ? COL_WHITE : COL_HP_LOW, COL_HUDBG);
                    tft.setCursor(68, hy + 14); tft.printf("%03d%%", displayHp);
                    lastHp = displayHp;
                }

                if (displayArmor != lastArmor) {
                    tft.setTextColor(COL_WHITE, COL_HUDBG);
                    tft.setCursor(120, hy + 14); tft.printf("%03d%%", displayArmor);
                    lastArmor = displayArmor;
                }

                if (displayKey) tft.fillRect(145, hy + 13, 8, 8, COL_RGB(255, 255, 0));
                else        tft.fillRect(145, hy + 13, 8, 8, COL_HUDBG);

                frameCount++;
                if (now - fpsTimer >= 1000) {
                    fps = frameCount; frameCount = 0; fpsTimer = now;
                    if (showFps && fps != lastFps) {   // yalnizca ayar acikken ciz
                        tft.setTextColor(COL_FPS_VAL, COL_HUDBG);
                        tft.setCursor(142, hy + 3); tft.printf("%03d", fps);
                        lastFps = fps;
                    }
                }
            }
        }
        xSemaphoreGive(displayMutex);
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

// ════════════════════════════════════════════════════════════
//  TaskJoy — Joystick analog okuma (Core 1, 10ms periyot)
// ════════════════════════════════════════════════════════════
void TaskJoy(void * pvParameters) {
    for (;;) {
        joyRawX = analogRead(JOY_X);
        joyRawY = analogRead(JOY_Y);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// ════════════════════════════════════════════════════════════
//  setup() — Donanım başlatma, PSRAM tahsisi, texture yükleme,
//            FreeRTOS task ataması
// ════════════════════════════════════════════════════════════
void startupFailure(const char* message) {
    Serial.printf("DOOM STARTUP ERROR: %s\n", message);
    SD.end();
    digitalWrite(SD_CS, HIGH);
    SPI.end();
    initDoomDisplay();
    tft.fillScreen(TFT_BLACK);
    tft.setTextSize(1);
    tft.setTextColor(COL_RED);
    tft.setCursor(5, 40); tft.print("STARTUP ERROR");
    tft.setCursor(5, 55); tft.print(message);
    // Task'lar STATE_BOOT'ta kalır; geçersiz tamponla oyuna başlanmaz.
    for (;;) vTaskDelay(pdMS_TO_TICKS(100));
}

// Kart ya da /doom resimleri yoksa düşmanlar, eşyalar ve silah görünmez.
// Görevler başlamadan setup() içinde çağrılır; A ile oyuna devam edilir.
static void filesWarning() {
    for (;;) {
        tft.fillScreen(COL_NEARBLACK);
        tft.drawRect(5, 12, 150, 104, COL_DARKRED);
        tft.setTextSize(1);
        const char* lines[] = { sdReady ? "DOOM FILES MISSING" : "SD CARD NOT FOUND",
                                "Copy the doom folder", "to the SD card.",
                                "Enemies and items", "will be invisible.",
                                "[A] Play anyway", "[B] OS Menu" };
        const int16_t ys[] = { 20, 36, 46, 60, 70, 88, 100 };
        for (int i = 0; i < 7; i++) {
            tft.setTextColor(i == 0 ? COL_GAMEOVER : i < 5 ? COL_WHITE : COL_AMMO_VAL);
            tft.setCursor(80 - tft.textWidth(lines[i]) / 2, ys[i]);
            tft.print(lines[i]);
        }
        blockHeldDoomButtons();                  // launcher'dan basılı kalan A sayılmasın
        for (;;) {
            delay(20);
            if (!doomButtonReleased(BTN_A)) { playSound(NOTE_E5, 50); return; }
            if (!doomButtonReleased(BTN_B)) {
                playSound(NOTE_G4, 50);
                delay(200);
                osReturnToOS(tft, false);        // normalde dönmez
                break;                           // OS açılamadı: uyarıyı yeniden çiz
            }
        }
    }
}

void setup() {
    // 1) Buzzer sustur (reset sonrasi cizirti onler)
    osInitBuzzer();

    Serial.begin(115200);

    pinMode(TFT_CS, OUTPUT); digitalWrite(TFT_CS, HIGH);
    pinMode(SD_CS, OUTPUT);  digitalWrite(SD_CS, HIGH);

    SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI, -1);
    delay(50);

    sdReady = SD.begin(SD_CS, SPI, 40000000);
    initDevTools(tft);

    const esp_partition_t *os_part = esp_ota_get_next_update_partition(NULL);
    if (os_part) { esp_ota_set_boot_partition(os_part); }

    for (int i = 0; i < 3; i++) {
        fb[i] = (uint16_t*)heap_caps_malloc(160 * 128 * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!fb[i]) {
            Serial.println("KRITIK HATA: FB PSRAM'a tahsis edilemedi!");
            fb[i] = (uint16_t*)malloc(160 * 128 * 2);
        }
        if (!fb[i]) startupFailure("FRAMEBUFFER MEMORY");
        memset(fb[i], 0, 160 * 128 * 2);
    }
    fb_swap_mutex = xSemaphoreCreateMutex();
    displayMutex = xSemaphoreCreateMutex();
    gameMutex = xSemaphoreCreateMutex();
    if (!fb_swap_mutex || !displayMutex || !gameMutex) startupFailure("MUTEX MEMORY");

    // Buton pinleri ayarla
    osInitButtons();

    titlePicBuf = (uint16_t*)heap_caps_malloc(160 * 128 * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!titlePicBuf) {
        titlePicBuf = (uint16_t*)malloc(160 * 128 * 2);
    }
    if (titlePicBuf) memset(titlePicBuf, 0, 160 * 128 * 2);

    for (int i = 1; i < MAX_TEX; i++) {
        tex[i] = (uint16_t*)heap_caps_malloc(TEX_W * TEX_H * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!tex[i]) tex[i] = (uint16_t*)malloc(TEX_W * TEX_H * 2);
        if (!tex[i]) {
            startupFailure("TEXTURE MEMORY");
        }
        // Eksik/bozuk SD dosyası heap artıkları olarak çizilmesin.
        for (int y = 0; y < TEX_H; y++) for (int x = 0; x < TEX_W; x++) {
            bool wall = i <= 7 || i == 31;
            tex[i][y * TEX_W + x] = wall
                ? (((x / 8 + y / 8) & 1) ? COL_DARKGRAY : COL_NEARBLACK)
                : COL_CHROMA;
        }
    }
    for (int i = 8; i <= 13; i++) makeTex(i);
    makeFlatTexes();   // zemin/tavan flat fallback (SD BMP'leri varsa üzerine yazılır)
    // Yeni slot fallback'leri: basılı switch yoksa çıkışın normal hali
    // kullanılır (flip görünmez ama oyun bozulmaz), dekor BMP'si yoksa
    // sprite tamamen chroma = görünmez.
    memcpy(tex[TEX_EXIT_ON], tex[8], TEX_W * TEX_H * 2);
    memcpy(tex[TEX_ELEV], tex[6], TEX_W * TEX_H * 2);
    for (int i = 0; i < TEX_W * TEX_H; i++) {
        tex[ST_LAMP][i]   = COL_CHROMA;
        tex[ST_PILLAR][i] = COL_CHROMA;
        tex[ST_CBRA][i]   = COL_CHROMA;
        tex[ST_SKULLS][i] = COL_CHROMA;
    }

    bool filesOk = false;      // oynamak icin sart olan resimler okundu mu
    if (sdReady) {
        oled.begin();
        oled.clearBuffer();
        oled.setFont(u8g2_font_6x10_tr);
        oled.drawStr(4, 20, "Loading graphics...");
        oled.drawStr(10, 40, "Please wait...");
        oled.sendBuffer();

        uint8_t* fileBuf = (uint8_t*)heap_caps_malloc(80000, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!fileBuf) fileBuf = (uint8_t*)malloc(80000);

        if (fileBuf) {
            loadBMP("/doom/duvar1.bmp", 1, fileBuf);   loadBMP("/doom/duvar2.bmp", 2, fileBuf);
            loadBMP("/doom/duvar3.bmp", 3, fileBuf);   loadBMP("/doom/s_off.bmp", 4, fileBuf);
            loadBMP("/doom/s_on.bmp", 5, fileBuf);     loadBMP("/doom/kapi.bmp", 6, fileBuf);
            loadBMP("/doom/kilitli.bmp", 7, fileBuf);
            // Gizli duvar (31) normal taş duvar gibi görünür — kilitli kapı
            // dokusu gizliliği ele veriyordu; haritalarda 31'ler taş bölgelerde.
            loadBMP("/doom/duvar2.bmp", 31, fileBuf);
            loadBMP("/doom/zemin.bmp", TEX_FLOOR, fileBuf);
            loadBMP("/doom/tavan.bmp", TEX_CEIL, fileBuf);

            // Çıkış switch'i (yeşil kutu yerine Doom tarzı SW1/SW2 panel)
            if (loadBMP("/doom/cikis.bmp", 8, fileBuf)) {
                if (!loadBMP("/doom/cikis2.bmp", TEX_EXIT_ON, fileBuf))
                    memcpy(tex[TEX_EXIT_ON], tex[8], TEX_W * TEX_H * 2);
            }
            // Asansör kapı dokusu; yoksa normal kapı dokusu kullanılır
            if (!loadBMP("/doom/asansor.bmp", TEX_ELEV, fileBuf))
                memcpy(tex[TEX_ELEV], tex[6], TEX_W * TEX_H * 2);
            // Dekorasyon sprite'ları (ceset tex 33'ü yeniden kullanır)
            loadBMP("/doom/lamba.bmp", ST_LAMP, fileBuf);
            loadBMP("/doom/sutun.bmp", ST_PILLAR, fileBuf);
            loadBMP("/doom/samdan.bmp", ST_CBRA, fileBuf);
            loadBMP("/doom/kafatasi.bmp", ST_SKULLS, fileBuf);

            loadBMP("/doom/mermi.bmp", 9, fileBuf);    loadBMP("/doom/can.bmp", 10, fileBuf);
            loadBMP("/doom/anahtar.bmp", 11, fileBuf); loadBMP("/doom/armor.bmp", 43, fileBuf);

            loadBMP("/doom/t_bekle.bmp", 14, fileBuf); loadBMP("/doom/t_ates.bmp", 15, fileBuf);
            loadBMP("/doom/p_bekle.bmp", 16, fileBuf); loadBMP("/doom/p_ates.bmp", 17, fileBuf);
            loadBMP("/doom/p_cek1.bmp", 47, fileBuf);  loadBMP("/doom/p_cek2.bmp", 48, fileBuf);

            loadBMP("/doom/k_dur.bmp", 18, fileBuf);   loadBMP("/doom/k_vur.bmp", 19, fileBuf);
            loadBMP("/doom/k_sektir.bmp", 20, fileBuf);loadBMP("/doom/y_vur.bmp", 21, fileBuf);

            loadBMP("/doom/z_dur.bmp", 22, fileBuf);   loadBMP("/doom/z_yuru.bmp", 23, fileBuf);
            loadBMP("/doom/z_ates.bmp", 24, fileBuf);  loadBMP("/doom/z_dus.bmp", 25, fileBuf);
            loadBMP("/doom/z_ceset.bmp", 26, fileBuf);

            loadBMP("/doom/p_dur.bmp", 27, fileBuf);   loadBMP("/doom/p_yuru1.bmp", 28, fileBuf);
            loadBMP("/doom/p_yuru2.bmp", 29, fileBuf); loadBMP("/doom/p_isir.bmp", 30, fileBuf);
            loadBMP("/doom/p_isir2.bmp", 44, fileBuf); loadBMP("/doom/p_dus.bmp", 32, fileBuf);
            loadBMP("/doom/p_ceset.bmp", 33, fileBuf);

            loadBMP("/doom/b_dur.bmp", 34, fileBuf);   loadBMP("/doom/b_yuru.bmp", 35, fileBuf);
            loadBMP("/doom/b_ates.bmp", 36, fileBuf);  loadBMP("/doom/b_irkil.bmp", 37, fileBuf);
            loadBMP("/doom/b_dus.bmp", 38, fileBuf);   loadBMP("/doom/b_ceset.bmp", 39, fileBuf);

            loadBMP("/doom/v_dur.bmp", 40, fileBuf);   loadBMP("/doom/v_patla.bmp", 41, fileBuf);
            loadBMP("/doom/v_duman.bmp", 42, fileBuf);

            loadTitlePic(fileBuf);

            // Biri eksikse ilgili sprite görünmez kalır (chroma)
            filesOk = true;
            for (const char* f : { "mermi", "can", "anahtar", "armor", "t_bekle", "p_bekle",
                                   "z_dur", "z_yuru", "p_dur", "p_yuru1", "b_dur", "b_yuru", "v_dur" }) {
                char path[32];
                snprintf(path, sizeof(path), "/doom/%s.bmp", f);
                if (!SD.exists(path)) filesOk = false;
            }
            free(fileBuf);
        }

        SD.end();
    } else {
        oled.begin();
        oled.clearBuffer();
        oled.setFont(u8g2_font_6x10_tr);
        oled.drawStr(7, 30, "SD CARD NOT FOUND!");
        oled.sendBuffer();
    }

    digitalWrite(SD_CS, HIGH); SPI.end(); delay(50);
    initDoomDisplay();
    for (int i = 0; i < SW; i++) camXTable[i] = 2.0f * i / SW - 1.0f;
    setScreenshotMode(SCR_BGR_NOSWAP);
    tft.fillScreen(TFT_BLACK);

    analogReadResolution(12);
    tft.setTextColor(COL_RGB(255, 255, 0)); tft.setCursor(38, 60);
    tft.print("CALIBRATION...");

    bool warningShown = false;
    while (analogRead(JOY_X) < 1400 || analogRead(JOY_X) > 2600 ||
           analogRead(JOY_Y) < 1400 || analogRead(JOY_Y) > 2600) {
        if (!warningShown) {
            tft.fillScreen(TFT_BLACK);
            tft.setTextColor(COL_RED); tft.setTextSize(1);
            tft.setCursor(23, 60); tft.print("RELEASE JOYSTICK!");
            warningShown = true;
        }
        delay(50);
    }

    if (warningShown) {
        tft.fillScreen(TFT_BLACK);
        delay(300);
        tft.setTextColor(COL_RGB(255, 255, 0)); tft.setCursor(38, 60);
        tft.print("CALIBRATION...");
    }

    long sumX = 0, sumY = 0;
    for (int i = 0; i < 10; i++) {
        sumX += analogRead(JOY_X); sumY += analogRead(JOY_Y); delay(2);
    }
    joyCenterX = sumX / 10; joyCenterY = sumY / 10;
    joyRawX = joyCenterX; joyRawY = joyCenterY;

    menuDrawn = false;
    inLevelSelect = false;

    soundEnabled = osLoadSoundSetting(true);
    {
        Preferences prefs;
        prefs.begin("os", true);
        showFps = prefs.getBool("show_fps", false);
        prefs.end();
        if (prefs.begin("doom", true)) {
            skill = savedSkill = constrain((int)prefs.getUChar("skill", SKILL_NORMAL), 0, SKILL_COUNT - 1);
            prefs.end();
        }
    }
    makeKeyMessage();
    if (!filesOk) filesWarning();

    lastFrame = millis(); fpsTimer = millis();
    if (xTaskCreatePinnedToCore(TaskEngine, "TaskEngine", 30000, NULL, 2, NULL, 0) != pdPASS ||
        xTaskCreatePinnedToCore(TaskDisplay, "TaskDisplay", 10000, NULL, 2, NULL, 1) != pdPASS ||
        xTaskCreatePinnedToCore(TaskRadar, "TaskRadar", 20000, NULL, 0, NULL, 1) != pdPASS ||
        xTaskCreatePinnedToCore(TaskJoy, "TaskJoy", 2048, NULL, 1, NULL, 1) != pdPASS)
        startupFailure("TASK MEMORY");
    setGameState(STATE_MENU);
}

// ════════════════════════════════════════════════════════════
//  loop() — FreeRTOS task'ları kullanıldığı için boş
// ════════════════════════════════════════════════════════════
void loop() {
    vTaskDelete(NULL);
}
