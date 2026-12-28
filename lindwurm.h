// Lindwurm: Ein kleiner Drache sammelt Kristalle und wird dabei immer länger.
// Drei Spielarten: Wiese (Ränder offen), Hof (Mauer ringsum), Burg (fünf Räume mit Hindernissen und Tor).
#pragma once
#include "spielrahmen.h"

namespace wurm {
constexpr int SP = 24, ZE = 14, G = 20, OBEN = 40;     // Spalten, Zeilen, Feldgröße, Kopfzeile
struct Zelle { int8_t x, y; };
struct Rect { int8_t x, y, w, h; };
enum Lage { WAHL, SPIELT, PAUSIERT, STIRBT, AUS };
enum Sorte { KRISTALL, GOLD, FROST, SCHERE };
struct Ding { Zelle z; Sorte sorte; float rest; bool da; };
struct Funke { float x, y, vx, vy, rest; Farbe farbe; };

static const Rect RAUM[5][9] = {
  {{6, 5, 12, 1}, {6, 9, 12, 1}},
  {{5, 5, 2, 2}, {11, 5, 2, 2}, {17, 5, 2, 2}, {5, 9, 2, 2}, {11, 9, 2, 2}, {17, 9, 2, 2}},
  {{12, 4, 1, 7}, {6, 7, 5, 1}, {14, 7, 5, 1}},
  {{7, 4, 1, 9}, {15, 1, 1, 9}},
  {{4, 4, 6, 1}, {4, 10, 6, 1}, {14, 4, 6, 1}, {14, 10, 6, 1}, {4, 5, 1, 2}, {4, 8, 1, 2}, {19, 5, 1, 2}, {19, 8, 1, 2}, {11, 7, 2, 1}},
};
static const char* const ARTEN[3] = {"Meadow", "Courtyard", "Castle"};
static const char* const ART_INFO[3] = {"Open edges: leave left, enter right", "Walls all around", "8 crystals open the gate to the next room"};
static const char* const TEMPI[3] = {"relaxed", "normal", "fast"};

static Lage lage;
static int art = 0, stufe = 1, zeile = 0;              // Auswahl auf der Startseite
static bool wand[SP][ZE];
static Zelle koerper[SP * ZE + 2], altesEnde, richtung, warte[2];
static int laenge, wartend, wachsen, gegessen, raum, imRaum;
static float t, uhr, gnade, frost, sterben, popRest;
static uint32_t punkte, best;
static bool neuerBest, geschafft, torOffen;
static Ding ding[3];
static Funke funke[24];
static int beule[6];                                   // wandert nach dem Fressen durch den Körper
static char popText[16];
static Zelle popOrt;
static uint32_t bildZeit;

static bool gleich(Zelle a, Zelle b) { return a.x == b.x && a.y == b.y; }
static bool istTor(Zelle z) { return torOffen && z.x == SP - 1 && (z.y == 6 || z.y == 7); }
static Zelle weiter(Zelle a, Zelle d) { return {(int8_t)((a.x + d.x + SP) % SP), (int8_t)((a.y + d.y + ZE) % ZE)}; }
// Richtung von a zum Nachbarn b, auch über den offenen Rand hinweg
static Zelle nachbar(Zelle a, Zelle b) {
  int dx = b.x - a.x, dy = b.y - a.y;
  if (dx > 1) dx = -1; else if (dx < -1) dx = 1;
  if (dy > 1) dy = -1; else if (dy < -1) dy = 1;
  return {(int8_t)dx, (int8_t)dy};
}
static bool amKoerper(Zelle z, int bis) { for (int i = 0; i < bis; i++) if (gleich(koerper[i], z)) return true; return false; }
static bool versperrt(Zelle z) {
  if (wand[z.x][z.y] && !istTor(z)) return true;
  return amKoerper(z, wachsen > 0 ? laenge : laenge - 1);   // das Schwanzende rückt gerade weg
}

static bool freiesFeld(Zelle& z) {
  for (int v = 0; v < 400; v++) {
    z = {(int8_t)random(SP), (int8_t)random(ZE)};
    if (wand[z.x][z.y] || amKoerper(z, laenge)) continue;
    bool belegt = false;
    for (auto& d : ding) belegt |= d.da && gleich(d.z, z);
    int dx = abs(z.x - koerper[0].x), dy = abs(z.y - koerper[0].y);
    if (belegt || (v < 200 && dx + dy < 4)) continue;
    return true;
  }
  for (int x = 0; x < SP; x++) for (int y = 0; y < ZE; y++) {   // Feld fast voll: alles absuchen
    z = {(int8_t)x, (int8_t)y};
    if (!wand[x][y] && !amKoerper(z, laenge)) return true;
  }
  return false;
}
static void legen(int platz, Sorte s, float zeit) {
  Zelle z;
  if (freiesFeld(z)) ding[platz] = {z, s, zeit, true};
  else if (platz == 0) geschafft = true;
}
static void raumBauen() {
  memset(wand, 0, sizeof wand);
  if (art > 0) {
    for (int x = 0; x < SP; x++) wand[x][0] = wand[x][ZE - 1] = true;
    for (int y = 0; y < ZE; y++) wand[0][y] = wand[SP - 1][y] = true;
  }
  if (art == 2)
    for (auto& r : RAUM[raum % 5]) for (int x = 0; x < r.w; x++) for (int y = 0; y < r.h; y++) wand[r.x + x][r.y + y] = true;
  laenge = 4; wachsen = 0; wartend = 0; imRaum = 0; torOffen = false;
  richtung = {1, 0};
  for (int i = 0; i < laenge; i++) koerper[i] = {(int8_t)(5 - i), 2};
  altesEnde = koerper[laenge - 1];
  t = 0; uhr = 0; gnade = 0; frost = 0;
  for (auto& b : beule) b = -1;
  for (auto& d : ding) d.da = false;
  legen(0, KRISTALL, 0);
}
static void schluessel(char* b, size_t n) { snprintf(b, n, "lw%d%d", art, stufe); }
static void rekordLesen() { char k[8]; schluessel(k, sizeof k); best = speicher.getUInt(k, 0); }
static void neu() {
  punkte = 0; gegessen = 0; raum = 0; neuerBest = geschafft = false; popRest = 0;
  for (auto& p : funke) p.rest = 0;
  rekordLesen();
  raumBauen();
  lage = SPIELT;
}
static void ende() {
  lage = AUS; uhr = 0;
  neuerBest = punkte > best;
  if (neuerBest) { best = punkte; char k[8]; schluessel(k, sizeof k); speicher.putUInt(k, best); }
}

static float schrittZeit() {
  static const float basis[3] = {0.200f, 0.150f, 0.112f}, tief[3] = {0.130f, 0.092f, 0.070f};
  float s = max(tief[stufe], basis[stufe] - gegessen * 0.0012f - raum * 0.004f);
  return frost > 0 ? s * 1.6f : s;
}
static void lenken(Zelle d) {
  Zelle l = wartend ? warte[wartend - 1] : richtung;
  if (gleich(d, l) || (d.x == -l.x && d.y == -l.y) || wartend >= 2) return;
  warte[wartend++] = d;
}
static void spruehen(Zelle z, Farbe c, int zahl) {
  for (auto& p : funke) {
    if (p.rest > 0) continue;
    float w = zufall(0, 6.28f), v = zufall(40, 120);
    p = {z.x * G + G / 2.f, OBEN + z.y * G + G / 2.f, cosf(w) * v, sinf(w) * v, zufall(0.25f, 0.5f), c};
    if (--zahl <= 0) return;
  }
}
static void gewinn(int p, Zelle z, const char* s = nullptr) {
  punkte += p;
  if (s) strlcpy(popText, s, sizeof popText); else snprintf(popText, sizeof popText, "+%d", p);
  popOrt = z; popRest = 0.8f;
}
static Farbe farbeVon(Sorte s) { return s == KRISTALL ? 0xFF5D73U : s == GOLD ? 0xFFD24AU : s == FROST ? 0x7FD8FFU : 0xC58CFFU; }

// Ein Feld weiter. Liefert false, wenn der Weg versperrt ist.
static bool ruecken() {
  if (wartend) {
    Zelle d = warte[0];
    warte[0] = warte[1]; wartend--;
    richtung = d;
  }
  Zelle z = weiter(koerper[0], richtung);
  if (versperrt(z)) return false;
  if (istTor(z)) {                                     // durchs Tor in den nächsten Raum
    raum++;
    raumBauen();
    gewinn(50, {11, 6}, "Room +50");
    return true;
  }
  altesEnde = koerper[laenge - 1];
  if (wachsen > 0) { laenge++; wachsen--; }
  memmove(koerper + 1, koerper, sizeof(Zelle) * (laenge - 1));
  koerper[0] = z;
  for (auto& b : beule) if (b >= 0 && ++b >= laenge) b = -1;
  for (int i = 0; i < 3; i++) {
    Ding& d = ding[i];
    if (!d.da || !gleich(d.z, z)) continue;
    d.da = false;
    spruehen(z, farbeVon(d.sorte), 8);
    for (auto& b : beule) if (b < 0) { b = 0; break; }
    switch (d.sorte) {
      case KRISTALL:
        wachsen += 1; gegessen++; imRaum++;
        gewinn(10, z);
        if (art == 2 && imRaum == 8) torOffen = true;
        legen(0, KRISTALL, 0);
        if (gegessen % 5 == 0 && !ding[1].da) legen(1, GOLD, 7);
        if (gegessen % 7 == 0 && !ding[2].da) legen(2, laenge > 14 && random(2) ? SCHERE : FROST, 9);
        break;
      case GOLD: gewinn(20 + (int)(d.rest * 5), z); wachsen += 1; break;
      case FROST: frost = 6; gewinn(5, z, "Frost"); break;
      case SCHERE: laenge = max(4, laenge - 5); altesEnde = koerper[laenge - 1]; wachsen = 0; gewinn(5, z, "Shorter!"); break;
    }
  }
  return true;
}

static void rechnen(float dt) {
  popRest = max(0.0f, popRest - dt);
  for (auto& p : funke) if (p.rest > 0) { p.rest -= dt; p.x += p.vx * dt; p.y += p.vy * dt; }
  if (lage == STIRBT) { sterben += dt; if (sterben > 1.1f) ende(); return; }
  frost = max(0.0f, frost - dt);
  for (int i = 1; i < 3; i++) if (ding[i].da && (ding[i].rest -= dt) <= 0) ding[i].da = false;
  if (geschafft) { ende(); return; }
  uhr += dt;
  float dauer = schrittZeit();
  if (uhr >= dauer) {
    if (ruecken()) { uhr = min(uhr - dauer, dauer * 0.5f); gnade = 0; }
    else {                                             // kurz vor der Wand bleibt noch ein Moment zum Lenken
      uhr = dauer; gnade += dt;
      if (gnade > 0.16f) {
        lage = STIRBT; sterben = 0;
        for (int i = 0; i < laenge; i += 3) spruehen(koerper[i], 0x4CC27AU, 2);
      }
    }
  }
  t = min(1.0f, uhr / dauer);
}

// ---------------------------------------------------------------- Zeichnen
static int mx(Zelle z) { return z.x * G + G / 2; }
static int my(Zelle z) { return OBEN + z.y * G + G / 2; }

static void strich(int x, int y, Zelle d, float von, float bis, int dick, Farbe c) {
  int a = (int)(von * G), b = (int)(bis * G), h = dick / 2;
  if (d.x) { int x0 = x + d.x * a, x1 = x + d.x * b; rechteck(min(x0, x1), y - h, abs(x1 - x0) + 1, dick, c); }
  else     { int y0 = y + d.y * a, y1 = y + d.y * b; rechteck(x - h, min(y0, y1), dick, abs(y1 - y0) + 1, c); }
}
static void glied(Zelle a, Zelle b, float von, float bis, int dick, Farbe c) {
  Zelle d = nachbar(a, b);
  if (!d.x && !d.y) return;
  strich(mx(a), my(a), d, von, bis, dick, c);
  if (abs(b.x - a.x) > 1 || abs(b.y - a.y) > 1) strich(mx(b) - d.x * G, my(b) - d.y * G, d, von, bis, dick, c);
}
static Farbe haut(int i) {
  if (lage == STIRBT && (int)(sterben * 10) % 2) return 0xE9F2ECU;
  Farbe c = mische(0x4CC27AU, 0x1F7F78U, laenge > 1 ? (float)i / laenge : 0);
  return frost > 0 ? mische(c, 0x7FD8FFU, 0.45f) : c;
}
static void kopf(int x, int y, Zelle d, bool offen) {
  if (!imStreifen(y - 22, 44)) return;
  int qx = -d.y, qy = d.x;                             // quer zur Laufrichtung
  auto X = [&](int v, int q) { return x + d.x * v + qx * q; };
  auto Y = [&](int v, int q) { return y + d.y * v + qy * q; };
  Farbe h = haut(0), horn = 0xF1E3BCU;
  for (int s = -1; s <= 1; s += 2) dreieck(X(-2, s * 5), Y(-2, s * 5), X(-5, s * 9), Y(-5, s * 9), X(-15, s * 11), Y(-15, s * 11), horn);
  kreis(x, y, 10, h);
  kreis(X(7, 0), Y(7, 0), 7, h);
  if (offen) dreieck(X(4, 0), Y(4, 0), X(16, -7), Y(16, -7), X(16, 7), Y(16, 7), 0x7A1F33U);
  else for (int s = -1; s <= 1; s += 2) rechteck(X(11, s * 3) - 1, Y(11, s * 3) - 1, 2, 2, 0x174F3CU);
  for (int s = -1; s <= 1; s += 2) {
    kreis(X(1, s * 6), Y(1, s * 6), 4, HELL);
    kreis(X(2, s * 6), Y(2, s * 6), 2, lage == STIRBT ? 0xD9363AU : 0x1A1F2EU);
  }
}
static void zeichneWurm() {
  for (int i = laenge - 1; i >= 0; i--) {
    Farbe c = haut(i);
    int dick = i > laenge - 3 ? 9 + (laenge - 1 - i) * 3 : 15;
    bool dickBauch = false;
    for (auto b : beule) dickBauch |= b == i;
    if (dickBauch) dick += 4;
    if (i == laenge - 1) { glied(altesEnde, koerper[i], t, 1, dick, c); if (gleich(altesEnde, koerper[i])) kreis(mx(koerper[i]), my(koerper[i]), dick / 2, c); }
    if (i == 0) break;
    Zelle a = nachbar(koerper[i], koerper[i - 1]), v = nachbar(i + 1 < laenge ? koerper[i + 1] : altesEnde, koerper[i]);
    if (!gleich(a, v) || dickBauch) kreis(mx(koerper[i]), my(koerper[i]), dick / 2, c);
    glied(koerper[i], koerper[i - 1], 0, i == 1 ? t : 1, dick, c);
  }
  for (int i = 1; i < laenge - 1; i++) {               // Rückenzacken laufen mit dem Körper mit
    Zelle d = nachbar(koerper[i], koerper[i - 1]);
    int x = mx(koerper[i]) + (int)(d.x * (t - 1) * G), y = my(koerper[i]) + (int)(d.y * (t - 1) * G);
    Zelle e = nachbar(koerper[i + 1], koerper[i]);
    x = mx(koerper[i]) - (int)(e.x * (1 - t) * G); y = my(koerper[i]) - (int)(e.y * (1 - t) * G);
    if (x < 3 || x > BREITE - 4) continue;
    int s = 4;
    dreieck(x - s, y, x + s, y, x, y - s, 0xF0B04AU);
    dreieck(x - s, y, x + s, y, x, y + s, 0xF0B04AU);
  }
  Zelle d = laenge > 1 ? nachbar(koerper[1], koerper[0]) : richtung;
  bool offen = false;
  for (auto& o : ding) offen |= o.da && abs(o.z.x - koerper[0].x) + abs(o.z.y - koerper[0].y) <= 2;
  int x = mx(koerper[0]) + (int)(d.x * (t - 1) * G), y = my(koerper[0]) + (int)(d.y * (t - 1) * G);
  Zelle blick = lage == SPIELT ? richtung : d;
  if (t < 0.5f || (blick.x == -d.x && blick.y == -d.y)) blick = d;
  kopf(x, y, blick, offen);
  if (abs(koerper[1].x - koerper[0].x) > 1 || abs(koerper[1].y - koerper[0].y) > 1) kopf(mx(koerper[1]) + (int)(d.x * t * G), my(koerper[1]) + (int)(d.y * t * G), blick, offen);
}
static void zeichneDing(const Ding& d) {
  if (!d.da || (d.sorte != KRISTALL && d.rest < 2 && (int)(d.rest * 6) % 2)) return;
  int x = mx(d.z), y = my(d.z), s = 8 + ((bildZeit / 220) & 1);
  Farbe c = farbeVon(d.sorte), hell = mische(c, 0xFFFFFFU, 0.55f), tief = mische(c, 0x000000U, 0.3f);
  if (d.sorte == GOLD) { kreis(x, y, s, tief); kreis(x, y, s - 2, c); rechteck(x - 2, y - 4, 4, 8, hell); return; }
  if (d.sorte == FROST) { rechteck(x - 1, y - s, 3, 2 * s, c); rechteck(x - s, y - 1, 2 * s, 3, c); kreis(x, y, 4, hell); for (int k = 0; k < 4; k++) rechteck(x + (k & 1 ? 4 : -6), y + (k & 2 ? 4 : -6), 3, 3, c); return; }
  dreieck(x, y - s, x - s + 1, y - 1, x + s - 1, y - 1, d.sorte == SCHERE ? hell : c);
  dreieck(x, y + s, x - s + 1, y - 1, x + s - 1, y - 1, tief);
  dreieck(x, y - s, x - 3, y - 1, x + 3, y - 1, hell);
  if (d.sorte == SCHERE) rechteck(x - s, y - 1, 2 * s, 2, HELL);
}
static void zeichneFeld() {
  static const Farbe BODEN[3][2] = {{0x1D3B34U, 0x21433AU}, {0x2A2C45U, 0x2E314CU}, {0x2B2638U, 0x302A3FU}};
  static const Farbe STEIN[3] = {0x3E7A5EU, 0x7C86A8U, 0x8A6F9AU};
  int z0 = max(0, (streifenY - OBEN) / G), z1 = min(ZE - 1, (streifenY + STREIFEN - 1 - OBEN) / G);
  for (int y = z0; y <= z1; y++)
    for (int x = 0; x < SP; x++) {
      int px = x * G, py = OBEN + y * G;
      Zelle z = {(int8_t)x, (int8_t)y};
      if (istTor(z)) { rechteck(px, py, G, G, (bildZeit / 300) & 1 ? 0xFFD24AU : 0xE8A93AU); dreieck(px + 5, py + 4, px + 5, py + 16, px + 15, py + 10, 0x5A3A10U); continue; }
      if (!wand[x][y]) { rechteck(px, py, G, G, BODEN[art][(x + y) & 1]); continue; }
      rechteck(px, py, G, G, mische(STEIN[art], 0x000000U, 0.45f));
      rechteck(px + 1, py + 1, G - 2, 8, STEIN[art]);
      rechteck(px + 1, py + 11, 8, 8, mische(STEIN[art], 0x000000U, 0.12f));
      rechteck(px + 11, py + 11, 8, 8, STEIN[art]);
    }
}
static void zeichne() {
  if (streifenY == 0) bildZeit = millis();
  char b[48];
  if (lage == PAUSIERT || lage == AUS || lage == WAHL) abdunkeln = 0.6f;
  zeichneFeld();
  for (auto& d : ding) zeichneDing(d);
  zeichneWurm();
  for (auto& p : funke) if (p.rest > 0) rechteck((int)p.x - 2, (int)p.y - 2, 4, 4, p.farbe);
  if (popRest > 0) text(popText, constrain(mx(popOrt), 40, 440), max(OBEN + 4, my(popOrt) - 20 - (int)((0.8f - popRest) * 22)), MITTEL, HELL, MITTIG);
  rechteck(0, 0, BREITE, OBEN, DUNKEL);
  snprintf(b, sizeof b, "%lu", (unsigned long)punkte);
  text(b, 14, 12, GROSS, HELL);
  if (art == 2) { if (torOffen) snprintf(b, sizeof b, "Room %d: gate open!", raum + 1); else snprintf(b, sizeof b, "Room %d: %d of 8", raum + 1, imRaum); }
  else snprintf(b, sizeof b, "Length %d", laenge);
  text(b, 240, 14, MITTEL, torOffen ? 0xFFD24AU : GRAU, MITTIG);
  snprintf(b, sizeof b, "Best %lu", (unsigned long)max(best, punkte));
  text(b, 466, 14, KLEIN, GRAU, RECHTSB);
  abdunkeln = 0;
  const Farbe akz = AKZENTE[einst.farbe];
  if (lage == WAHL) {
    kasten(40, 50, 400, 232, 18, akz); kasten(43, 53, 394, 226, 16, HINTERGRUND);
    text("Snake", 240, 70, GROSS, HELL, MITTIG);
    const char* wert[2] = {ARTEN[art], TEMPI[stufe]};
    const char* name[2] = {"Mode", "Speed"};
    for (int i = 0; i < 2; i++) {
      int y = 100 + i * 44; bool an = zeile == i;
      kasten(62, y, 356, 37, 10, an ? akz : FLAECHE2);
      text(name[i], 78, y + 12, MITTEL, an ? HELL : GRAU);
      text(wert[i], 316, y + 12, MITTEL, HELL, MITTIG);
      dreieck(222, y + 18, 232, y + 10, 232, y + 26, an ? HELL : GRAU); dreieck(410, y + 18, 400, y + 10, 400, y + 26, an ? HELL : GRAU);
    }
    text(ART_INFO[art], 240, 194, KLEIN, GRAU, MITTIG);
    snprintf(b, sizeof b, "Best: %lu", (unsigned long)best);
    text(b, 240, 220, MITTEL, akz, MITTIG);
    text("Press: start     Press long: back", 240, 252, KLEIN, GRAU, MITTIG);
  } else if (lage == PAUSIERT || lage == AUS) {
    kasten(60, 70, 360, 180, 18, akz); kasten(63, 73, 354, 174, 16, HINTERGRUND);
    if (lage == PAUSIERT) {
      text("Pause", 240, 108, GROSS, HELL, MITTIG);
      text("Press: continue", 240, 156, KLEIN, HELL, MITTIG);
      text("Press long: quit", 240, 186, KLEIN, GRAU, MITTIG);
    } else {
      text(geschafft ? "Board full, you win!" : neuerBest ? "New record!" : "Game over!", 240, 92, GROSS, neuerBest ? akz : HELL, MITTIG);
      snprintf(b, sizeof b, "%lu points", (unsigned long)punkte); text(b, 240, 130, GROSS, HELL, MITTIG);
      snprintf(b, sizeof b, "%s, %s: best %lu", ARTEN[art], TEMPI[stufe], (unsigned long)best); text(b, 240, 168, KLEIN, GRAU, MITTIG);
      text("Press: again     Press long: back", 240, 216, KLEIN, GRAU, MITTIG);
    }
  }
}

static void auswahl() {
  raum = 0; punkte = 0; geschafft = false; popRest = 0; gegessen = 0;
  raumBauen(); rekordLesen();
  lage = WAHL;
}
static void starten() {
  randomSeed(esp_random());
  art = speicher.getUChar("lwart", 0) % 3; stufe = speicher.getUChar("lwtempo", 1) % 3; zeile = 0;
  auswahl();
  szene = zeichne;
  allesNeuSenden();
  uint32_t zuletzt = micros(), endeZeit = 0;
  while (true) {
    bool spielt = lage == SPIELT || lage == STIRBT;
    Aktion a = spielt ? spielEingabe() : eingabe();
    uint32_t j = micros();
    float dt = min((j - zuletzt) / 1e6f, 0.08f);
    zuletzt = j;
    if (spielt) {
      if (a == ZURUECK && lage == SPIELT) lage = PAUSIERT;
      else {
        float ax = fabsf(spielX), ay = fabsf(spielY);
        if (ax > 0.5f && ax > ay * 1.3f) lenken({(int8_t)(spielX > 0 ? 1 : -1), 0});
        else if (ay > 0.5f && ay > ax * 1.3f) lenken({0, (int8_t)(spielY > 0 ? 1 : -1)});
        rechnen(dt);
        if (lage == AUS) endeZeit = millis();
      }
    } else if (lage == WAHL) {
      if (a == ZURUECK) return;
      if (a == HOCH) zeile = 0;
      if (a == RUNTER) zeile = 1;
      if (a == LINKS || a == RECHTS) {
        int d = a == RECHTS ? 1 : 2;
        if (zeile == 0) art = (art + d) % 3; else stufe = (stufe + d) % 3;
        auswahl();
      }
      if (a == BESTAETIGEN) {
        if (speicher.getUChar("lwart", 9) != art) speicher.putUChar("lwart", art);
        if (speicher.getUChar("lwtempo", 9) != stufe) speicher.putUChar("lwtempo", stufe);
        neu();
      }
    } else if (lage == PAUSIERT) {
      if (a == BESTAETIGEN) lage = SPIELT;
      if (a == ZURUECK) auswahl();
    } else if (millis() - endeZeit > 500) {
      if (a == BESTAETIGEN) neu();
      if (a == ZURUECK) auswahl();
    }
    bild();
    delay(1);
  }
}
}  // namespace wurm
static void wurmStarten() { wurm::starten(); }
