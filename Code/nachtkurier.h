// Nachtkurier: Mit dem Lieferwagen durch die Nacht. Pakete einsammeln, dem Verkehr ausweichen
// und die Pakete an den leuchtenden Zielen am unteren Straßenrand abgeben, bevor die Zeit abläuft.
#pragma once
#include "spielrahmen.h"

namespace kurier {
constexpr int STR_OBEN = 98, SPUR = 42, STR_UNTEN = STR_OBEN + 4 * SPUR, WX = 104;   // obere zwei Spuren: Gegenverkehr
struct Auto { float x, v; int spur, lang; Farbe farbe; bool da; };
struct Ding { float x, y; uint8_t typ; bool da; };     // 0 Paket, 1 Werkzeug
static Auto autos[12];
static Ding ding[8];
static float weg, tempo, y, zeit, schutz, naechstesAuto, naechstesDing, zielX, popRest, ruckeln;
static int pakete, herzen, geliefert;
static uint32_t score;
static char popText[24];

static float spurMitte(int s) { return STR_OBEN + s * SPUR + SPUR / 2; }
static void neu() {
  for (auto& a : autos) a.da = false;
  for (auto& d : ding) d.da = false;
  weg = 0; tempo = 180; y = spurMitte(2); zeit = 45; schutz = 0; popRest = 0; ruckeln = 0;
  naechstesAuto = 500; naechstesDing = 200; zielX = 1900;
  pakete = 0; herzen = 3; geliefert = 0; score = 0;
}
static void melden(const char* s) { strlcpy(popText, s, sizeof popText); popRest = 1.2f; }

static void autoSetzen() {
  static const Farbe lack[6] = {0x5B8DEFU, 0xD8DCE8U, 0xC94F4FU, 0x3FA796U, 0x8C6BC8U, 0xE0B040U};
  int s = random(4);
  bool belegt[4] = {};
  int zahl = 0;
  for (auto& a : autos) if (a.da && a.x > 330) belegt[a.spur] = true;
  for (bool b : belegt) zahl += b;
  if (belegt[s] || zahl >= 3) return;                  // eine Spur bleibt immer frei
  for (auto& a : autos) {
    if (a.da) continue;
    bool laster = random(5) == 0;
    a = {BREITE + 60.f, s < 2 ? -zufall(50, 90) : zufall(50, 100), s, laster ? 84 : 46, lack[random(6)], true};
    return;
  }
}
static bool schritt(float dt) {
  float soll = 215 + min(120.0f, weg * 0.004f) + (spielX > 0 ? 130 : 100) * spielX;
  tempo += (soll - tempo) * min(1.0f, 2.5f * dt);
  y = constrain(y + spielY * 270 * dt, STR_OBEN + 16.f, STR_UNTEN - 16.f);
  weg += tempo * dt;
  zeit -= dt; schutz = max(0.0f, schutz - dt); popRest = max(0.0f, popRest - dt); ruckeln = max(0.0f, ruckeln - dt);
  if ((naechstesAuto -= tempo * dt) <= 0) { autoSetzen(); naechstesAuto = zufall(230, 400) - min(130.0f, weg * 0.004f); }
  if ((naechstesDing -= tempo * dt) <= 0) {
    naechstesDing = zufall(260, 520);
    for (auto& d : ding) if (!d.da) { d = {BREITE + 30.f, spurMitte(random(4)), (uint8_t)(herzen < 3 && random(7) == 0), true}; break; }
  }
  for (auto& a : autos) {
    if (!a.da) continue;
    a.x += (a.v - tempo) * dt;
    for (auto& b : autos)                              // nicht auf den Vordermann auffahren
      if (&a != &b && b.da && b.spur == a.spur && b.x < a.x && a.x - b.x < (a.lang + b.lang) / 2 + 24) { if (a.spur < 2) a.v = b.v; else b.v = min(b.v, a.v); }
    if (a.x < -80) { a.da = false; continue; }
    if (schutz <= 0 && fabsf(a.x - WX) < (a.lang + 48) / 2 - 3 && fabsf(spurMitte(a.spur) - y) < 23) {
      herzen--; schutz = 2; tempo *= 0.35f; ruckeln = 0.35f;
      if (pakete > 0) { pakete--; melden("Parcel lost!"); } else melden("Crash!");
      if (herzen <= 0) return false;
    }
  }
  for (auto& d : ding) {
    if (!d.da) continue;
    d.x -= tempo * dt;
    if (d.x < -30) d.da = false;
    else if (fabsf(d.x - WX) < 36 && fabsf(d.y - y) < 25) {
      if (d.typ == 1) { d.da = false; herzen = min(3, herzen + 1); melden("Repaired!"); }
      else if (pakete < 3) { d.da = false; pakete++; score += 5; }
      else if (popRest <= 0) melden("Van is full!");
    }
  }
  zielX -= tempo * dt;
  if (pakete > 0 && fabsf(zielX - WX) < 62 && y > STR_UNTEN - 46) {
    static const int lohn[4] = {0, 50, 120, 220};
    char b[24];
    score += lohn[pakete]; geliefert += pakete;
    zeit = min(60.0f, zeit + 6 + 4 * pakete);
    snprintf(b, sizeof b, "Delivered! +%d", lohn[pakete]); melden(b);
    pakete = 0;
    zielX = zufall(1700, 2500);
  } else if (zielX < -90) zielX = zufall(1300, 2000);
  return zeit > 0;
}
static uint32_t punkte() { return score + (uint32_t)(weg / 200); }

static void paket(int x, int py, int g = 11) {
  kasten(x - g, py - g + 2, 2 * g, 2 * g - 4, 2, 0xC68B4EU);
  rechteck(x - 2, py - g + 2, 5, 2 * g - 4, 0xF0D9A8U);
}
static void herz(int x, int hy, Farbe c) { kreis(x - 4, hy, 4, c); kreis(x + 4, hy, 4, c); dreieck(x - 8, hy + 2, x + 8, hy + 2, x, hy + 11, c); }
static void wagen(int x, int wy, int lang, Farbe c, bool rechts, bool liefer) {
  int l = x - lang / 2, h = lang > 60 ? 26 : 22, o = wy - h / 2;
  if (!imStreifen(o - 3, h + 6)) return;
  for (int k = 0; k < 2; k++) { rechteck(l + 7 + k * (lang - 24), o - 2, 10, h + 4, 0x11131CU); }
  kasten(l, o, lang, h, 5, c);
  int nase = rechts ? l + lang : l, r = rechts ? -1 : 1;
  int s = nase + r * (lang > 60 ? 12 : 16);
  rechteck(min(s, s + r * 7), o + 3, 7, h - 6, 0x1A2338U);                // Windschutzscheibe
  if (lang > 60) rechteck(rechts ? l + 3 : l + 24, o + 3, lang - 28, h - 6, mische(c, 0xFFFFFFU, 0.35f));
  else if (!liefer) rechteck(rechts ? l + 6 : l + lang - 11, o + 4, 5, h - 8, 0x1A2338U);
  for (int k = 0; k < 2; k++) {
    rechteck(rechts ? nase - 3 : nase, o + 3 + k * (h - 10), 3, 4, 0xFFF3C0U);
    rechteck(rechts ? l : l + lang - 3, o + 3 + k * (h - 10), 3, 4, 0xE0383CU);
  }
}
static void zeichne() {
  // Drei Viertel wechseln sich ab
  static const Farbe HIMMEL[3] = {0x171B3AU, 0x10283AU, 0x1C2230U}, HAUS[3] = {0x3B3560U, 0x2C5566U, 0x2F4A3EU}, RAND[3] = {0x2F3A44U, 0x3A3F48U, 0x24402FU};
  int w = (int)weg, viertel = (int)(weg / 7000) % 3;
  rechteck(0, 34, BREITE, STR_OBEN - 34, HIMMEL[viertel]);
  for (int i = w / 90; i <= (w + BREITE) / 90; i++) {  // Häuser oben, scrollen mit der Straße
    int x = i * 90 - w, h = 26 + (i * 37) % 26;
    if (viertel == 2) { dreieck(x + 5, 90, x + 45, 90, x + 25, 90 - h - 4, HAUS[2]); dreieck(x + 45, 90, x + 85, 90, x + 65, 90 - h + 8, HAUS[2]); continue; }
    rechteck(x, 90 - h, 82, h, HAUS[viertel]);
    if (viertel == 0) dreieck(x - 3, 90 - h, x + 85, 90 - h, x + 41, 90 - h - 9, 0x5A3F55U);
    for (int k = 0; k < 4; k++) if ((i * 5 + k * 3) % 4) rechteck(x + 9 + k * 18, 90 - h + 8, 9, 11, (i + k) % 3 ? 0xE9BE62U : 0x8FA6C8U);
  }
  rechteck(0, 90, BREITE, 8, 0x6A7080U);
  rechteck(0, STR_OBEN, BREITE, 4 * SPUR, 0x2A2E3AU);
  for (int s = 1; s < 4; s++) {
    if (s == 2) { rechteck(0, STR_OBEN + 2 * SPUR - 3, BREITE, 2, 0xE2B640U); rechteck(0, STR_OBEN + 2 * SPUR + 2, BREITE, 2, 0xE2B640U); continue; }
    for (int x = -(w % 64); x < BREITE; x += 64) rechteck(x, STR_OBEN + s * SPUR - 1, 30, 3, 0x7E8596U);
  }
  rechteck(0, STR_UNTEN, BREITE, 8, 0x6A7080U);
  rechteck(0, STR_UNTEN + 8, BREITE, HOEHE - STR_UNTEN - 8, RAND[viertel]);
  for (int i = w / 120; i <= (w + BREITE + 40) / 120; i++) {   // Laternen und Büsche unten
    int x = i * 120 - w;
    rechteck(x, STR_UNTEN + 14, 4, 34, 0x8B93A8U); kreis(x + 2, STR_UNTEN + 14, 6, 0xFFE9A0U);
    kreis(x + 58, STR_UNTEN + 34, 11, 0x2F6B4CU); kreis(x + 70, STR_UNTEN + 38, 9, 0x2F6B4CU);
  }
  int z = (int)zielX;
  if (z > -90 && z < BREITE + 90) {                    // Lieferziel
    Farbe c = pakete ? ((millis() / 250) & 1 ? 0x54E08AU : 0x36B86AU) : 0x4A6356U;
    rechteck(z - 55, STR_UNTEN - 40, 110, 4, c); rechteck(z - 55, STR_UNTEN - 6, 110, 4, c);
    rechteck(z - 55, STR_UNTEN - 40, 4, 38, c); rechteck(z + 51, STR_UNTEN - 40, 4, 38, c);
    kasten(z - 40, STR_UNTEN + 10, 80, 44, 4, 0x9A5B4AU);
    rechteck(z - 8, STR_UNTEN + 26, 16, 28, c);
    rechteck(z - 32, STR_UNTEN + 20, 14, 14, 0xF3D27AU); rechteck(z + 18, STR_UNTEN + 20, 14, 14, 0xF3D27AU);
  }
  for (auto& d : ding) if (d.da) {
    if (d.typ == 0) paket((int)d.x, (int)d.y);
    else { kreis((int)d.x, (int)d.y, 12, HELL); herz((int)d.x, (int)d.y - 3, 0xE0383CU); }
  }
  int vy = (int)y + (ruckeln > 0 ? (int)(ruckeln * 40) % 5 - 2 : 0);
  dreieck(WX + 24, vy, WX + 120, vy - 24, WX + 120, vy + 24, 0x3B4050U);   // Scheinwerfer
  for (auto& a : autos) if (a.da) wagen((int)a.x, (int)spurMitte(a.spur), a.lang, a.farbe, a.spur >= 2, false);
  if (schutz <= 0 || (int)(schutz * 10) % 2 == 0) {
    wagen(WX, vy, 50, AKZENTE[einst.farbe], true, true);
    for (int i = 0; i < pakete; i++) paket(WX - 17 + i * 12, vy, 6);
  }
  rechteck(0, 0, BREITE, 34, DUNKEL);
  for (int i = 0; i < 3; i++) herz(20 + i * 24, 13, i < herzen ? 0xE0383CU : FLAECHE2);
  for (int i = 0; i < 3; i++) if (i < pakete) paket(108 + i * 26, 17, 9); else kasten(99 + i * 26, 10, 18, 14, 2, FLAECHE2);
  kasten(196, 10, 144, 15, 7, FLAECHE2);
  if (zeit > 8 || (int)(zeit * 4) & 1) kasten(198, 12, (int)(140 * constrain(zeit / 60, 0.0f, 1.0f)), 11, 5, zeit > 12 ? 0x4CC26BU : 0xE0524DU);
  if (zielX > BREITE && pakete) {
    char b[16]; snprintf(b, sizeof b, "Goal %d m", (int)(zielX / 10)); text(b, 462, 296, MITTEL, 0x54E08AU, RECHTSB);
  }
  if (popRest > 0) text(popText, 240, 50, GROSS, HELL, MITTIG);
  punktestand(punkte());
}
}
static const SpielDef KURIER = {"Night Courier", "Pick up parcels, drop at green goal", "Stick: steer, gas and brake",
                                "r_kurier", kurier::neu, kurier::schritt, kurier::zeichne, kurier::punkte};
static void kurierStarten() { spielLauf(KURIER); }
