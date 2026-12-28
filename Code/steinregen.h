// Steinregen: Fallende Steine zu vollen Reihen ordnen.
// Steinformen und Grundablauf (Lage prüfen, Reihe löschen, neuer Stein) stammen aus esp32_ST7735_Tetris.ino,
// umgebaut auf Zeitsteuerung. Neu: Stick, Schatten, Vorschau, Stufen, Punkte, Sprengkristalle und Grafik.
#pragma once
#include "spielrahmen.h"

namespace steine {
constexpr int BRETT_B = 12, BRETT_H = 18, G = 16, X0 = 144, Y0 = 26;
struct Punkt { int8_t x, y; };
struct Form { Punkt teil[4][4]; int lagen; };
static const Form FORMEN[7] = {
  {{{{-1, 0}, {0, 0}, {1, 0}, {2, 0}}, {{0, -1}, {0, 0}, {0, 1}, {0, 2}}}, 2},
  {{{{0, -1}, {1, -1}, {0, 0}, {1, 0}}}, 1},
  {{{{-1, -1}, {-1, 0}, {0, 0}, {1, 0}}, {{-1, 1}, {0, 1}, {0, 0}, {0, -1}}, {{-1, 0}, {0, 0}, {1, 0}, {1, 1}}, {{1, -1}, {0, -1}, {0, 0}, {0, 1}}}, 4},
  {{{{-1, 0}, {0, 0}, {0, 1}, {1, 1}}, {{0, -1}, {0, 0}, {-1, 0}, {-1, 1}}}, 2},
  {{{{-1, 0}, {0, 0}, {1, 0}, {1, -1}}, {{-1, -1}, {0, -1}, {0, 0}, {0, 1}}, {{-1, 1}, {-1, 0}, {0, 0}, {1, 0}}, {{0, -1}, {0, 0}, {0, 1}, {1, 1}}}, 4},
  {{{{-1, 1}, {0, 1}, {0, 0}, {1, 0}}, {{0, -1}, {0, 0}, {1, 0}, {1, 1}}}, 2},
  {{{{-1, 0}, {0, 0}, {1, 0}, {0, -1}}, {{0, -1}, {0, 0}, {0, 1}, {-1, 0}}, {{-1, 0}, {0, 0}, {1, 0}, {0, 1}}, {{0, -1}, {0, 0}, {0, 1}, {1, 0}}}, 4},
};
static const Farbe TON[7] = {0xE07A5FU, 0x8FB339U, 0x4E8098U, 0xB56576U, 0xD9A441U, 0x6D8E7FU, 0x8E7DBEU};
constexpr uint8_t KRISTALL = 8;                        // Zusatz zur Farbe: Sprengkristall
static uint8_t feld[BRETT_B][BRETT_H];
static Punkt pos;
static int form, lage, funkel, naechste, naechsterFunkel;   // funkel = Teil mit Kristall oder -1
static int beutel[7], imBeutel, reihen;
static uint32_t score;
static float fall, blitz, seitUhr;
static int seit;
static bool drehAlt, tiefFrei;
static uint32_t volle;                                 // Bitmuster der Reihen, die gerade aufblitzen
struct Splitter { float x, y, vx, vy, rest; Farbe farbe; };
static Splitter split[20];

static int ziehen() {                                  // jede Form kommt gleich oft
  if (!imBeutel) for (int i = 0; i < 7; i++) beutel[imBeutel++] = i;
  int k = random(imBeutel), f = beutel[k];
  beutel[k] = beutel[--imBeutel];
  return f;
}
static bool passt(int px, int py, int l) {
  for (auto& q : FORMEN[form].teil[l]) {
    int x = px + q.x, y = py + q.y;
    if (x < 0 || x >= BRETT_B || y >= BRETT_H || (y >= 0 && feld[x][y])) return false;
  }
  return true;
}
static bool neuerStein() {
  form = naechste; funkel = naechsterFunkel;
  naechste = ziehen(); naechsterFunkel = random(9) == 0 ? random(4) : -1;
  lage = 0; pos = {5, 1}; fall = 0; tiefFrei = false;
  return passt(pos.x, pos.y, lage);
}
static void neu() {
  memset(feld, 0, sizeof feld);
  imBeutel = 0; reihen = 0; score = 0; blitz = 0; volle = 0; seit = 0; drehAlt = true;
  for (auto& s : split) s.rest = 0;
  naechste = ziehen(); naechsterFunkel = -1;
  neuerStein();
}
static int stufe() { return reihen / 8 + 1; }

static void drehen(int d) {
  int n = (lage + d + FORMEN[form].lagen) % FORMEN[form].lagen;
  static const Punkt weg[] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {-2, 0}, {2, 0}};
  for (auto& w : weg) if (passt(pos.x + w.x, pos.y + w.y, n)) { pos.x += w.x; pos.y += w.y; lage = n; return; }
}
static void splittern(int x, int y, Farbe c) {
  for (auto& s : split) if (s.rest <= 0) { s = {X0 + x * G + 8.f, Y0 + y * G + 8.f, zufall(-130, 130), zufall(-160, 20), 0.6f, c}; return; }
}
static bool ablegen() {
  for (int i = 0; i < 4; i++) {
    auto& q = FORMEN[form].teil[lage][i];
    int x = pos.x + q.x, y = pos.y + q.y;
    if (y < 0) return false;
    feld[x][y] = (form + 1) | (i == funkel ? KRISTALL : 0);
  }
  volle = 0;
  int n = 0;
  for (int y = 0; y < BRETT_H; y++) {
    bool voll = true;
    for (int x = 0; x < BRETT_B; x++) voll &= feld[x][y] != 0;
    if (voll) { volle |= 1u << y; n++; }
  }
  if (!n) return neuerStein();
  static const int wert[5] = {0, 100, 250, 450, 700};
  score += wert[n] * stufe();
  blitz = 0.28f;
  return true;
}
static void raeumen() {
  int n = 0;
  for (int y = 0; y < BRETT_H; y++) if (volle >> y & 1) {   // Kristalle in vollen Reihen sprengen ihre Umgebung
    n++;
    for (int x = 0; x < BRETT_B; x++) {
      if (!(feld[x][y] & KRISTALL)) continue;
      score += 80;
      for (int a = -2; a <= 2; a++) for (int b = -2; b <= 2; b++) {
        int u = x + a, v = y + b;
        if (u < 0 || u >= BRETT_B || v < 0 || v >= BRETT_H || (volle >> v & 1) || !feld[u][v]) continue;
        splittern(u, v, TON[(feld[u][v] & 7) - 1]);
        feld[u][v] = 0; score += 10;
      }
    }
  }
  for (int y = 0; y < BRETT_H; y++) if (volle >> y & 1)
    for (int x = 0; x < BRETT_B; x++) { for (int k = y; k > 0; k--) feld[x][k] = feld[x][k - 1]; feld[x][0] = 0; }
  volle = 0; reihen += n;
}
static bool schritt(float dt) {
  for (auto& s : split) if (s.rest > 0) { s.rest -= dt; s.vy += 500 * dt; s.x += s.vx * dt; s.y += s.vy * dt; }
  if (blitz > 0) { if ((blitz -= dt) <= 0) { raeumen(); return neuerStein(); } return true; }
  bool dreh = spielKnopf || spielY < -0.7f;
  if (dreh && !drehAlt) drehen(1);
  drehAlt = dreh;
  int s = fabsf(spielX) > fabsf(spielY) ? (spielX > 0.5f ? 1 : spielX < -0.5f ? -1 : 0) : 0;
  if (s != seit) { seit = s; seitUhr = 0.24f; if (s && passt(pos.x + s, pos.y, lage)) pos.x += s; }
  else if (s && (seitUhr -= dt) <= 0) { seitUhr = 0.07f; if (passt(pos.x + s, pos.y, lage)) pos.x += s; }
  bool runter = spielY > 0.6f && fabsf(spielY) > fabsf(spielX);
  if (!runter) tiefFrei = true;                        // ein neuer Stein stürzt erst nach dem Loslassen
  float dauer = max(0.09f, 0.75f - (stufe() - 1) * 0.06f);
  if (runter && tiefFrei) dauer = 0.035f;
  fall += dt;
  bool liegt = !passt(pos.x, pos.y + 1, lage);
  if (liegt) dauer = runter && tiefFrei ? 0.12f : max(dauer, 0.45f);   // kurz Zeit zum Zurechtschieben
  if (fall < dauer) return true;
  fall = 0;
  if (!liegt) { pos.y++; if (runter && tiefFrei) score++; return true; }
  return ablegen();
}
static uint32_t punkte() { return score; }

