const gamesData = [
  {
    "id": "01",
    "name": "DOOM",
    "category": "3D",
    "desc_en": "Doom-style raycasting engine with three levels, two weapons, a shield, a level select and three skill settings.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "3D RAYCAST"
      },
      {
        "class": "game-tag tag-core",
        "text": "ACTION"
      }
    ],
    "gallery": [
      "screenshots/DOOM/D1.png",
      "screenshots/DOOM/D2.png",
      "screenshots/DOOM/D3_gif.gif",
      "screenshots/DOOM/D4_gif.gif",
      "screenshots/DOOM/D5_gif.gif"
    ],
    "desc_tr": "Üç bölümlü, iki silahlı, kalkanlı, bölüm seçmeli ve üç zorluk düzeyli Doom tarzı raycasting motoru."
  },
  {
    "id": "02",
    "name": "MODE 7 RACING",
    "category": "3D",
    "desc_en": "Three-lap races against two rivals. Pass the checkpoints in order; the game warns you when you miss one or drive the wrong way. The OLED shows the track map.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "MODE-7"
      }
    ],
    "gallery": [
      "screenshots/Mode7/M1.png",
      "screenshots/Mode7/M2_gif.gif"
    ],
    "desc_tr": "İki rakibe karşı üç turluk yarış. Checkpoint'lerden sırayla geç; birini kaçırırsan ya da ters yöne gidersen oyun uyarır. OLED'de pist haritası görünür."
  },
  {
    "id": "03",
    "name": "WIRE-FRAME 3D",
    "category": "3D",
    "desc_en": "3D space battles against alien forces, with a radar on the OLED.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "POLYGON 3D"
      }
    ],
    "gallery": [
      "screenshots/Wireframe3D/W1.png",
      "screenshots/Wireframe3D/W2_gif.gif"
    ],
    "desc_tr": "Üç boyutlu uzay savaşları; radar OLED'de."
  },
  {
    "id": "04",
    "name": "GALACTIC STRIKE",
    "category": "Arcade",
    "desc_en": "Survive enemy fleets, collect power-ups and defeat bosses.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "SHOOT-EM-UP"
      }
    ],
    "gallery": [
      "screenshots/GalacticStrike/G1.png",
      "screenshots/GalacticStrike/G2_gif.gif"
    ],
    "desc_tr": "Düşman filolarına karşı hayatta kal, güçlendirmeleri topla ve bölüm sonu canavarlarını yen."
  },
  {
    "id": "05",
    "name": "PLATFORMER",
    "category": "Arcade",
    "desc_en": "Overcome obstacles, dodge traps, and beat three levels.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "PLATFORM"
      }
    ],
    "gallery": [
      "screenshots/Platformer/P1.png",
      "screenshots/Platformer/P2_gif.gif"
    ],
    "desc_tr": "Engelleri aş, tuzaklardan kaç ve üç bölümü geç."
  },
  {
    "id": "06",
    "name": "SPACE INVADERS",
    "desc_en": "Survive waves of incoming aliens.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "ARCADE"
      }
    ],
    "gallery": [
      "screenshots/SpaceInvaders/S1.png",
      "screenshots/SpaceInvaders/S2_gif.gif"
    ],
    "desc_tr": "Dalga dalga gelen uzaylılara karşı hayatta kal."
  },
  {
    "id": "07",
    "name": "ARKANOID",
    "desc_en": "Break all the bricks; the ball gets faster with every wave.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "ARCADE"
      }
    ],
    "gallery": [
      "screenshots/Arkanoid/A1.png",
      "screenshots/Arkanoid/A2_gif.gif"
    ],
    "desc_tr": "Tüm tuğlaları kır; top her dalgada biraz daha hızlanır."
  },
  {
    "id": "08",
    "name": "PAC-MAN",
    "desc_en": "Escape ghosts and collect all dots in the maze.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "ARCADE"
      }
    ],
    "gallery": [
      "screenshots/Pacman/P1.png",
      "screenshots/Pacman/P2_gif.gif"
    ],
    "desc_tr": "Hayaletlerden kaç, labirentteki tüm noktaları topla."
  },
  {
    "id": "09",
    "name": "FLAPPY BIRD",
    "category": "Arcade",
    "desc_en": "Fly carefully through the pipe obstacles.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "ARCADE"
      }
    ],
    "gallery": [
      "screenshots/Flappy/F1.png",
      "screenshots/Flappy/F2.png",
      "screenshots/Flappy/F3_Gif.gif"
    ],
    "desc_tr": "Boru engellerinin arasından dikkatlice uç."
  },
  {
    "id": "10",
    "name": "SNAKE",
    "category": "Arcade",
    "desc_en": "Grow your tail, don't hit the walls or yourself. After a while the arena starts to shrink; use the ghost and magnet powers to survive.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "ARCADE"
      }
    ],
    "gallery": [
      "screenshots/Snake/S1.png",
      "screenshots/Snake/S2_gif.gif"
    ],
    "desc_tr": "Kuyruğunu uzat, duvarlara ve kendine çarpma. Bir süre sonra alan daralmaya başlar; hayatta kalmak için hayalet ve mıknatıs güçlerini kullan."
  },
  {
    "id": "11",
    "name": "TETRIS",
    "category": "Puzzle",
    "desc_en": "Stack the blocks, clear the lines; speed up as the level rises.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "PUZZLE"
      },
      {
        "class": "game-tag tag-core",
        "text": "ARCADE"
      }
    ],
    "gallery": [
      "screenshots/Tetris/T1.png",
      "screenshots/Tetris/T2_gif.gif"
    ],
    "desc_tr": "Blokları yerleştir, satırları temizle; seviye yükseldikçe hızlan."
  },
  {
    "id": "12",
    "name": "DUNGEON",
    "category": "Strategy",
    "desc_en": "Top-down dungeon crawler with boss fights, a spell system, a merchant and varied biomes.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "RPG"
      },
      {
        "class": "game-tag tag-core",
        "text": "EXPLORATION"
      }
    ],
    "gallery": [
      "screenshots/Dungeon/D1.png",
      "screenshots/Dungeon/D2.png",
      "screenshots/Dungeon/D3.png",
      "screenshots/Dungeon/D4.png",
      "screenshots/Dungeon/D5_gif.gif"
    ],
    "desc_tr": "Boss savaşları, büyü sistemi, tüccar ve farklı biyomlarla top-down zindan keşfi."
  },
  {
    "id": "13",
    "name": "TOWER DEFENSE",
    "category": "Strategy",
    "desc_en": "Nine levels of wave-based strategy: place and upgrade towers, strike with lightning and call the next wave early.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "STRATEGY"
      }
    ],
    "gallery": [
      "screenshots/TowerDefense/T1.png",
      "screenshots/TowerDefense/T2.png",
      "screenshots/TowerDefense/T3_gif.gif",
      "screenshots/TowerDefense/T4_gif.gif"
    ],
    "desc_tr": "Dokuz bölümlük dalga tabanlı strateji: kule kur ve yükselt, yıldırım çarptır, sonraki dalgayı erken çağır."
  },
  {
    "id": "14",
    "name": "2048",
    "category": "Puzzle",
    "desc_en": "Combine matching numbers to reach the 2048 tile, then keep going for a higher score.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "PUZZLE"
      }
    ],
    "gallery": [
      "screenshots/Game2048/2048_1.png",
      "screenshots/Game2048/2048_2_Gif.gif"
    ],
    "desc_tr": "Aynı sayıları birleştirerek 2048 karosuna ulaş, sonra daha yüksek puan için devam et."
  },
  {
    "id": "15",
    "name": "RHYTHM",
    "category": "Music",
    "desc_en": "Three songs: hit the falling neon notes on the beat. After a pause, a 3-2-1 countdown brings you back in.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "MUSIC"
      }
    ],
    "gallery": [
      "screenshots/Rhythm/R1.png",
      "screenshots/Rhythm/R2_gif.gif"
    ],
    "desc_tr": "Üç şarkı: düşen neon notaları ritimde yakala. Pause'dan dönerken 3-2-1 geri sayımı yapılır."
  }
];

