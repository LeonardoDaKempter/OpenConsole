// Blattsprung: Ein Frosch hüpft an einer Riesenpflanze von Blatt zu Blatt.
// Welke Blätter halten nur einmal, Blüten schleudern ihn hoch, Wespen sind tabu.
#pragma once
#include "spielrahmen.h"

namespace frosch {
enum Art { BLATT, WANDERND, WELK, BLUETE };
struct Blatt { float x, y, v; Art art; bool da; };   // y zeigt nach oben
static Blatt blatt[14];
static float x, y, vx, vy, kam, obenX, obenY, wx, wy, wv, gestaucht;
static bool wespe, blickLinks;

static void setzen(Blatt& b) {
  float schwer = min(1.0f, obenY / 9000);
  obenY += zufall(48, 72 + 46 * schwer);
  obenX += zufall(-200, 200);
  if (obenX < 45) obenX = 90 - obenX;
  if (obenX > 435) obenX = 870 - obenX;
  int w = random(100);
  b.art = w < 6 ? BLUETE : w < 6 + 30 * schwer ? WANDERND : w < 12 + 55 * schwer ? WELK : BLATT;
  b.x = obenX; b.y = obenY; b.da = true;
  b.v = b.art == WANDERND ? (random(2) ? 1 : -1) * zufall(40, 90) : 0;
}
static void neu() {
  x = 240; y = 60; vx = 0; vy = 560; kam = 0; wespe = false; gestaucht = 0; blickLinks = false;
  obenX = 240; obenY = 30;
  blatt[0] = {240, 30, 0, BLATT, true};
  for (int i = 1; i < 14; i++) setzen(blatt[i]);
}
static bool schritt(float dt) {
  vx += (spielX * 340 - vx) * min(1.0f, 10 * dt);
  if (fabsf(spielX) > 0.2f) blickLinks = spielX < 0;
  float vorher = y;
  vy -= 900 * dt;
  x += vx * dt; y += vy * dt;
  gestaucht = max(0.0f, gestaucht - dt);
  if (x < -14) x += BREITE + 28;                     // links raus, rechts wieder rein
  if (x > BREITE + 14) x -= BREITE + 28;
  for (auto& b : blatt) {
    b.x += b.v * dt;
    if (b.x < 40) b.v = fabsf(b.v);
    if (b.x > BREITE - 40) b.v = -fabsf(b.v);
    if (b.da && vy < 0 && vorher >= b.y && y <= b.y && fabsf(x - b.x) < 46) {
      y = b.y;
      vy = b.art == BLUETE ? 930 : 560;
      gestaucht = 0.12f;
      if (b.art == WELK) b.da = false;
    }
    if (b.y < kam - 30) setzen(b);
  }
  kam = max(kam, y - 150);
  if (!wespe && kam > 2500 && random(1600) == 0) {
    wespe = true; wx = random(2) ? 30 : 450; wy = kam + 360; wv = wx < 240 ? 75 : -75;
  }
  if (wespe) {
    wx += wv * dt;
    if (wx < 20 || wx > 460) { wv = -wv; wx = constrain(wx, 20.0f, 460.0f); }
    if (wy < kam - 30) wespe = false;
    float dx = wx - x, dy = wy - (y + 14);
    if (dx * dx + dy * dy < 25 * 25) return false;
  }
  return y > kam - 30;
}
static uint32_t punkte() { return (uint32_t)(kam / 10); }

static int sy(float h) { return 300 - (int)(h - kam); }

static void zeichne() {
  rechteck(0, 0, BREITE, HOEHE, 0x12343BU);
  rechteck(216, 0, 48, HOEHE, 0x1B4A47U);            // Stängel der Riesenpflanze
  rechteck(224, 0, 8, HOEHE, 0x235A52U);
  int v = (int)(kam * 0.5f) % 160;
  for (int i = -1; i < 3; i++) kasten(210, i * 160 + v, 60, 10, 5, 0x235A52U);
  for (auto& b : blatt) {
    if (!b.da) continue;
    int bx = b.x, by = sy(b.y);
    if (by > HOEHE + 10 || by < -20) continue;
    Farbe c = b.art == WELK ? 0xA9793FU : b.art == WANDERND ? 0x46B8C4U : 0x5CB85CU;
    Farbe ader = mische(c, 0x000000U, 0.3f);
    kasten(bx - 36, by, 72, 13, 6, c);
    dreieck(bx + 34, by + 2, bx + 46, by + 6, bx + 34, by + 11, c);
    rechteck(bx - 26, by + 6, 56, 2, ader);
    if (b.art == WELK) { rechteck(bx - 12, by, 4, 7, 0x12343BU); rechteck(bx + 12, by + 6, 4, 7, 0x12343BU); }
    if (b.art == BLUETE) {
      for (int k = -1; k <= 1; k++) kreis(bx + k * 11, by - 3 - (k ? 0 : 5), 7, 0xE86FA5U);
      kreis(bx, by - 2, 5, 0xF6D55CU);
    }
  }
  if (wespe) {
    int px = wx, py = sy(wy);
    kreis(px - 4, py - 11, 6, 0xCFE8F0U);
    kreis(px + 5, py - 11, 6, 0xCFE8F0U);
    kasten(px - 15, py - 8, 30, 16, 8, 0xF2C230U);
    rechteck(px - 5, py - 8, 4, 16, DUNKEL);
    rechteck(px + 4, py - 8, 4, 16, DUNKEL);
  }
  // Frosch, Füße bei (fx, fy)
  int fx = x, fy = sy(y), h = gestaucht > 0 ? 15 : 21, d = blickLinks ? -2 : 2;
  const Farbe haut = 0xB6E05AU, dunkel = 0x7FA838U;
  int bein = vy > 0 && gestaucht <= 0 ? 7 : 2;       // im Sprung hängen die Beine
  kasten(fx - 17, fy - 5 + bein - 2, 11, 6, 3, dunkel);
  kasten(fx + 6, fy - 5 + bein - 2, 11, 6, 3, dunkel);
  kasten(fx - 15, fy - 2 - h, 30, h, 10, haut);
  for (int k = -1; k <= 1; k += 2) {
    kreis(fx + k * 8, fy - 3 - h, 6, haut);
    kreis(fx + k * 8, fy - 3 - h, 4, HELL);
    kreis(fx + k * 8 + d, fy - 3 - h, 2, DUNKEL);
  }
  rechteck(fx - 6 + d, fy - h + 9, 12, 2, dunkel);
  punktestand(punkte());
}
}

static const SpielDef FROSCH = {"Doodle Jump", "Stick left / right: steer", "Dry leaves only hold once",
                                "r_frosch", frosch::neu, frosch::schritt, frosch::zeichne, frosch::punkte};
static void froschStarten() { spielLauf(FROSCH); }
