<div align="right">
  <b>Türkçe</b> | <a href="README.md">English</a>
</div>

<div align="center">
  <img src="docs/images/Front.jpg" alt="E-OS Console" width="350"/>
  <br/><br/>
  <h1>E-OS — ESP32-S3 El Konsolu</h1>
  <p>ESP32-S3 ile yapılmış, 15 oyunu ve 4 uygulaması olan, çift ekranlı el yapımı oyun konsolu.</p>
  
  <p>
    <img src="https://img.shields.io/badge/MCU-ESP32--S3-blue?style=for-the-badge&logo=espressif" alt="ESP32-S3"/>
    <img src="https://img.shields.io/badge/OS-FreeRTOS-yellow?style=for-the-badge" alt="FreeRTOS"/>
    <img src="https://img.shields.io/badge/RAM-8MB_PSRAM-purple?style=for-the-badge" alt="PSRAM"/>
    <img src="https://img.shields.io/badge/Flash-16MB-green?style=for-the-badge" alt="Flash"/>
  </p>
  
  <h3>
    <a href="https://emir173.github.io/esp32-console/">🌐 Proje Web Sitesi</a>
  </h3>
  <p><a href="#15-oyun">Oyunlar</a> · <a href="#4-uygulama">Uygulamalar</a> · <a href="#kontroller">Kontroller</a> · <a href="#nasıl-çalışır">Nasıl Çalışır</a> · <a href="#donanım">Donanım</a> · <a href="#kurulum">Kurulum</a></p>
</div>

---

## Proje Hakkında
E-OS, sıfırdan yapılmış bir el konsoludur. Launcher ve oyunlar hazır bir arayüz ya da emülatör kullanılmadan, bu donanım için C++ ile yazıldı. Oyunlar microSD karttadır; menüden birini seçersiniz, launcher onu yükler.

## 15 Oyun

<table>
  <tr>
    <td width="33%" valign="top"><img src="docs/screenshots/DOOM/D3_gif.gif" width="240" alt="DOOM"><br/><b>DOOM</b><br/>Üç bölümlü, iki silahlı, kalkanlı, bölüm seçmeli ve üç zorluk düzeyli Doom tarzı raycasting motoru.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Mode7/M2_gif.gif" width="240" alt="Mode 7 Racing"><br/><b>MODE 7 RACING</b><br/>İki rakibe karşı üç turluk yarış. Checkpoint'lerden sırayla geç; birini kaçırırsan ya da ters yöne gidersen oyun uyarır. OLED'de pist haritası görünür.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Wireframe3D/W2_gif.gif" width="240" alt="Wire-Frame 3D"><br/><b>WIRE-FRAME 3D</b><br/>Üç boyutlu uzay savaşları; radar OLED'de.</td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/screenshots/GalacticStrike/G2_gif.gif" width="240" alt="Galactic Strike"><br/><b>GALACTIC STRIKE</b><br/>Düşman filolarına karşı hayatta kal, güçlendirmeleri topla ve bölüm sonu canavarlarını yen.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Platformer/P2_gif.gif" width="240" alt="Platformer"><br/><b>PLATFORMER</b><br/>Engelleri aş, tuzaklardan kaç ve üç bölümü geç.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/SpaceInvaders/S2_gif.gif" width="240" alt="Space Invaders"><br/><b>SPACE INVADERS</b><br/>Dalga dalga gelen uzaylılara karşı hayatta kal.</td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/screenshots/Arkanoid/A2_gif.gif" width="240" alt="Arkanoid"><br/><b>ARKANOID</b><br/>Tüm tuğlaları kır; top her dalgada biraz daha hızlanır.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Pacman/P2_gif.gif" width="240" alt="Pac-Man"><br/><b>PAC-MAN</b><br/>Hayaletlerden kaç, labirentteki tüm noktaları topla.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Flappy/F3_Gif.gif" width="240" alt="Flappy Bird"><br/><b>FLAPPY BIRD</b><br/>Boru engellerinin arasından dikkatlice uç.</td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/screenshots/Snake/S2_gif.gif" width="240" alt="Snake"><br/><b>SNAKE</b><br/>Kuyruğunu uzat, duvarlara ve kendine çarpma. Bir süre sonra alan daralmaya başlar; hayatta kalmak için hayalet ve mıknatıs güçlerini kullan.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Tetris/T2_gif.gif" width="240" alt="Tetris"><br/><b>TETRIS</b><br/>Blokları yerleştir, satırları temizle; seviye yükseldikçe hızlan.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Dungeon/D5_gif.gif" width="240" alt="Dungeon"><br/><b>DUNGEON</b><br/>Boss savaşları, büyü sistemi, tüccar ve farklı biyomlarla top-down zindan keşfi.</td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/screenshots/TowerDefense/T3_gif.gif" width="240" alt="Tower Defense"><br/><b>TOWER DEFENSE</b><br/>Dokuz bölümlük dalga tabanlı strateji: kule kur ve yükselt, yıldırım çarptır, sonraki dalgayı erken çağır.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Game2048/2048_2_Gif.gif" width="240" alt="2048"><br/><b>2048</b><br/>Aynı sayıları birleştirerek 2048 karosuna ulaş, sonra daha yüksek puan için devam et.</td>
    <td width="33%" valign="top"><img src="docs/screenshots/Rhythm/R2_gif.gif" width="240" alt="Rhythm"><br/><b>RHYTHM</b><br/>Üç şarkı: düşen neon notaları ritimde yakala. Pause'dan dönerken 3-2-1 geri sayımı yapılır.</td>
  </tr>
