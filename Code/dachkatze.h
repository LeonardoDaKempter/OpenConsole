// Dachkatze: Eine Katze rennt nachts über die Dächer. Über Schornsteine springen,
// unter Wäscheleinen ducken. Es wird immer schneller.
#pragma once
#include "spielrahmen.h"

namespace katze {
constexpr int DACH = 264, KX = 84;
enum Art { SCHORNSTEIN, ANTENNE, WAESCHE };
struct Hindernis { float x; int b, h; Art art; };
static Hindernis hin[5];
static float weg, tempo, hoehe, vy, naechstes;
static bool duckt;

static void neu() {
  weg = 0; tempo = 230; hoehe = 0; vy = 0; duckt = false;
  naechstes = 620;
  for (auto& h : hin) h.x = -1000;
}
static void setzen() {
  for (auto& h : hin) {
    if (h.x > -100) continue;
    int w = random(weg > 2500 ? 10 : 7);
    if (w < 5)      { h.art = SCHORNSTEIN; h.b = 22 + random(3) * 8; h.h = 32 + random(3) * 8; }
    else if (w < 7) { h.art = ANTENNE; h.b = 14; h.h = 56; }
    else            { h.art = WAESCHE; h.b = 84; h.h = 0; }
    h.x = 500;
    return;
  }
}
static bool schritt(float dt) {
  tempo = min(520.0f, tempo + 5.5f * dt);
  weg += tempo * dt;
  naechstes -= tempo * dt;
  if (naechstes <= 0) {
    setzen();
    naechstes = tempo * 0.75f + 130 + zufall(0, 260);
  }
  bool hoch = spielKnopf || spielY < -0.5f;
  bool runter = spielY > 0.5f;
  if (hoehe <= 0 && hoch && !runter) { vy = 640; hoehe = 0.1f; }
  if (hoehe > 0) {
    if (!hoch && vy > 260) vy = 260;                 // kurz drücken = kleiner Sprung
    vy -= (runter ? 4200 : 2000) * dt;
    hoehe += vy * dt;
    if (hoehe <= 0) { hoehe = 0; vy = 0; }
  }
  duckt = runter && hoehe <= 0;
  float oben = DACH - hoehe - (duckt ? 18 : 34), unten = DACH - hoehe;
  for (auto& h : hin) {
    if (h.x < -200) continue;
    h.x -= tempo * dt;
    if (h.x > KX + 20 || h.x + h.b < KX - 18) continue;
    if (h.art == WAESCHE) { if (oben < DACH - 24 && unten > DACH - 86) return false; }
    else if (unten > DACH - h.h + 3) return false;
  }
  return true;
}

static void zeichneKatze(int x, int y) {
  const Farbe fell = 0xF0A04BU, dunkel = 0xC9772AU;
  int b = hoehe > 0 ? 0 : (int)(weg / 14) % 4;       // Beinphase
  int h = duckt ? 10 : 16;
  int k = y - (duckt ? 6 : 10) - h;                  // Oberkante Körper
  int s = (b & 1) ? 2 : 0;
  for (int i = 0; i < 3; i++) kreis(x - 22 - i * 4, k + 2 - (duckt ? 0 : i * 5) + s, 3, dunkel);  // Schwanz
  int bein = y - k - h + 2;
  rechteck(x - 16 + (b < 2 ? 4 : 0), k + h - 2, 5, bein, dunkel);
  rechteck(x + 8 - (b < 2 ? 4 : 0), k + h - 2, 5, bein, dunkel);
  kasten(x - 22, k, 38, h, 7, fell);
  for (int i = 0; i < 3; i++) rechteck(x - 14 + i * 8, k, 3, 6, dunkel);
  int kx = x + 16, ky = k + (duckt ? 3 : -2);
  dreieck(kx - 9, ky - 4, kx - 7, ky - 15, kx - 1, ky - 7, fell);
  dreieck(kx + 1, ky - 7, kx + 7, ky - 15, kx + 9, ky - 4, fell);
  kreis(kx, ky, 9, fell);
  rechteck(kx + 2, ky - 3, 3, 4, DUNKEL);
  rechteck(kx + 8, ky + 1, 3, 2, 0xD94F70U);
}

static void zeichne() {
  rechteck(0, 0, BREITE, HOEHE, 0x141B3CU);
  for (int i = 0; i < 18; i++) rechteck((i * 137 + 23) % 470, 44 + (i * 53) % 100, 2, 2, 0x8E9AD0U);
  kreis(372, 74, 24, 0xF3E9C6U);
  kreis(382, 67, 21, 0x141B3CU);
  int v = (int)(weg * 0.15f);                        // ferne Häuser ziehen langsam vorbei
  for (int i = v / 64; i <= (v + BREITE) / 64; i++) {
    int x = i * 64 - v, h = 40 + (i * 37) % 62;
    rechteck(x, DACH - h, 58, h, 0x1F2A57U);
    for (int k = 0; k < 4; k++)
      if ((i * 7 + k * 5) % 3) rechteck(x + 10 + (k % 2) * 26, DACH - h + 10 + (k / 2) * 18, 9, 9, 0x6E6A55U);
  }
  rechteck(0, DACH, BREITE, HOEHE - DACH, 0x7A3B45U);
  rechteck(0, DACH, BREITE, 5, 0xB05A5EU);
  int z = (int)weg % 32;
  for (int r = 0; r < 2; r++)
    for (int x = -z - r * 16; x < BREITE; x += 32) rechteck(x, DACH + 14 + r * 20, 22, 4, 0x5E2B37U);
  for (auto& h : hin) {
    if (h.x < -120) continue;
    int x = (int)h.x;
    if (h.art == SCHORNSTEIN) {
      rechteck(x, DACH - h.h, h.b, h.h, 0xA8514AU);
      rechteck(x - 3, DACH - h.h, h.b + 6, 8, 0xD9806CU);
    } else if (h.art == ANTENNE) {
      rechteck(x + 5, DACH - h.h, 4, h.h, 0xB9C2E0U);
      rechteck(x - 4, DACH - h.h + 4, 22, 3, 0xB9C2E0U);
      rechteck(x, DACH - h.h + 14, 14, 3, 0xB9C2E0U);
    } else {
      rechteck(x - 3, DACH - 92, 4, 92, 0x8B7355U);
      rechteck(x + h.b, DACH - 92, 4, 92, 0x8B7355U);
      rechteck(x, DACH - 88, h.b, 2, HELL);
      rechteck(x + 6, DACH - 86, 22, 60, 0x4FA3D9U);
      rechteck(x + 32, DACH - 86, 20, 58, HELL);
      rechteck(x + 56, DACH - 86, 22, 60, 0xE0C04CU);
    }
  }
  zeichneKatze(KX, DACH - (int)hoehe);
  punktestand((uint32_t)(weg / 20));
}
static uint32_t punkte() { return (uint32_t)(weg / 20); }
}

static const SpielDef KATZE = {"Roof Cat", "Press or stick up: jump", "Stick down: duck",
                               "r_katze", katze::neu, katze::schritt, katze::zeichne, katze::punkte};
static void katzeStarten() { spielLauf(KATZE); }
