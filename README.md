<div align="right">
  <a href="README_TR.md">Türkçe</a> | <b>English</b>
</div>

<div align="center">
  <img src="docs/images/Front.jpg" alt="E-OS Console" width="350"/>
  <br/><br/>
  <h1>E-OS — ESP32-S3 Handheld Console</h1>
  <p>A handmade, dual-screen game console built on the ESP32-S3, with 15 games and 4 apps.</p>
  
  <p>
    <img src="https://img.shields.io/badge/MCU-ESP32--S3-blue?style=for-the-badge&logo=espressif" alt="ESP32-S3"/>
    <img src="https://img.shields.io/badge/OS-FreeRTOS-yellow?style=for-the-badge" alt="FreeRTOS"/>
    <img src="https://img.shields.io/badge/RAM-8MB_PSRAM-purple?style=for-the-badge" alt="PSRAM"/>
    <img src="https://img.shields.io/badge/Flash-16MB-green?style=for-the-badge" alt="Flash"/>
  </p>
  
  <h3>
    <a href="https://emir173.github.io/esp32-console/">🌐 Project Website</a>
  </h3>
  <p><a href="#15-games">Games</a> · <a href="#4-apps">Apps</a> · <a href="#controls">Controls</a> · <a href="#how-it-works">How It Works</a> · <a href="#hardware">Hardware</a> · <a href="#installation">Installation</a></p>
</div>

---

## About the Project
E-OS is a handheld console built from scratch. The launcher and the games are written in C++ for this hardware, without a ready-made UI framework or an emulator. The games are on a microSD card; you pick one from the menu and the launcher loads it.

## 15 Games

<table>
  <tr>
    <td width="33%" valign="top"><img src="docs/screenshots/DOOM/D3_gif.gif" width="240" alt="DOOM"><br/><b>DOOM</b><br/>Doom-style raycasting engine with three levels, two weapons, a shield, a level select and three skill settings.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Mode7/M2_gif.gif" width="240" alt="Mode 7 Racing"><br/><b>MODE 7 RACING</b><br/>Three-lap races against two rivals. Pass the checkpoints in order; the game warns you when you miss one or drive the wrong way. The OLED shows the track map.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Wireframe3D/W2_gif.gif" width="240" alt="Wire-Frame 3D"><br/><b>WIRE-FRAME 3D</b><br/>3D space battles against alien forces, with a radar on the OLED.</td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/screenshots/GalacticStrike/G2_gif.gif" width="240" alt="Galactic Strike"><br/><b>GALACTIC STRIKE</b><br/>Survive enemy fleets, collect power-ups and defeat bosses.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Platformer/P2_gif.gif" width="240" alt="Platformer"><br/><b>PLATFORMER</b><br/>Overcome obstacles, dodge traps, and beat three levels.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/SpaceInvaders/S2_gif.gif" width="240" alt="Space Invaders"><br/><b>SPACE INVADERS</b><br/>Survive waves of incoming aliens.</td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/screenshots/Arkanoid/A2_gif.gif" width="240" alt="Arkanoid"><br/><b>ARKANOID</b><br/>Break all the bricks; the ball gets faster with every wave.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Pacman/P2_gif.gif" width="240" alt="Pac-Man"><br/><b>PAC-MAN</b><br/>Escape ghosts and collect all dots in the maze.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Flappy/F3_Gif.gif" width="240" alt="Flappy Bird"><br/><b>FLAPPY BIRD</b><br/>Fly carefully through the pipe obstacles.</td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/screenshots/Snake/S2_gif.gif" width="240" alt="Snake"><br/><b>SNAKE</b><br/>Grow your tail, don't hit the walls or yourself. After a while the arena starts to shrink; use the ghost and magnet powers to survive.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Tetris/T2_gif.gif" width="240" alt="Tetris"><br/><b>TETRIS</b><br/>Stack the blocks, clear the lines; speed up as the level rises.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Dungeon/D5_gif.gif" width="240" alt="Dungeon"><br/><b>DUNGEON</b><br/>Top-down dungeon crawler with boss fights, a spell system, a merchant and varied biomes.</td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/screenshots/TowerDefense/T3_gif.gif" width="240" alt="Tower Defense"><br/><b>TOWER DEFENSE</b><br/>Nine levels of wave-based strategy: place and upgrade towers, strike with lightning and call the next wave early.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Game2048/2048_2_Gif.gif" width="240" alt="2048"><br/><b>2048</b><br/>Combine matching numbers to reach the 2048 tile, then keep going for a higher score.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Rhythm/R2_gif.gif" width="240" alt="Rhythm"><br/><b>RHYTHM</b><br/>Three songs: hit the falling neon notes on the beat. After a pause, a 3-2-1 countdown brings you back in.</td>
  </tr>