</table>

## 4 Uygulama
SETTINGS, TOOLS ve DRAW launcher'ın içinde çalışır; FLIGHT, SD karttaki ayrı bir programdır.

<table>
  <tr>
    <td width="200" align="center"><img src="docs/screenshots/Settings/S1.png" width="180" alt="Settings"></td>
    <td valign="middle"><b>SETTINGS:</b> OFF/LOW/HIGH ses, FPS göstergesi ve rekor sıfırlama için launcher ayarları. A kaydeder, B iptal eder.</td>
  </tr>
  <tr>
    <td width="200" align="center"><img src="docs/screenshots/Flight/F4.png" width="180" alt="Flight Tracker"></td>
    <td valign="middle"><b>FLIGHT TRACKER:</b> OpenSky Network API ile uydu haritası üzerinde yakın zamanlı hava trafiği. Bir uçağı seçince uçtuğu yol ve rotası görünür; gece gölgesi, ölçek çubuğu ve kendi ayar sayfası vardır. <a href="https://github.com/emir173/ESP32-Flight-Tracker">Ayrı bir proje</a> olarak da yayındadır. Joystick kaydırır, A/B yakınlaştırır ve uzaklaştırır, C seçer, D ayarları açar; <b>launcher'a dönmek için D'yi yaklaşık bir saniye basılı tutun</b>.</td>
  </tr>
  <tr>
    <td width="200" align="center"><img src="docs/screenshots/Tools/T1.png" width="180" alt="Tools"></td>
    <td valign="middle"><b>TOOLS:</b> Dört sekme: kronometre, alarmlı geri sayım, metronom ve joystick testi (RAW/CTR/EMA/DIR). C sekme değiştirir, B çıkar; D kayıtlı kalibrasyonu değiştirmeden joystick testini sıfırlar.</td>
  </tr>
  <tr>
    <td width="200" align="center"><img src="docs/screenshots/Draw/D2_gif.gif" width="180" alt="Draw"></td>
    <td valign="middle"><b>DRAW:</b> Sekiz renkli 40×28 piksel tuval ve OLED kontrol paneli. Joystick hareket, A çizim, D silgi, C renk, joystick tıklaması temizleme, B çıkış. Çizim güç kesilene kadar bellekte kalır; SD kaydı yoktur.</td>
  </tr>
</table>

## Kontroller
Dört tuş baklava biçiminde dizilidir: **A** üstte, **B** sağda, **C** altta, **D** solda.

- **Launcher:** joystick oyunlar ve satırlar arasında gezer, A seçili olanı açar.
- **Oyun menüleri:** A oyunu başlatır, B launcher'a döner (Pac-Man'de C).
- **Pause:** joystick'e basın. Sonra A devam ettirir, B oyun menüsüne, C launcher'a döner.

| Oyun | Joystick | A | B | C | D |
|---|---|---|---|---|---|
| **DOOM** | Hareket, dönüş | Ateş | Kullan, kapı aç | Silah değiştir | Kalkan |
| **Mode 7** | Direksiyon (yukarı: gaz) | Gaz | Fren | – | – |
| **Wire-Frame 3D** | Nişan | Ateş (basılı tut) | – | – | – |
| **Galactic Strike** | Hareket | Ateş | – | – | – |
| **Platformer** | Hareket | Zıpla | – | – | – |
| **Space Invaders** | Hareket | Ateş (basılı tut) | – | – | – |
| **Arkanoid** | Hareket | Topu fırlat | – | – | – |
| **Pac-Man** | Hareket | – | – | – | – |
| **Flappy Bird** | – | Kanat çırp | – | – | – |
| **Snake** | Yön | – | – | Hayalet | Mıknatıs |
| **Tetris** | Hareket, hızlı indir | Sağa döndür | – | Sola döndür | Anında düşür |
| **Dungeon** | Hareket | Saldır, etkileşim | Büyü kitabı | Envanter | – |
| **Tower Defense** | İmleç | Kule kur, yönet | Yıldırım | – | Sonraki dalga |
| **2048** | Karoları kaydır | – | – | – | 2048'den sonra devam |
| **Rhythm** | – | 2. şerit | 4. şerit | 3. şerit | 1. şerit |

## Nasıl Çalışır
- **Launcher:** çift tamponla çizilen, dönen animasyonlu bir menüdür. Seçilen oyunu SD karttan okur, flash'a yazar ve konsolu o oyunla yeniden başlatır.
- **İki çekirdek:** DOOM'un motoru Core 0'da çalışır, iki ekranı Core 1 üçlü tamponla çizer. Öteki oyunların kendi çizim döngüleri vardır.
- **Ortak ayarlar:** ses düzeyi (OFF/LOW/HIGH) ve FPS göstergesi bütün oyunlarda geçerlidir.
- **Rekorlar:** en yüksek puanlar dahili flash'ta saklanır, güç kesilince silinmez.