static void stein(int x, int y, uint8_t w, int g = G) {
  Farbe c = TON[(w & 7) - 1];
  rechteck(x, y, g, g, mische(c, 0x000000U, 0.35f));
  rechteck(x + 1, y + 1, g - 3, g - 3, c);
  rechteck(x + 3, y + 3, g / 3, 2, mische(c, 0xFFFFFFU, 0.4f));
  rechteck(x + g / 2, y + g / 2 + 2, g / 4, 2, mische(c, 0x000000U, 0.22f));
  if (w & KRISTALL) {
    int m = g / 2 - 1, s = 5 + ((millis() / 250) & 1);
    dreieck(x + m, y + m - s, x + m - s, y + m, x + m + s, y + m, 0xEFFFFFU);
    dreieck(x + m, y + m + s, x + m - s, y + m, x + m + s, y + m, 0x7FE7FFU);
  }
}
static void zeichne() {
  rechteck(0, 0, BREITE, HOEHE, 0x1B1A2BU);
  for (int i = 0; i < 9; i++) {                        // Felswände links und rechts
    int h = 40 + (i * 53) % 70, x = i < 5 ? i * 30 - 10 : 336 + (i - 5) * 38;
    dreieck(x, HOEHE, x + 60, HOEHE, x + 30, HOEHE - h, i & 1 ? 0x2A2740U : 0x24223AU);
  }
  kasten(X0 - 6, Y0 - 8, BRETT_B * G + 12, BRETT_H * G + 14, 6, 0x4A4568U);
  rechteck(X0, Y0 - 4, BRETT_B * G, BRETT_H * G + 4, 0x12111FU);
  for (int x = 1; x < BRETT_B; x++) rechteck(X0 + x * G, Y0, 1, BRETT_H * G, 0x1C1B2EU);
  for (int x = 0; x < BRETT_B; x++) for (int y = 0; y < BRETT_H; y++) {
    if (!feld[x][y]) continue;
    if (volle >> y & 1) rechteck(X0 + x * G, Y0 + y * G, G, G, (int)(blitz * 20) & 1 ? 0xFFFFFFU : 0xFFE9A8U);
    else stein(X0 + x * G, Y0 + y * G, feld[x][y]);
  }
  if (blitz <= 0) {
    int tief = pos.y;
    while (passt(pos.x, tief + 1, lage)) tief++;
    for (auto& q : FORMEN[form].teil[lage]) {          // Schatten: hier landet der Stein
      int x = X0 + (pos.x + q.x) * G, y = Y0 + (tief + q.y) * G;
      rechteck(x + 1, y + 1, G - 2, G - 2, 0x3A3856U); rechteck(x + 3, y + 3, G - 6, G - 6, 0x1C1B2EU);
    }
    for (int i = 0; i < 4; i++) {
      auto& q = FORMEN[form].teil[lage][i];
      if (pos.y + q.y >= 0) stein(X0 + (pos.x + q.x) * G, Y0 + (pos.y + q.y) * G, (form + 1) | (i == funkel ? KRISTALL : 0));
    }
  }
  for (auto& s : split) if (s.rest > 0) rechteck((int)s.x - 3, (int)s.y - 3, 6, 6, s.farbe);
  char b[16];
  const char* name[3] = {"Points", "Rows", "Level"};
  uint32_t wert[3] = {score, (uint32_t)reihen, (uint32_t)stufe()};
  for (int i = 0; i < 3; i++) {
    text(name[i], 16, 30 + i * 62, KLEIN, GRAU);
    snprintf(b, sizeof b, "%lu", (unsigned long)wert[i]); text(b, 16, 52 + i * 62, GROSS, HELL);
  }
  text("Next", 362, 30, KLEIN, GRAU);
  kasten(360, 52, 104, 74, 10, 0x12111FU);
  for (int i = 0; i < 4; i++) {
    auto& q = FORMEN[naechste].teil[0][i];
    stein(404 + q.x * G - (naechste < 2 ? 8 : 0), 84 + q.y * G, (naechste + 1) | (i == naechsterFunkel ? KRISTALL : 0));
  }
}
}
static const SpielDef STEINE = {"Tetris", "Stick: move and drop", "Press or stick up: rotate",
                                "r_steine", steine::neu, steine::schritt, steine::zeichne, steine::punkte};
static void steineStarten() { spielLauf(STEINE); }