</table>

## 4 Apps
SETTINGS, TOOLS and DRAW run inside the launcher; FLIGHT is a separate program on the SD card.

<table>
  <tr>
    <td width="200" align="center"><img src="docs/screenshots/Settings/S1.png" width="180" alt="Settings"></td>
    <td valign="middle"><b>SETTINGS:</b> Launcher settings for OFF/LOW/HIGH sound, the FPS overlay and high-score reset. A saves, B cancels.</td>
  </tr>
  <tr>
    <td width="200" align="center"><img src="docs/screenshots/Flight/F4.png" width="180" alt="Flight Tracker"></td>
    <td valign="middle"><b>FLIGHT TRACKER:</b> Near real-time air traffic on a satellite map, using the OpenSky Network API. Select an aircraft to see its flight path and route; includes night shading, a scale bar and its own settings page. Also available as a <a href="https://github.com/emir173/ESP32-Flight-Tracker">standalone project</a>. Joystick pans, A/B zoom, C selects, D opens the settings; <b>hold D for about a second to return to the launcher</b>.</td>
  </tr>
  <tr>
    <td width="200" align="center"><img src="docs/screenshots/Tools/T1.png" width="180" alt="Tools"></td>
    <td valign="middle"><b>TOOLS:</b> Four tabs: stopwatch, countdown timer with alarm, metronome and joystick diagnostics (RAW/CTR/EMA/DIR). C switches tabs, B exits; D resets the joystick test without changing saved calibration.</td>
  </tr>
  <tr>
    <td width="200" align="center"><img src="docs/screenshots/Draw/D2_gif.gif" width="180" alt="Draw"></td>
    <td valign="middle"><b>DRAW:</b> 40×28 pixel canvas with eight colors and an OLED control HUD. Joystick moves, A draws, D erases, C changes color, joystick click clears and B exits. Drawings stay in memory until power-off; no SD saving.</td>
  </tr>
</table>

## Controls
The four buttons form a diamond: **A** top, **B** right, **C** bottom, **D** left.

- **Launcher:** the joystick moves between games and rows, A opens the selected one.
- **Game menus:** A starts the game, B returns to the launcher (C in Pac-Man).
- **Pause:** press the joystick. Then A continues, B goes to the game menu and C returns to the launcher.

| Game | Joystick | A | B | C | D |
|---|---|---|---|---|---|
| **DOOM** | Move, turn | Fire | Use, open door | Switch weapon | Shield |
| **Mode 7** | Steer (up: gas) | Gas | Brake | – | – |
| **Wire-Frame 3D** | Aim | Fire (hold) | – | – | – |
| **Galactic Strike** | Move | Fire | – | – | – |
| **Platformer** | Move | Jump | – | – | – |
| **Space Invaders** | Move | Fire (hold) | – | – | – |
| **Arkanoid** | Move | Launch ball | – | – | – |
| **Pac-Man** | Move | – | – | – | – |
| **Flappy Bird** | – | Flap | – | – | – |
| **Snake** | Turn | – | – | Ghost | Magnet |
| **Tetris** | Move, soft drop | Rotate right | – | Rotate left | Hard drop |
| **Dungeon** | Move | Attack, interact | Spellbook | Inventory | – |
| **Tower Defense** | Move cursor | Build, manage tower | Lightning | – | Next wave |
| **2048** | Slide tiles | – | – | – | Continue after 2048 |
| **Rhythm** | – | Lane 2 | Lane 4 | Lane 3 | Lane 1 |