## Donanım

### Parçalar

| Parça | Ayrıntı |
|---|---|
| ESP32-S3 N16R8 kartı | Çift çekirdek, 240 MHz, 16 MB flash, 8 MB OPI PSRAM |
| ST7735 TFT modülü | 160x128 renkli, SPI; ana ekran |
| SH1106 OLED modülü | 128x64, I2C; bazı oyunlarda radar, harita ya da skor |
| microSD kart modülü | SPI; ayrıca FAT32 bir kart |
| Analog joystick modülü | İki eksen ve tıklama |
| 4 buton | A, B, C, D |
| Pasif buzzer modülü | BC547 transistör ve 1 kΩ dirençle sürülür |
| 2 adet 4,7 kΩ direnç | OLED'in I2C hatları için pull-up |

Konsol USB'den beslenir.

### Devre Şeması

<div align="center">
  <img src="docs/images/schematic.png" alt="E-OS Devre Şeması" width="100%"/>
</div>

### Pinler

| Modül | GPIO pinleri |
|---|---|
| TFT | SCK **12** · MOSI **11** · CS **15** · DC **41** |
| microSD | SCK **12** · MOSI **11** · MISO **42** · CS **10** |
| OLED | SDA **8** · SCL **9** |
| Joystick | X **1** · Y **2** · SW **18** |
| Butonlar | A **3** · B **21** · C **6** · D **4** |
| Buzzer | **5** |

TFT ve microSD modülü SCK ile MOSI hattını paylaşır. TFT'nin RST ve BLK pinleri 3,3 V'a bağlıdır.

## Kurulum

### Gerekli Kütüphaneler
- `TFT_eSPI` — TFT ekran sürücüsü (ST7735)
- `U8g2` — OLED ekran sürücüsü (SH1106)
- `SD` — SD kart erişimi
- `Preferences` — NVS yüksek skor kaydı

### Arduino IDE Ayarları
1. **ESP32 kartları:** Arduino IDE'de **esp32 by Espressif** kart paketini kurun. Güncel sürüm 3.3.12, TFT_eSPI 2.5.43 ve U8g2 2.36.19 ile derlenmiştir.
2. **TFT_eSPI kurulumu:** `User_Setup.h` dosyasını TFT_eSPI kütüphane klasörüne kopyalayın:
   ```
   Windows: C:\Users\<kullanıcı>\Documents\Arduino\libraries\TFT_eSPI\User_Setup.h
   ```
3. **Board ayarları (Arduino IDE):**
   - Board: **ESP32S3 Dev Module**
   - Flash Size: **16MB (128Mb)**
   - PSRAM: **OPI PSRAM**
   - Partition Scheme: **Custom** (her klasördeki `partitions.csv` kullanılır)
   - USB CDC On Boot: **Enabled** (ekran görüntüsü araçları için gerekli)

   Öteki ayarları varsayılan değerinde bırakın.

### Konsola Yükleme
1. **SD kart:** microSD kartı FAT32 olarak biçimlendirin ve `sd_card_files/` klasörünün **içindeki** her şeyi, `doom` klasörü dahil, kartın köküne kopyalayın. Oyunlar orada derlenmiş durumdadır; kendiniz derlemeniz gerekmez.
2. **Launcher:** `launcher/launcher.ino` dosyasını açın, yukarıdaki board ayarlarını yapın ve USB ile yükleyin.
3. **Oynayın:** Kartı takın, konsolu yeniden başlatın ve bir oyun seçin. Launcher oyunu karttan flash'a kopyalar; aynı oyunu yeniden açınca bu adım atlanır.
4. **Flight Tracker (isteğe bağlı):** Kartın kökünde `flight_wifi.txt` adlı bir dosya oluşturun; ilk satıra 2.4 GHz Wi-Fi adınızı, ikinci satıra parolayı yazın. OpenSky hesabı olmadan da çalışır, ama o zaman yaklaşık 15 dakikada bir güncellenir; daha sık güncelleme için `flight/flight_config.h` dosyasına bakın. Dosya düz metindir, kartı kime verdiğinize dikkat edin. Bu dosya olmadan haritada gezebilirsiniz, ama uçaklar görünmez.

Bir oyunu kendiniz derlemek için `.ino` dosyasını açın, *Sketch → Export Compiled Binary* komutunu kullanın ve uygulama `.bin` dosyasını `sd_card_files/` içindeki adıyla karta kopyalayın.

## USB'den Ekran Görüntüsü
`tools/` klasöründeki araçlar, çalışan oyunun ekran görüntüsünü ve GIF'ini USB üzerinden kaydeder:

```
pip install numpy pillow pyserial
python tools/capture.py --scale 4
python tools/capture_gif.py --scale 4 --seconds 10
```
Önce Arduino Seri Monitörü'nü kapatın. `record_video.py` için ayrıca `opencv-python` gerekir.

## Lisans
Kod [MIT Lisansı](LICENSE) ile yayımlanır.