const appsData = [
  {
    "id": "01",
    "name": "SETTINGS",
    "desc_en": "Launcher settings for OFF/LOW/HIGH sound volume, live FPS overlay and high-score reset.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "APP"
      }
    ],
    "gallery": [
      "screenshots/Settings/S1.png"
    ],
    "desc_tr": "OFF/LOW/HIGH ses seviyesi, canlı FPS göstergesi ve rekor sıfırlama için launcher ayarları."
  },
  {
    "id": "02",
    "name": "FLIGHT TRACKER",
    "desc_en": "Near real-time air traffic on a satellite map, using the OpenSky Network API. Select an aircraft to see its flight path and route.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "APP"
      }
    ],
    "gallery": [
      "screenshots/Flight/F3.png",
      "screenshots/Flight/F4.png"
    ],
    "desc_tr": "OpenSky Network API ile uydu haritası üzerinde yakın zamanlı hava trafiği. Bir uçağı seçince uçtuğu yol ve rotası görünür."
  },
  {
    "id": "03",
    "name": "TOOLS",
    "desc_en": "Four tabs: stopwatch, countdown timer with alarm, metronome and joystick diagnostics.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "APP"
      }
    ],
    "gallery": [
      "screenshots/Tools/T1.png",
      "screenshots/Tools/T2.png",
      "screenshots/Tools/T3.png",
      "screenshots/Tools/T4.png"
    ],
    "desc_tr": "Dört sekme: kronometre, alarmlı geri sayım, metronom ve joystick tanı ekranı."
  },
  {
    "id": "04",
    "name": "DRAW (ETCH-A-SKETCH)",
    "desc_en": "Pixel drawing app with eight colors. The controls are shown on the OLED.",
    "tags": [
      {
        "class": "game-tag tag-core",
        "text": "APP"
      }
    ],
    "gallery": [
      "screenshots/Draw/D1.png",
      "screenshots/Draw/D2_gif.gif"
    ],
    "desc_tr": "Sekiz renkli piksel çizim uygulaması. Kontroller OLED ekranda görünür."
  }
];