## How It Works
- **Launcher:** an animated carousel menu drawn with double buffering. It reads the selected game from the SD card, writes it to flash and restarts into it.
- **Two cores:** DOOM runs its engine on Core 0 and draws both screens on Core 1, with triple buffering. The other games have their own drawing loops.
- **Common settings:** the sound level (OFF/LOW/HIGH) and the FPS overlay apply to all games.
- **Records:** high scores are stored in the internal flash and stay after power-off.

## Hardware

### Parts

| Part | Details |
|---|---|
| ESP32-S3 N16R8 board | Dual-core, 240 MHz, 16 MB flash, 8 MB OPI PSRAM |
| ST7735 TFT module | 160x128 color, SPI; the main screen |
| SH1106 OLED module | 128x64, I2C; radar, map or score in some games |
| microSD card module | SPI, plus a FAT32 card |
| Analog joystick module | Two axes and a click |
| 4 push buttons | A, B, C, D |
| Passive buzzer module | Driven by a BC547 transistor and a 1 kΩ resistor |
| 2 × 4.7 kΩ resistors | Pull-ups for the OLED's I2C lines |

The console is powered over USB.

### Circuit Schematic

<div align="center">
  <img src="docs/images/schematic.png" alt="E-OS Circuit Schematic" width="100%"/>
</div>

### Pins

| Module | GPIO pins |
|---|---|
| TFT | SCK **12** · MOSI **11** · CS **15** · DC **41** |
| microSD | SCK **12** · MOSI **11** · MISO **42** · CS **10** |
| OLED | SDA **8** · SCL **9** |
| Joystick | X **1** · Y **2** · SW **18** |
| Buttons | A **3** · B **21** · C **6** · D **4** |
| Buzzer | **5** |

The TFT and the microSD module share SCK and MOSI. The TFT's RST and BLK pins go to 3.3 V.

## Installation

### Required Libraries
- `TFT_eSPI` — TFT display driver (ST7735)
- `U8g2` — OLED display driver (SH1106)
- `SD` — SD card access
- `Preferences` — NVS high-score saving

### Arduino IDE Setup
1. **ESP32 boards:** Install the **esp32 by Espressif** board package in the Arduino IDE. The current version is built with 3.3.12, TFT_eSPI 2.5.43 and U8g2 2.36.19.
2. **TFT_eSPI setup:** Copy the `User_Setup.h` file into your TFT_eSPI library folder:
   ```
   Windows: C:\Users\<user>\Documents\Arduino\libraries\TFT_eSPI\User_Setup.h
   ```
3. **Board settings (Arduino IDE):**
   - Board: **ESP32S3 Dev Module**
   - Flash Size: **16MB (128Mb)**
   - PSRAM: **OPI PSRAM**
   - Partition Scheme: **Custom** (uses the `partitions.csv` in each folder)
   - USB CDC On Boot: **Enabled** (needed for the screenshot tools)

   Leave the other settings at their defaults.

### Installing on the Console
1. **SD card:** Format a microSD card as FAT32 and copy everything **inside** `sd_card_files/` to its root, including the `doom` folder. The games are already compiled there, so you don't have to build them yourself.
2. **Launcher:** Open `launcher/launcher.ino`, apply the board settings above and upload it over USB.
3. **Play:** Insert the card, restart the console and pick a game. The launcher copies the game from the card to flash; opening the same game again skips this step.
4. **Flight Tracker (optional):** Create a file named `flight_wifi.txt` in the root of the card, with your 2.4 GHz Wi-Fi name on the first line and the password on the second. It works without an OpenSky account, but then it updates only about every 15 minutes; for faster updates see `flight/flight_config.h`. The file is plain text, so be careful who you give the card to. Without it you can still browse the map, but no aircraft appear.

To build a game yourself, open its `.ino` file, use *Sketch → Export Compiled Binary* and copy the application `.bin` to the card under the name used in `sd_card_files/`.

## Screenshots Over USB
The tools in `tools/` save screenshots and GIFs from the running game over USB:

```
pip install numpy pillow pyserial
python tools/capture.py --scale 4
python tools/capture_gif.py --scale 4 --seconds 10
```
Close the Arduino Serial Monitor first. `record_video.py` also needs `opencv-python`.

## License
The code is released under the [MIT License](LICENSE).
