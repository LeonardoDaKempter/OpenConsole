// Display-Treiber und Zeichenhilfen.
// Das Bild entsteht in Streifen im RAM und flackert deshalb nicht. PSRAM ist nicht nötig.
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "config.h"

class Display : public lgfx::LGFX_Device {
  lgfx::Panel_ST7796 panel;
  lgfx::Bus_SPI bus;
public:
  Display() {
    auto b = bus.config();
    b.spi_host = SPI2_HOST;
    b.spi_mode = 0;
    b.freq_write = TFT_TAKT;
    b.freq_read = 16000000;
    b.spi_3wire = false;
    b.use_lock = true;
    b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = PIN_TFT_SCK;
    b.pin_mosi = PIN_TFT_MOSI;
    b.pin_miso = PIN_TFT_MISO;
    b.pin_dc = PIN_TFT_DC;
    bus.config(b);
    panel.setBus(&bus);
    auto p = panel.config();
    p.pin_cs = PIN_TFT_CS;
    p.pin_rst = PIN_TFT_RST;
    p.pin_busy = -1;
    p.panel_width = p.memory_width = 320;
    p.panel_height = p.memory_height = 480;
    p.readable = false;
    p.invert = TFT_FARBEN_INVERTIEREN;
    p.rgb_order = TFT_ROT_BLAU_TAUSCHEN;
    p.bus_shared = false;
    panel.config(p);
    setPanel(&panel);
  }
};

constexpr int BREITE = 480, HOEHE = 320, STREIFEN = 40;
typedef uint32_t Farbe;   // 0xRRGGBB

constexpr Farbe HINTERGRUND = 0x10162AU, FLAECHE = 0x1E2747U, FLAECHE2 = 0x2B3661U;
constexpr Farbe HELL = 0xF4F1E8U, GRAU = 0x98A2C4U, DUNKEL = 0x0B1020U;

static const Farbe AKZENTE[4] = {0x25A797U, 0xE8743BU, 0x7C6CF0U, 0xD94F70U};

struct Schrift { const lgfx::GFXfont* font; int hoehe; };   // hoehe = Höhe der Großbuchstaben
static const Schrift KLEIN  = {&fonts::FreeSans9pt7b, 13};
static const Schrift MITTEL = {&fonts::FreeSansBold9pt7b, 13};
static const Schrift GROSS  = {&fonts::FreeSansBold12pt7b, 17};
static const Schrift RIESIG = {&fonts::FreeSansBold24pt7b, 34};
enum Ausrichtung { LINKSB, MITTIG, RECHTSB };

static Display tft;
static LGFX_Sprite streifen(&tft);
static int streifenY = 0;        // obere Kante des Streifens, der gerade entsteht
static float abdunkeln = 0;      // 0 = normal, 1 = schwarz

static Farbe mische(Farbe a, Farbe b, float t) {
  if (t <= 0) return a;
  if (t >= 1) return b;
  Farbe e = 0;
  for (int s = 0; s <= 16; s += 8) {
    int x = (a >> s) & 255, y = (b >> s) & 255;
    e |= (Farbe)(int)(x + (y - x) * t) << s;
  }
  return e;
}
static Farbe f(Farbe c) { return mische(c, 0x000000U, abdunkeln); }
static bool imStreifen(int y, int h) { return y < streifenY + STREIFEN && y + h > streifenY; }

static void kasten(int x, int y, int w, int h, int r, Farbe c) {
  if (w > 0 && h > 0 && imStreifen(y, h)) streifen.fillSmoothRoundRect(x, y - streifenY, w, h, r, f(c));
}
static void kreis(int x, int y, int r, Farbe c) {
  if (imStreifen(y - r - 1, 2 * r + 3)) streifen.fillSmoothCircle(x, y - streifenY, r, f(c));
}
static void dreieck(int x1, int y1, int x2, int y2, int x3, int y3, Farbe c) {
  streifen.fillTriangle(x1, y1 - streifenY, x2, y2 - streifenY, x3, y3 - streifenY, f(c));
}

// Die Schriften kennen keine Umlaute, deshalb werden die Punkte selbst gesetzt.
// y ist die Oberkante der Großbuchstaben.
static void text(const char* s, int x, int y, const Schrift& schrift, Farbe c, Ausrichtung a = LINKSB) {
  int d = schrift.hoehe >= 30 ? 3 : schrift.hoehe >= 17 ? 2 : 1;
  if (!imStreifen(y - 3 * d - 2, schrift.hoehe * 3 / 2 + 3 * d + 4)) return;
  char t[64];
  struct { int stelle; bool gross; } um[8];
  int n = 0, u = 0;
  for (const uint8_t* p = (const uint8_t*)s; *p && n < 61; p++) {
    if (*p != 0xC3 || !p[1]) { t[n++] = *p; continue; }
    char b = 0; bool gross = false;
    switch (*++p) {
      case 0xA4: b = 'a'; break;
      case 0xB6: b = 'o'; break;
      case 0xBC: b = 'u'; break;
      case 0x84: b = 'A'; gross = true; break;
      case 0x96: b = 'O'; gross = true; break;
      case 0x9C: b = 'U'; gross = true; break;
      case 0x9F: t[n++] = 's'; t[n++] = 's'; continue;
      default: continue;
    }
    if (u < 8) um[u++] = {n, gross};
    t[n++] = b;
  }
  t[n] = 0;
  streifen.setFont(schrift.font);
  streifen.setTextColor(f(c));
  streifen.setTextDatum(lgfx::baseline_left);
  if (a != LINKSB) x -= streifen.textWidth(t) / (a == MITTIG ? 2 : 1);
  streifen.drawString(t, x, y + schrift.hoehe - streifenY);
  for (int i = 0; i < u; i++) {
    char b[2] = {t[um[i].stelle], 0};
    t[um[i].stelle] = 0;
    int m = x + (um[i].stelle ? streifen.textWidth(t) : 0) + streifen.textWidth(b) / 2;
    t[um[i].stelle] = b[0];
    int g = 2 * d, py = um[i].gross ? y - g - d : y;
    streifen.fillRect(m - g - d / 2, py - streifenY, g, g, f(c));
    streifen.fillRect(m + d - d / 2, py - streifenY, g, g, f(c));
  }
}

static void (*szene)() = nullptr;   // zeichnet das ganze aktuelle Bild

// Zum Display gehen nur Kacheln, die sich geändert haben. Dadurch laufen die Spiele flüssig.
constexpr int KB = 16, KH = 20;                        // Kachelgröße
static uint32_t kennung[HOEHE / KH][BREITE / KB];      // Prüfsumme je Kachel, 0 = unbekannt
static uint16_t* sendepuffer[2] = {nullptr, nullptr};  // einer wird gesendet, der andere gefüllt
static int pufferNr = 0;

static void allesNeuSenden() { memset(kennung, 0, sizeof kennung); }

static void streifenSenden() {
  const uint16_t* bildpunkte = (const uint16_t*)streifen.getBuffer();
  for (int r = 0; r < STREIFEN / KH; r++) {
    const uint16_t* reihe = bildpunkte + r * KH * BREITE;
    uint32_t* alt = kennung[streifenY / KH + r];
    int von = -1;
    for (int k = 0; k <= BREITE / KB; k++) {
      bool neu = false;
      if (k < BREITE / KB) {
        uint32_t h = 2166136261u;
        for (int z = 0; z < KH; z++) {
          const uint32_t* w = (const uint32_t*)(reihe + z * BREITE + k * KB);
          for (int i = 0; i < KB / 2; i++) h = (h ^ w[i]) * 16777619u, h ^= h >> 15;
        }
        h |= 1;
        neu = h != alt[k];
        alt[k] = h;
      }
      if (neu && von < 0) von = k;
      if (!neu && von >= 0) {
        int x = von * KB, b = (k - von) * KB;
        uint16_t* p = sendepuffer[pufferNr];
        for (int z = 0; z < KH; z++) memcpy(p + z * b, reihe + z * BREITE + x, b * 2);
        tft.waitDMA();     // erst den vorigen Puffer fertig senden
        tft.pushImageDMA(x, streifenY + r * KH, b, KH, (const lgfx::swap565_t*)p);
        pufferNr ^= 1;
        von = -1;
      }
    }
  }
}

// Baut die Zeilen y0 bis y1 neu auf.
static void bild(int y0 = 0, int y1 = HOEHE) {
  if (!szene) return;
  if (y0 < 0) y0 = 0;
  if (y1 > HOEHE) y1 = HOEHE;
  tft.startWrite();
  for (streifenY = y0 / STREIFEN * STREIFEN; streifenY < y1; streifenY += STREIFEN) {
    abdunkeln = 0;
    streifen.fillScreen(HINTERGRUND);
    szene();
    streifenSenden();
  }
  tft.waitDMA();
  tft.endWrite();
}

// Schickt das aktuelle Bild als Rohdaten (RGB565, High-Byte zuerst) über USB.
static void bildschirmfoto() {
  if (!szene) return;
  Serial.printf("\nBILD %d %d\n", BREITE, HOEHE);
  for (streifenY = 0; streifenY < HOEHE; streifenY += STREIFEN) {
    abdunkeln = 0;
    streifen.fillScreen(HINTERGRUND);
    szene();
    const uint8_t* p = (const uint8_t*)streifen.getBuffer();
    size_t rest = BREITE * STREIFEN * 2;
    uint32_t zuletzt = millis();
    while (rest && millis() - zuletzt < 1000) {
      size_t k = Serial.write(p, rest > 512 ? 512 : rest);
      if (k) zuletzt = millis(); else delay(1);
      p += k; rest -= k;
    }
  }
  Serial.flush();
}

static bool anzeigeStart(bool gedreht) {
  if (!tft.init()) return false;
  tft.setRotation(gedreht ? 1 : 3);
  tft.fillScreen(HINTERGRUND);
  streifen.setColorDepth(16);
  for (auto& p : sendepuffer) {
    p = (uint16_t*)heap_caps_malloc(BREITE * KH * 2, MALLOC_CAP_DMA);
    if (!p) return false;
  }
  return streifen.createSprite(BREITE, STREIFEN) != nullptr;
}
