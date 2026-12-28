// SPDX-License-Identifier: MIT
// Copyright (c) 2026 arcobitx-labs - see LICENSE
//
// Hügelrennen: Umbau von hill_climb_racing.ino (ESP32, 128x64-OLED, zwei Touchsensoren)
// für diese Konsole (480x320 in Farbe, Joystick). Fahrphysik, Fahrzeuge, Strecken, Preise
// und Spielregeln stammen aus dem Original, Grafik, Menüs und Steuerung sind neu.
//
// Stick rechts: Gas, in der Luft nach hinten kippen. Stick links: Bremse und rückwärts,
// in der Luft nach vorn kippen. Lange drücken: Pause.
#pragma once
#include "spielrahmen.h"

#pragma GCC push_options
#pragma GCC optimize("O3")
namespace huegel {
constexpr int NV = 8, NS = 8, MAX_ITEMS = 64, MAX_PARTS = 40;
constexpr float SC = 30.0f;                    // Pixel pro Meter
constexpr float PHYS_DT = 1.0f / 120.0f;
constexpr int CX = 220, CY = 196;              // Kamerapunkt auf dem Bildschirm
constexpr uint32_t SAVE_INTERVAL_MS = 15000;   // seltener als im Original, schont den Flash
static Preferences prefs;

static inline uint32_t hash32(uint32_t v) {
  v ^= v >> 16; v *= 0x7feb352dU; v ^= v >> 15; v *= 0x846ca68bU; v ^= v >> 16; return v;
}
static inline int fdiv(int a, int b) { int q = a / b; if ((a % b != 0) && ((a < 0) != (b < 0))) q--; return q; }
static inline int fmodp(int a, int b) { int m = a % b; return m < 0 ? m + b : m; }
static inline int wrapi(float v, int span) { float r = fmodf(v, (float)span); if (r < 0) r += span; return (int)r; }

static uint32_t rngState = 12345;
static uint32_t rnd() { rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5; return rngState; }
static inline float frand() { return (float)(rnd() & 1023) * (1.0f / 512.0f) - 1.0f; }   // -1..1

// ======================= STRECKEN =======================
struct Stage {
  const char* name;
  float g, grip, a0, a1, a2, f0, f1, f2, rough;
  uint16_t price;
  float camBias;
};
static const Stage STAGES[NS] = {
  {"Green Hills", 9.81f, 1.00f, 2.0f, 0.9f, 0.3f, 0.15f, 0.31f, 0.70f, 0.00f, 0,     0.0f},
  {"Desert",      9.81f, 0.85f, 1.5f, 0.8f, 0.3f, 0.12f, 0.23f, 0.60f, 0.00f, 1500,  0.0f},
  {"Arctic",      9.81f, 0.45f, 2.4f, 1.0f, 0.2f, 0.10f, 0.20f, 0.50f, 0.00f, 3500,  0.0f},
  {"Cave",        9.81f, 0.90f, 1.4f, 0.7f, 0.3f, 0.16f, 0.33f, 0.80f, 0.45f, 6000,  0.9f},
  {"City",        9.81f, 1.05f, 0.0f, 0.0f, 0.0f, 0.00f, 0.00f, 0.00f, 0.90f, 9000,  0.0f},
  {"Moon",        1.62f, 0.90f, 1.8f, 0.8f, 0.3f, 0.13f, 0.29f, 0.70f, 1.60f, 13000, 0.0f},
  {"Mars",        3.71f, 1.00f, 2.2f, 1.2f, 0.4f, 0.14f, 0.33f, 0.80f, 0.35f, 18000, 0.0f},
  {"Volcano",     9.81f, 0.80f, 2.0f, 1.0f, 0.4f, 0.15f, 0.35f, 0.90f, 0.50f, 25000, 0.0f},
};

static float terrainH(uint8_t st, float x) {
  if (x < 6.0f) return 0.0f;
  const Stage& S = STAGES[st];
  float d = fminf(x * (1.0f / 2500.0f), 1.0f);
  float amp = 0.5f + 0.8f * d;
  float r = fminf((x - 6.0f) * (1.0f / 30.0f), 1.0f); r = r * r * (3.0f - 2.0f * r);
  float h;
  if (st == 4) {                                   // city: rooftops joined by ramps
    const float L = 26.0f;
    int i = (int)floorf(x / L);
    float u = x - i * L;
    float h1 = (float)(hash32((uint32_t)i * 977u + 13u) % 4) * S.rough * amp;
    float h0 = (float)(hash32((uint32_t)(i - 1) * 977u + 13u) % 4) * S.rough * amp;
    float t = fminf(u / 6.0f, 1.0f); t = t * t * (3.0f - 2.0f * t);
    h = h0 + (h1 - h0) * t;
    return h * r;
  }
  if (st == 1) h = S.a0 * (1.0f - 2.0f * fabsf(sinf(x * S.f0 + 0.7f)));
  else h = S.a0 * sinf(x * S.f0 + 0.7f);
  h += S.a1 * sinf(x * S.f1 + 2.1f) + S.a2 * sinf(x * S.f2 + 4.3f);
  h *= amp;
  if (st == 3) h += S.rough * fabsf(sinf(x * 1.9f));                       // stalagmite bumps
  else if (st == 5) { float c = sinf(x * 0.19f + 1.3f); if (c > 0.0f) h -= S.rough * powf(c, 8.0f); }
  else if (st == 6) h += S.rough * sinf(x * 2.9f + 1.0f) * sinf(x * 0.45f + 0.3f);
  else if (st == 7) h += S.rough * (2.0f / PI) * asinf(sinf(x * 0.8f));    // jagged triangle ridge
  return h * r;
}
static inline float terrainSlope(uint8_t st, float x) { return (terrainH(st, x + 0.1f) - terrainH(st, x - 0.1f)) * 5.0f; }
static inline float ceilH(uint8_t st, float x) { return terrainH(st, x) + 5.4f + 0.5f * sinf(x * 0.31f); }

// ======================= FAHRZEUGE =======================
struct Poly { uint8_t n; uint8_t col; float p[6][2]; };
struct Vehicle {
  const char* name;
  uint16_t price;
  float mass, fmax, vmax;
  float rr, rf;
  float arx, ary, afx, afy;
  float travel, freq, zeta, mu, fuel;
  uint8_t drive;                 // 0 RWD, 1 FWD, 2 AWD
  float airK;                    // air control multiplier
  float hx, hy, hr;              // head
  float sx, sy, ux, uy, fx, fy;  // seat, hands, foot
  float ex, ey;                  // exhaust (ey < -50: none)
  float arch;                    // wheel arch cutout (1 = none)
  uint8_t knob;                  // 0 smooth, 1 off-road, 2 chunky
  uint8_t nHull; float hull[8][2];
  uint8_t nPoly; Poly poly[6];
  uint8_t nLines; float lines[8][5];   // x0 y0 x1 y1 colour
};

static const Vehicle VEH[NV] = {
 { "Off-Roader", 0, 1000, 5500, 24, 0.50f, 0.50f, -1.1f, -0.2f, 1.15f, -0.2f, 0.45f, 1.5f, 0.30f, 1.00f, 100, 0, 1.0f,
   -0.3f, 0.95f, 0.27f,  -0.3f, 0.3f, 0.45f, 0.6f, 0.35f, 0.2f,  -1.75f, 0.2f, 1.3f, 1,
   6, {{-1.7f,-0.35f},{1.75f,-0.35f},{1.75f,0.15f},{-1.7f,0.3f},{0.8f,0.85f},{0.0f,-0.35f}},
   1, {{5,1,{{-1.7f,-0.35f},{1.75f,-0.35f},{1.75f,0.15f},{0.55f,0.3f},{-1.7f,0.3f}}}},
   5, {{0.55f,0.3f,0.82f,0.88f,1},{0.82f,0.88f,0.95f,0.88f,1},{-0.75f,0.3f,-0.75f,-0.2f,0},{1.2f,-0.05f,1.6f,-0.05f,0},{-1.7f,0.05f,-1.3f,0.05f,0}} },

 { "Motocross", 1500, 240, 1900, 28, 0.43f, 0.43f, -0.75f, -0.1f, 0.85f, -0.1f, 0.30f, 2.2f, 0.35f, 1.15f, 80, 0, 1.4f,
   -0.1f, 1.3f, 0.24f,  -0.4f, 0.55f, 0.4f, 0.78f, 0.0f, 0.05f,  -1.0f, 0.28f, 1.0f, 0,
   6, {{-0.85f,0.0f},{0.9f,0.0f},{-0.95f,0.5f},{0.45f,0.8f},{0.0f,-0.18f},{-0.3f,0.62f}},
   2, {{4,1,{{-0.4f,-0.18f},{0.5f,-0.18f},{0.42f,0.32f},{-0.3f,0.36f}}},{4,1,{{-0.95f,0.42f},{0.35f,0.4f},{0.4f,0.62f},{-0.9f,0.5f}}}},
   6, {{0.85f,-0.1f,0.58f,0.72f,1},{0.58f,0.72f,0.35f,0.8f,1},{-0.35f,-0.05f,-0.75f,-0.1f,1},{-0.3f,0.0f,-1.0f,0.28f,1},{-0.4f,0.3f,-0.62f,-0.05f,1},{0.62f,0.5f,0.98f,0.42f,1}} },

 { "Tractor", 3500, 1600, 6400, 15, 0.80f, 0.45f, -1.0f, 0.0f, 1.35f, -0.35f, 0.30f, 1.2f, 0.40f, 1.20f, 120, 0, 0.8f,
   -0.6f, 1.25f, 0.27f,  -0.6f, 0.5f, -0.1f, 0.95f, 0.0f, 0.4f,  1.3f, 1.4f, 1.1f, 2,
   6, {{-1.35f,-0.25f},{1.85f,-0.25f},{1.85f,0.45f},{-1.25f,1.5f},{0.0f,1.5f},{0.0f,-0.25f}},
   4, {{5,1,{{-1.35f,-0.25f},{0.0f,-0.25f},{0.0f,0.55f},{-0.7f,0.65f},{-1.35f,0.45f}}},
       {4,1,{{0.0f,-0.25f},{1.85f,-0.25f},{1.85f,0.45f},{0.0f,0.55f}}},
       {4,1,{{-1.3f,0.5f},{0.05f,0.5f},{0.0f,1.5f},{-1.25f,1.5f}}},
       {4,0,{{-1.1f,0.7f},{-0.15f,0.7f},{-0.15f,1.35f},{-1.1f,1.35f}}}},
   3, {{1.3f,0.5f,1.3f,1.4f,1},{1.22f,1.4f,1.4f,1.4f,1},{1.85f,-0.1f,1.5f,-0.1f,0}} },

 { "Monster Truck", 6000, 2400, 11500, 21, 0.90f, 0.90f, -1.35f, 0.0f, 1.35f, 0.0f, 0.70f, 1.0f, 0.22f, 1.10f, 140, 2, 0.9f,
   0.15f, 0.78f, 0.26f,  0.1f, 0.55f, 0.6f, 0.72f, 0.5f, 0.5f,  -1.2f, 1.15f, 1.15f, 2,
   6, {{-1.95f,-0.2f},{1.95f,-0.2f},{2.0f,0.4f},{-0.5f,1.1f},{0.65f,1.1f},{-1.95f,0.5f}},
   3, {{4,1,{{-1.95f,-0.2f},{1.95f,-0.2f},{2.0f,0.4f},{-1.95f,0.5f}}},
       {4,1,{{-0.75f,0.5f},{0.95f,0.42f},{0.65f,1.1f},{-0.5f,1.1f}}},
       {4,0,{{-0.35f,0.62f},{0.75f,0.56f},{0.55f,0.98f},{-0.3f,0.98f}}}},
   4, {{-1.1f,0.5f,-1.1f,1.15f,1},{-1.3f,0.5f,-1.3f,1.15f,1},{2.0f,0.1f,2.25f,0.0f,1},{-1.0f,-0.2f,-1.0f,0.4f,0}} },

 { "Beach Buggy", 9000, 800, 5600, 27, 0.56f, 0.46f, -1.2f, -0.25f, 1.15f, -0.35f, 0.55f, 1.2f, 0.25f, 0.95f, 90, 0, 1.2f,
   -0.1f, 0.95f, 0.27f,  -0.2f, 0.12f, 0.3f, 0.5f, 0.4f, 0.05f,  -1.9f, 0.3f, 1.0f, 1,
   7, {{-1.5f,-0.32f},{1.6f,-0.32f},{-1.45f,0.1f},{-0.5f,1.2f},{0.35f,1.2f},{1.35f,0.0f},{-1.4f,0.5f}},
   2, {{4,1,{{-1.5f,-0.32f},{1.6f,-0.32f},{1.35f,0.0f},{-1.45f,0.1f}}},{4,1,{{-1.45f,0.1f},{-0.7f,0.1f},{-0.65f,0.6f},{-1.4f,0.55f}}}},
   6, {{-0.65f,0.1f,-0.5f,1.2f,1},{-0.5f,1.2f,0.35f,1.2f,1},{0.35f,1.2f,0.55f,0.0f,1},{-0.55f,0.7f,0.45f,0.7f,1},{1.35f,0.0f,1.75f,-0.12f,1},{-1.45f,0.45f,-1.9f,0.3f,1}} },

 { "Rally Car", 13000, 1100, 8800, 31, 0.40f, 0.40f, -1.2f, -0.1f, 1.25f, -0.1f, 0.30f, 1.9f, 0.38f, 1.25f, 90, 2, 1.1f,
   -0.15f, 0.65f, 0.25f,  -0.2f, 0.35f, 0.35f, 0.5f, 0.4f, 0.3f,  -1.75f, 0.0f, 1.3f, 1,
   8, {{-1.75f,-0.28f},{1.85f,-0.28f},{1.85f,0.12f},{-1.75f,0.32f},{-0.7f,0.88f},{0.3f,0.88f},{-2.0f,0.7f},{0.0f,-0.28f}},
   3, {{5,1,{{-1.75f,-0.28f},{1.85f,-0.28f},{1.85f,0.12f},{0.95f,0.3f},{-1.75f,0.32f}}},
       {4,1,{{-0.95f,0.3f},{0.75f,0.3f},{0.3f,0.88f},{-0.7f,0.88f}}},
       {4,0,{{-0.78f,0.38f},{0.6f,0.38f},{0.25f,0.8f},{-0.58f,0.8f}}}},
   6, {{-1.7f,0.32f,-1.7f,0.7f,1},{-2.0f,0.7f,-1.4f,0.7f,1},{-1.5f,0.0f,1.7f,0.0f,0},{-0.2f,0.3f,-0.2f,-0.2f,0},{1.8f,0.05f,1.92f,0.05f,1},{1.0f,-0.1f,1.5f,-0.1f,0}} },

 { "Race Car", 18000, 850, 8500, 38, 0.40f, 0.40f, -1.25f, -0.12f, 1.4f, -0.12f, 0.20f, 2.6f, 0.40f, 1.40f, 80, 2, 1.0f,
   -0.15f, 0.6f, 0.25f,  -0.2f, 0.38f, 0.5f, 0.45f, 0.8f, 0.15f,  -1.8f, 0.25f, 1.0f, 0,
   7, {{-1.8f,-0.22f},{2.0f,-0.22f},{1.65f,0.08f},{-1.8f,0.3f},{-1.65f,0.82f},{-0.5f,0.85f},{0.0f,-0.22f}},
   2, {{4,1,{{-1.8f,-0.22f},{2.0f,-0.22f},{1.65f,0.08f},{-1.8f,0.38f}}},{4,1,{{-0.4f,0.08f},{1.0f,0.08f},{0.7f,0.3f},{-0.6f,0.38f}}}},
   5, {{-1.65f,0.38f,-1.65f,0.82f,1},{-2.05f,0.82f,-1.25f,0.82f,1},{1.95f,-0.15f,2.35f,-0.15f,1},{-0.55f,0.38f,-0.5f,0.85f,1},{-1.6f,0.1f,1.5f,0.1f,0}} },

 { "Bus", 25000, 4000, 12000, 17, 0.60f, 0.60f, -1.5f, -0.6f, 1.5f, -0.6f, 0.35f, 1.0f, 0.28f, 1.00f, 160, 0, 0.6f,
   1.35f, 0.5f, 0.25f,  1.35f, -0.1f, 1.75f, 0.1f, 1.55f, -0.7f,  -2.25f, -0.5f, 1.2f, 0,
   6, {{-2.2f,-0.9f},{2.3f,-0.9f},{2.3f,0.0f},{1.9f,0.9f},{-2.2f,0.9f},{0.0f,-0.9f}},
   5, {{5,1,{{-2.2f,-0.9f},{2.3f,-0.9f},{2.3f,0.0f},{1.9f,0.9f},{-2.2f,0.9f}}},
       {4,0,{{-2.0f,0.2f},{-1.2f,0.2f},{-1.2f,0.68f},{-2.0f,0.68f}}},
       {4,0,{{-1.0f,0.2f},{-0.2f,0.2f},{-0.2f,0.68f},{-1.0f,0.68f}}},
       {4,0,{{0.0f,0.2f},{0.8f,0.2f},{0.8f,0.68f},{0.0f,0.68f}}},
       {4,0,{{1.0f,0.15f},{1.85f,0.15f},{1.75f,0.75f},{1.0f,0.75f}}}},
   3, {{-2.2f,-0.35f,2.3f,-0.35f,0},{-2.2f,-0.45f,2.3f,-0.45f,0},{2.3f,-0.6f,2.45f,-0.6f,1}} },
};

static const char* UPG_NAME[4] = {"Engine", "Suspension", "Tires", "4WD"};
static const uint8_t UPG_MAX[4] = {5, 5, 5, 3};
static const uint16_t UPG_COST[4][5] = {
  {200, 500, 1000, 2000, 4000}, {200, 500, 1000, 2000, 4000},
  {200, 500, 1000, 2000, 4000}, {500, 1500, 3000, 0, 0},
};

// ======================= SPEICHERN =======================
struct SaveData {
  uint32_t magic, coins;
  uint8_t veh, stage, vehOwned, stageOwned;
  uint8_t upg[NV][4];
  uint16_t best[NS];
  uint32_t chk;
};
static SaveData save, lastSaved;
static bool saveDirty = false;
static uint32_t lastSaveMs = 0;
constexpr uint32_t SAVE_MAGIC = 0x48435232u;

static uint32_t fnv(const uint8_t* p, size_t n) { uint32_t h = 2166136261u; while (n--) { h ^= *p++; h *= 16777619u; } return h; }
static void saveDefaults() { memset(&save, 0, sizeof(save)); save.magic = SAVE_MAGIC; save.vehOwned = 1; save.stageOwned = 1; }
static void saveNow() {
  save.chk = fnv((const uint8_t*)&save, sizeof(SaveData) - sizeof(uint32_t));
  if (memcmp(&save, &lastSaved, sizeof(SaveData)) != 0) { prefs.putBytes("save2", &save, sizeof(SaveData)); lastSaved = save; }
  saveDirty = false; lastSaveMs = millis();
}
static void saveLater() { saveDirty = true; }
static void loadSave() {
  SaveData tmp; memset(&tmp, 0, sizeof(tmp));
  size_t n = prefs.getBytes("save2", &tmp, sizeof(SaveData));
  if (n == sizeof(SaveData) && tmp.magic == SAVE_MAGIC &&
      tmp.chk == fnv((const uint8_t*)&tmp, sizeof(SaveData) - sizeof(uint32_t)) && tmp.veh < NV && tmp.stage < NS) save = tmp;
  else saveDefaults();
  lastSaved = save;
}

// ======================= SPIELZUSTAND =======================
enum State { S_MAIN, S_VEH, S_STAGE, S_TUNE, S_PLAY, S_PAUSE, S_CRASH };
static State state = S_MAIN;
static int mainSel = 0, vehCur = 0, stCur = 0, tuneSel = 0, pauseSel = 0, crashSel = 0;

struct Wheel { float comp = 0, prev = 0, spinV = 0, ang = 0, cx = 0, cy = 0, vt = 0; bool contact = false, slip = false; };
struct Car {
  float x = 0, y = 0, th = 0, vx = 0, vy = 0, w = 0, px = 0, py = 0, pth = 0;
  Wheel wh[2];
  float m = 1, I = 1, fmax = 0, vmax = 1, travel = 0.3f, mu = 1, k = 0, cd = 0, fs = 0, airA = 5, thr = 0, airIn = 0, airMax = 3;
  float hdx = 0, hdy = 0, hvx = 0, hvy = 0;      // driver head offset (chassis frame)
};
static Car car;
struct Item { float x, y; uint8_t type; bool on; };   // 0 coin, 1 gold 100, 2 fuel
static Item items[MAX_ITEMS];
struct Part { float x, y, vx, vy, life; uint8_t t; };  // 0 dust 1 snow 2 smoke 3 spark 4 ember
static Part parts[MAX_PARTS];

static float camX = 0, camY = 0;
static int camPX = 0, camPY = 0;
static float fuel = 100, dist = 0, spawnX = 14, lastFuelX = 0, crashT = 0, idleT = 0;
static float airT = 0, rotAcc = 0, wheelieT = 0, popT = 0;
static uint32_t runCoins = 0, lastUs = 0;
static float accT = 0;
static float renderAlpha = 1.0f, shakeAmp = 0.0f;
static bool crashed = false, newBest = false;
static uint8_t crashReason = 0;
static char popTxt[40];
static char toastTxt[32];
static uint32_t toastUntil = 0;

static void toast(const char* s) { strlcpy(toastTxt, s, sizeof toastTxt); toastUntil = millis() + 1100; }
static float effTravel(uint8_t v) { return VEH[v].travel * (1.0f + 0.06f * save.upg[v][1]); }
static inline int sxOf(float wx) { return (int)lroundf(wx * SC) - camPX + CX; }
static inline int syOf(float wy) { return CY - ((int)lroundf(wy * SC) - camPY); }
static void setCam() {
  camPX = (int)floorf(camX * SC); camPY = (int)floorf(camY * SC);
  if (shakeAmp > 0.05f && state == S_PLAY) { camPX += (int)lroundf(frand() * shakeAmp * 3); camPY += (int)lroundf(frand() * shakeAmp * 3); }
}

static void emit(float x, float y, float vx, float vy, float life, uint8_t t) {
  static uint8_t idx = 0;
  for (int n = 0; n < MAX_PARTS; n++) {
    int i = (idx + n) % MAX_PARTS;
    if (parts[i].life <= 0.0f) { parts[i] = Part{x, y, vx, vy, life, t}; idx = (i + 1) % MAX_PARTS; return; }
  }
}
static void updateParts(float dt) {
  for (int i = 0; i < MAX_PARTS; i++) {
    Part& p = parts[i];
    if (p.life <= 0.0f) continue;
    p.life -= dt;
    p.x += p.vx * dt; p.y += p.vy * dt;
    if (p.t == 3) p.vy -= 9.0f * dt;
    else if (p.t == 2) { p.vy += 0.6f * dt; p.vx *= (1.0f - 1.5f * dt); }
    else if (p.t == 4) { p.vx += frand() * 2.0f * dt; }
    else p.vy -= 1.2f * dt;
  }
}

static void award(int c, const char* txt) {
  save.coins += c; runCoins += c; saveLater();
  snprintf(popTxt, sizeof(popTxt), "%s +%d", txt, c);
  popT = 1.6f;
}

static void setupCar() {
  const Vehicle& V = VEH[save.veh];
  const uint8_t* u = save.upg[save.veh];
  float e = u[0], s = u[1], t = u[2], w = u[3];
  car.m = V.mass;
  float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
  for (int i = 0; i < V.nHull; i++) {
    x0 = fminf(x0, V.hull[i][0]); x1 = fmaxf(x1, V.hull[i][0]);
    y0 = fminf(y0, V.hull[i][1]); y1 = fmaxf(y1, V.hull[i][1]);
  }
  y1 = fmaxf(y1, V.hy + V.hr);
  float bw = x1 - x0, bh = y1 - y0 + 0.4f;
  car.I = car.m * (bw * bw + bh * bh) / 12.0f * 1.3f * (1.0f + 0.5f * (V.airK - 1.0f));
  car.fmax = V.fmax * (1.0f + 0.14f * e) * (1.0f + 0.05f * w);
  car.vmax = V.vmax * (1.0f + 0.035f * e);
  car.travel = effTravel(save.veh);
  car.mu = V.mu * (1.0f + 0.07f * t);
  float om = 2.0f * PI * V.freq;
  car.k = (car.m * 0.5f) * om * om;
  float zeta = V.zeta + 0.04f * s;
  car.cd = 2.0f * zeta * sqrtf(car.k * car.m * 0.5f);
  if (V.drive == 0) car.fs = 0.17f * w; else if (V.drive == 1) car.fs = 1.0f - 0.17f * w; else car.fs = 0.5f;
  car.airA = (2.5f + 200.0f / car.m) * V.airK;
  car.airMax = 3.0f * sqrtf(V.airK);
}

// ======================= ITEMS =======================
static void addItem(float x, uint8_t type, float yoff) {
  for (int i = 0; i < MAX_ITEMS; i++)
    if (!items[i].on) { items[i].on = true; items[i].x = x; items[i].type = type; items[i].y = terrainH(save.stage, x) + yoff; return; }
}
static void spawnItems() {
  while (spawnX < car.x + 70.0f) {
    if (spawnX - lastFuelX > 180.0f + (float)(rnd() % 60)) { addItem(spawnX, 2, 1.0f); lastFuelX = spawnX; spawnX += 12.0f; continue; }
    uint32_t r = rnd() % 100;
    if (r < 38) { int n = 3 + rnd() % 6; for (int i = 0; i < n; i++) addItem(spawnX + i * 1.7f, 0, 1.1f); spawnX += n * 1.7f + 8.0f; }
    else if (r < 44) { addItem(spawnX, 1, 1.3f); spawnX += 10.0f; }
    else spawnX += 6.0f + (float)(rnd() % 10);
  }
  for (int i = 0; i < MAX_ITEMS; i++) if (items[i].on && items[i].x < car.x - 30.0f) items[i].on = false;
}
static void collectItems() {
  for (int i = 0; i < MAX_ITEMS; i++) {
    if (!items[i].on) continue;
    float dx = items[i].x - car.x, dy = items[i].y - car.y;
    if (dx * dx + dy * dy < 2.6f) {
      items[i].on = false;
      if (items[i].type == 2) fuel = VEH[save.veh].fuel;
      else { uint32_t v = (items[i].type == 1) ? 100 : 10; save.coins += v; runCoins += v; saveLater(); }
    }
  }
}

// ======================= RUN CONTROL =======================
static void resetTiming() { lastUs = micros(); accT = 0; }
static void startRun() {
  setupCar();
  const Vehicle& V = VEH[save.veh];
  float om0 = 2.0f * PI * V.freq, sc0 = fminf(car.travel, STAGES[save.stage].g / (om0 * om0));   // spawn at static ride height
  float bR = -(V.ary - (car.travel - sc0) - V.rr), bF = -(V.afy - (car.travel - sc0) - V.rf);
  car.x = 2.0f; car.y = terrainH(save.stage, 2.0f) + fmaxf(bR, bF) + 0.03f; car.th = 0; car.vx = car.vy = car.w = 0;
  car.thr = 0; car.airIn = 0; car.hdx = car.hdy = car.hvx = car.hvy = 0;
  car.px = car.x; car.py = car.y; car.pth = car.th; shakeAmp = 0; renderAlpha = 1.0f;
  for (int i = 0; i < 2; i++) car.wh[i] = Wheel();
  fuel = V.fuel; dist = 0; runCoins = 0; crashed = false; newBest = false;
  crashT = 0; idleT = 0; airT = 0; rotAcc = 0; wheelieT = 0; popT = 0;
  for (int i = 0; i < MAX_ITEMS; i++) items[i].on = false;
  for (int i = 0; i < MAX_PARTS; i++) parts[i].life = 0;
  spawnX = 14.0f; lastFuelX = 0.0f;
  rngState = esp_random() | 1u;
  camX = car.x + 3.0f; camY = car.y;
  state = S_PLAY; resetTiming();
}
static void endRun() {
  int d = (int)dist;
  if (d > save.best[save.stage]) { save.best[save.stage] = (uint16_t)min(d, 65000); newBest = true; }
  saveNow(); crashSel = 0; state = S_CRASH;
}

// ======================= PHYSIK =======================
static void physicsStep(float dt, bool gas, bool brake) {
  const Vehicle& V = VEH[save.veh];
  const uint8_t st = save.stage;
  const Stage& S = STAGES[st];
  car.px = car.x; car.py = car.y; car.pth = car.th;
  const float c = cosf(car.th), s = sinf(car.th);
  float Fx = 0, Fy = -car.m * S.g, Tq = 0;
  auto applyF = [&](float px, float py, float fx, float fy) { Fx += fx; Fy += fy; Tq += (px - car.x) * fy - (py - car.y) * fx; };

  if (crashed) { gas = false; brake = false; }
  bool canGas = gas && fuel > 0.0f;
  car.thr += ((canGas ? 1.0f : 0.0f) - car.thr) * fminf(1.0f, dt * 5.0f);
  float vFwd = car.vx * c + car.vy * s;
  float thw = remainderf(car.th, 2.0f * PI);
  float pitchCut = (thw > 0.5f) ? constrain(1.0f - (thw - 0.5f) / 0.5f, 0.0f, 1.0f) : 1.0f;   // ease off when the nose gets too high
  float gScale = 0.45f + 0.55f * fminf(1.0f, S.g / 9.81f);                                         // less torque in low gravity
  float drive = car.fmax * car.thr * pitchCut * gScale * (1.0f - vFwd / car.vmax);
  if (drive < 0) drive = 0;
  if (drive > car.fmax) drive = car.fmax;
  int grounded = 0;

  for (int i = 0; i < 2; i++) {
    float lx = i ? V.afx : V.arx, ly = i ? V.afy : V.ary, r = i ? V.rf : V.rr;
    float awx = car.x + lx * c - ly * s, awy = car.y + lx * s + ly * c;
    float wx = awx + s * car.travel, wy = awy - c * car.travel;
    float sl = terrainSlope(st, wx);
    float hh = terrainH(st, wx);
    float inv = 1.0f / sqrtf(1.0f + sl * sl);
    float nx = -sl * inv, ny = inv, tx = inv, ty = sl * inv;
    float pen = r - (wy - hh) * ny;
    Wheel& W = car.wh[i];
    float share = i ? car.fs : (1.0f - car.fs);
    if (pen > 0.0f) {
      float al = -s * nx + c * ny; if (al < 0.4f) al = 0.4f;
      float comp = pen / al, extra = 0;
      if (comp > car.travel) { comp = car.travel; extra = pen - comp * al; if (extra < 0) extra = 0; }
      if (!W.contact) { W.prev = comp; if (car.vy < -3.5f && !crashed) shakeAmp = fmaxf(shakeAmp, fminf(2.5f, -car.vy * 0.18f)); }
      float cdot = (comp - W.prev) / dt; W.prev = comp;
      float fsN = car.k * comp + car.cd * cdot + car.k * 8.0f * extra;
      if (fsN < 0) fsN = 0;
      applyF(awx, awy, nx * fsN, ny * fsN);                      // wheel pushes along the ground normal

      float pvx = car.vx - car.w * (awy - car.y), pvy = car.vy + car.w * (awx - car.x);
      float vt = pvx * tx + pvy * ty;
      float Ftmax = car.mu * S.grip * (fsN + 0.25f * car.m * (S.g + 3.0f));
      float ft;
      if (brake) {
        if (vt > 0.5f) ft = -fminf(vt * car.m * 2.0f, Ftmax * 0.7f);
        else ft = -0.15f * car.fmax * fmaxf(0.0f, 1.0f + fminf(0.0f, vFwd) / 6.0f);
      } else if (car.thr > 0.02f) ft = drive * share;
      else { float Fr = 0.10f * fsN; ft = -constrain(vt * car.m * 0.5f, -Fr, Fr); }
      ft = constrain(ft, -Ftmax, Ftmax);
      float wcx = awx + s * (car.travel - comp), wcy = awy - c * (car.travel - comp);
      applyF(wcx, wcy, tx * ft, ty * ft);        // traction acts at the wheel => real squat / wheelie torque

      float spin = vt / r;
      bool slip = (car.thr > 0.5f && !brake && ft >= Ftmax * 0.97f);
      if (slip) spin = fmaxf(spin, 14.0f);
      if (brake) spin *= 0.15f;
      W.spinV = spin; W.slip = slip; W.vt = vt;
      W.contact = true; W.comp = comp; grounded++;
      W.cx = wcx - nx * r; W.cy = wcy - ny * r;
    } else {
      W.contact = false; W.slip = false;
      W.comp -= 2.5f * dt; if (W.comp < 0) W.comp = 0;
      float target = canGas ? 30.0f : (brake ? 0.0f : W.spinV);
      W.spinV += (target - W.spinV) * fminf(1.0f, dt * 3.0f);
    }
    W.ang += W.spinV * dt;
  }

  // hull vs terrain (also roof contact = crash)
  float kc = car.m * 1500.0f, cc = car.m * 55.0f;
  for (int i = 0; i < V.nHull; i++) {
    float lx = V.hull[i][0], ly = V.hull[i][1];
    float px = car.x + lx * c - ly * s, py = car.y + lx * s + ly * c;
    float pen = terrainH(st, px) - py;
    if (pen > 0.0f) {
      float sl = terrainSlope(st, px);
      float inv = 1.0f / sqrtf(1.0f + sl * sl);
      float nx = -sl * inv, ny = inv, tx = inv, ty = sl * inv;
      float pvx = car.vx - car.w * (py - car.y), pvy = car.vy + car.w * (px - car.x);
      float vn = pvx * nx + pvy * ny, vt = pvx * tx + pvy * ty;
      float Fn = kc * pen - cc * vn; if (Fn < 0) Fn = 0;
      float Ff = -constrain(vt * car.m * 3.0f, -0.6f * Fn, 0.6f * Fn);
      applyF(px, py, nx * Fn + tx * Ff, ny * Fn + ty * Ff);
      if (fabsf(vt) > 2.5f && (rnd() % 6) == 0) emit(px, py, frand() * 2.0f, 1.5f + fabsf(frand()) * 2.0f, 0.35f, 3);
      if (!crashed && pen > 0.02f && ly > V.hy * 0.55f) { crashed = true; crashReason = 0; crashT = 0; }
    }
  }

  { float spd = sqrtf(car.vx * car.vx + car.vy * car.vy); Fx -= car.m * 0.0032f * car.vx * spd; Fy -= car.m * 0.0032f * car.vy * spd; }   // air drag
  // pilot input: smooth ramp -> speed-limited air lean / ground pitch authority
  float inp = (canGas ? 1.0f : 0.0f) - (brake ? 1.0f : 0.0f);
  if (crashed) inp = 0.0f;
  car.airIn += (inp - car.airIn) * fminf(1.0f, dt * 5.0f);
  if (grounded == 0) {
    if ((car.airIn > 0.0f && car.w < car.airMax) || (car.airIn < 0.0f && car.w > -car.airMax)) car.w += car.airIn * car.airA * dt;
    car.w *= (1.0f - 0.10f * dt);
  } else {
    Tq += car.airIn * ((grounded == 1) ? 2.0f : 0.35f) * car.I;
    car.w *= (1.0f - 1.0f * dt);
  }

  // driver head: spring-damper driven by felt acceleration
  {
    float cax = Fx / car.m, cay = Fy / car.m + S.g;
    float lax = cax * c + cay * s, lay = -cax * s + cay * c;
    float gain = 0.6f * (1.0f + 0.4f * (V.airK - 1.0f));
    float hk = crashed ? 15.0f : 110.0f, hc = crashed ? 2.0f : 10.5f;
    float ax = -gain * lax - hk * car.hdx - hc * car.hvx;
    float ay = -gain * (lay - S.g) - hk * car.hdy - hc * car.hvy;
    car.hvx += ax * dt; car.hvy += ay * dt;
    car.hdx += car.hvx * dt; car.hdy += car.hvy * dt;
    float lim = crashed ? 0.9f : 0.32f;
    car.hdx = constrain(car.hdx, -lim, lim); car.hdy = constrain(car.hdy, -lim * 0.8f, lim * 0.8f);
  }

  car.vx += Fx / car.m * dt; car.vy += Fy / car.m * dt; car.w += Tq / car.I * dt;
  car.w *= (1.0f - 0.15f * dt);
  car.vx = constrain(car.vx, -90.0f, 90.0f); car.vy = constrain(car.vy, -90.0f, 90.0f); car.w = constrain(car.w, -8.0f, 8.0f);
  car.x += car.vx * dt; car.y += car.vy * dt; car.th += car.w * dt;

  if (st == 3) {   // cave ceiling
    float ce = ceilH(st, car.x);
    if (car.y + 1.35f > ce) { car.y = ce - 1.35f; if (car.vy > 0) car.vy *= -0.3f; }
  }

  if (!crashed) {
    fuel -= dt * (canGas ? 3.2f : 0.6f); if (fuel < 0) fuel = 0;
    float cc2 = cosf(car.th), ss2 = sinf(car.th);
    float hl = V.hx + car.hdx, hv = V.hy + car.hdy;
    float hxw = car.x + hl * cc2 - hv * ss2, hyw = car.y + hl * ss2 + hv * cc2;
    if (hyw - terrainH(st, hxw) < V.hr) { crashed = true; crashReason = 0; crashT = 0; }
    if (fuel <= 0.0f) {
      if (fabsf(car.vx) + fabsf(car.vy) < 0.5f) idleT += dt; else idleT = 0;
      if (idleT > 1.6f) { crashed = true; crashReason = 1; crashT = 0; }
    }
    // stunts
    if (grounded == 0) { airT += dt; rotAcc += car.w * dt; }
    else {
      if (airT > 0.35f && !crashed) {
        int flips = (int)((fabsf(rotAcc) + 1.2f) / (2.0f * PI));
        char b[32];
        if (flips > 0) {
          if (flips > 1) snprintf(b, sizeof(b), "%dx %s", flips, rotAcc > 0 ? "Backflip" : "Frontflip");
          else snprintf(b, sizeof(b), "%s", rotAcc > 0 ? "Backflip" : "Frontflip");
          award(100 * flips, b);
        } else if (airT > 1.3f) award(40, "Air time");
      }
      airT = 0; rotAcc = 0;
    }
    if (grounded == 1 && car.wh[0].contact && car.th > 0.35f) wheelieT += dt;
    else { if (wheelieT > 1.5f && !crashed) award(min(100, (int)(wheelieT * 12.0f)), "Wheelie"); wheelieT = 0; }
  } else crashT += dt;

  if (car.x - 2.0f > dist) dist = car.x - 2.0f;
}

// ======================= ANZEIGE (neu für 480x320 in Farbe) =======================
struct Look { Farbe himmel, fern, nah, boden, kante, fleck; };
static const Look LOOK[NS] = {
  {0x7EC8EEU, 0x9BD0A8U, 0x6FB57CU, 0x8A5F3CU, 0x4FA84AU, 0x6E4A2DU},   // Hügel
  {0xF6D9A0U, 0xE8B877U, 0xD99C5CU, 0xD8A25AU, 0xF0C67EU, 0xB9834AU},   // Wüste
  {0x20325CU, 0x4C6A98U, 0x7391BCU, 0xB9D3EAU, 0xFFFFFFU, 0x96B6D6U},   // Arktis
  {0x15131FU, 0x1E1B2CU, 0x262238U, 0x4A4258U, 0x7C708FU, 0x352F42U},   // Höhle
  {0x1A2145U, 0x252F5CU, 0x2F3B70U, 0x7D4C48U, 0xB9BECDU, 0xE8C463U},   // Stadt
  {0x080B18U, 0x232838U, 0x343A4DU, 0x7C8190U, 0xC3C8D4U, 0x5F6474U},   // Mond
  {0xD98F66U, 0xBF6F4CU, 0xA8583BU, 0x9A4529U, 0xD27A4EU, 0x74301BU},   // Mars
  {0x2A1420U, 0x3C1B26U, 0x4C222AU, 0x3A2A2EU, 0xE8622AU, 0xF08A30U},   // Vulkan
};
static const Farbe LACK[NV] = {0xD9483BU, 0x3FA7D6U, 0x4C9A4AU, 0x7C5CE0U, 0xF0A030U, 0x2F6FD0U, 0xE0365AU, 0xF2C230U};

constexpr int KOPF = 34;                      // Höhe der Anzeige oben
static int16_t bodenY[BREITE / 2 + 2], deckeY[BREITE / 2 + 2], fernY[BREITE / 4 + 2], nahY[BREITE / 4 + 2];
static int links0 = 0, fernVersatz = 0, nahVersatz = 0;
static uint32_t bildZeit = 0;
static uint8_t weltSt = 0;
struct Deko { int16_t x, y; uint8_t typ; uint16_t zahl; };
static Deko deko[20];
static int dekoZahl = 0;

// Höhen werden zwischengespeichert, nur neu ins Bild kommende Spalten kosten Rechenzeit
static int32_t spTag[512];
static int16_t spBoden[512], spDecke[512];
static uint8_t spSt = 255;
static void spalte(uint8_t st, int w2, int16_t& b, int16_t& d) {
  if (spSt != st) { for (auto& t : spTag) t = 0x7fffffff; spSt = st; }
  int i = w2 & 511;
  if (spTag[i] != w2) {
    spTag[i] = w2;
    float x = w2 * 2 / SC;
    spBoden[i] = (int16_t)lroundf(terrainH(st, x) * SC);
    spDecke[i] = st == 3 ? (int16_t)lroundf(ceilH(st, x) * SC) : 0;
  }
  b = spBoden[i]; d = spDecke[i];
}

// Einmal pro Bild: alles berechnen, was sich die acht Bildstreifen teilen
static void vorbereiten() {
  bildZeit = millis();
  weltSt = state == S_STAGE ? stCur : save.stage;
  if (state == S_STAGE) {
    camX = 40.0f + fmodf(bildZeit * 0.004f, 400.0f);
    camY = terrainH(stCur, camX) - 1.0f;
  }
  setCam();
  int links = camPX - CX;
  links0 = links & ~1;
  for (int i = 0; i <= BREITE / 2 + 1; i++) {
    int w = links0 + i * 2; int16_t b, d;
    spalte(weltSt, w >> 1, b, d);
    bodenY[i] = CY - (b - camPY);
    if (weltSt == 3) {
      int cell = fdiv(w, 72), u = fmodp(w, 72), len = 12 + (int)(hash32((uint32_t)cell) % 9) * 3, dd = abs(u - 15);
      deckeY[i] = CY - (d - camPY) + (dd < 15 ? len * (15 - dd) / 15 : 0);
    }
  }
  auto kamm = [&](int16_t* ziel, int& versatz, float par, float freq, float base, float amp) {
    int off = (int)floorf(camPX * par), start = off & ~3;
    versatz = start - off;
    for (int i = 0; i <= BREITE / 4 + 1; i++) {
      float u = (start + i * 4) * freq;
      float s = weltSt == 2 ? 1.0f - fabsf(fmodf(fabsf(u), 2.0f) - 1.0f) * 2.0f : sinf(u) + 0.5f * sinf(u * 2.3f + 1.0f);
      ziel[i] = (int16_t)(base - amp * s + camPY * 0.06f);
    }
  };
  kamm(fernY, fernVersatz, 0.08f, 0.013f, 176, 22);
  kamm(nahY, nahVersatz, 0.18f, 0.021f, 206, 16);

  dekoZahl = 0;
  float x0 = (camPX - CX) / SC, x1 = x0 + BREITE / SC;
  for (int i = (int)floorf(x0 / 6.0f) - 1; i <= (int)floorf(x1 / 6.0f) + 1 && dekoZahl < 18; i++) {
    uint32_t h = hash32((uint32_t)(i * 7919 + weltSt * 131));
    float x = i * 6.0f + (h & 7) * 0.4f;
    if (x < 12.0f || fabsf(terrainSlope(weltSt, x)) > 0.45f) continue;
    deko[dekoZahl++] = {(int16_t)sxOf(x), (int16_t)syOf(terrainH(weltSt, x)), (uint8_t)((h >> 8) % 6), 0};
  }
  for (int m = max(100, (int)floorf(x0 / 100.0f) * 100); m <= (int)x1 + 2 && dekoZahl < 20; m += 100)
    deko[dekoZahl++] = {(int16_t)sxOf((float)m), (int16_t)syOf(terrainH(weltSt, (float)m)), 99, (uint16_t)m};
}

static void linie(float x0, float y0, float x1, float y1, float dick, Farbe c) {
  float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
  if (l < 0.5f || !imStreifen((int)(fminf(y0, y1) - dick), (int)(fabsf(dy) + 2 * dick + 2))) return;
  float nx = -dy / l * dick / 2, ny = dx / l * dick / 2;
  float p[4][2] = {{x0 + nx, y0 + ny}, {x1 + nx, y1 + ny}, {x1 - nx, y1 - ny}, {x0 - nx, y0 - ny}};
  viereck(p, c);
}

// Senkrechter Balken direkt in den Bildspeicher, viel schneller als fillRect (Farbe aus roh())
static uint16_t roh(Farbe c) {
  c = f(c);
  uint16_t w = (uint16_t)(((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F));
  return (uint16_t)(w << 8 | w >> 8);
}
static inline void saeule(int x, int b, int y0, int y1, uint16_t c) {
  if (x < 0) { b += x; x = 0; }
  if (x + b > BREITE) b = BREITE - x;
  y0 = max(y0, streifenY); y1 = min(y1, streifenY + STREIFEN);
  if (b <= 0 || y0 >= y1) return;
  uint16_t* p = (uint16_t*)streifen.getBuffer() + (y0 - streifenY) * BREITE + x;
  for (int y = y0; y < y1; y++, p += BREITE)
    for (int i = 0; i < b; i++) p[i] = c;
}

static void drawBackground(uint8_t st) {
  const Look& K = LOOK[st];
  rechteck(0, 0, BREITE, HOEHE, K.himmel);
  float t = bildZeit * 0.001f;
  if (st == 2 || st == 4 || st == 5 || st == 6)
    for (int i = 0; i < 26; i++) rechteck((i * 149 + 31) % 474, 42 + (i * 61) % 120, 2, 2, st == 6 ? 0xF6D3B8U : 0xC9D2F0U);
  switch (st) {
    case 0:
      kreis(400, 84, 22, 0xFFE27AU);
      for (int i = 0; i < 3; i++) {
        int x = wrapi(i * 210 - camPX * 0.05f, 620) - 70, y = 66 + i * 24;
        kasten(x, y, 70, 14, 7, HELL); kasten(x + 14, y - 9, 36, 18, 9, HELL);
      }
      break;
    case 1: kreis(390, 88, 32, 0xFBE7BEU); kreis(390, 88, 23, 0xFFF6DAU); break;
    case 2:
      for (int i = 0; i < 60; i++) {
        int y = 58 + (int)(12 * sinf(i * 0.16f + t * 0.4f));
        rechteck(i * 8, y, 8, 10, 0x2F8F80U); rechteck(i * 8, y + 10, 8, 8, 0x27606FU);
      }
      break;
    case 4: kreis(400, 78, 15, 0xF3E9C6U); break;
    case 5: kreis(390, 86, 24, 0x3E8FC9U); kreis(383, 80, 8, 0x6FBF8BU); kreis(398, 95, 6, 0x6FBF8BU); break;
    case 6: kreis(350, 74, 8, 0xF3D9C2U); kreis(420, 100, 5, 0xF3D9C2U); break;
    case 7: {
      int cx = wrapi(380 - camPX * 0.06f, 760) - 140;
      dreieck(cx, 92, cx - 150, 260, cx + 150, 260, 0x4A2630U);
      dreieck(cx, 92, cx - 20, 116, cx + 20, 116, 0xF0702CU);
      for (int i = 0; i < 5; i++) kreis(cx + (int)(8 * sinf(t + i)) + i * 5, 82 - i * 11, 8 + i, 0x4B3A44U);
      break;
    }
  }
  if (st == 4) {                                                  // Häuserreihe
    int off = (int)(camPX * 0.12f), base = fdiv(off, 58);
    for (int k = 0; k < 10; k++) {
      int idx = base + k, x = idx * 58 - off, h = 60 + (int)(hash32((uint32_t)idx) % 80), y = 230 + (int)(camPY * 0.06f) - h;
      uint32_t hh = hash32((uint32_t)idx * 7u);
      rechteck(x, y, 50, HOEHE - y, K.nah);
      for (int w = 0; w < 8; w++) if ((hh >> w) & 1) rechteck(x + 10 + (w & 1) * 20, y + 10 + (w >> 1) * 18, 9, 10, 0xD9B75CU);
    }
  } else if (st != 3) {
    // Nur bis zum Vordergrund zeichnen, der Rest wäre doch verdeckt
    uint16_t a = roh(K.fern), b = roh(K.nah);
    auto grund = [&](int x) { int k = constrain(x / 2, 0, BREITE / 2 - 2); return (int)max(bodenY[k], bodenY[k + 2]) + 2; };
    for (int i = 0; i <= BREITE / 4 + 1; i++) {
      int x = i * 4 + fernVersatz;
      if (st != 7) saeule(x, 4, fernY[i], grund(x), a);
    }
    for (int i = 0; i <= BREITE / 4 + 1; i++) {      // zweiter Durchgang, damit die nahe Kette ganz vorn liegt
      int x = i * 4 + nahVersatz;
      saeule(x, 4, nahY[i], grund(x), b);
    }
  }
  if (st == 2) for (int i = 0; i < 14; i++) kreis((int)(i * 137 + t * 26 + 10 * sinf(t + i)) % BREITE, 40 + (int)(i * 83 + t * 60) % 200, 2, HELL);
}

static void drawTerrain(uint8_t st) {
  const Look& K = LOOK[st];
  int versatz = links0 - (camPX - CX);
  uint16_t g = roh(K.boden), r = roh(K.kante);
  int dicke = st == 2 ? 14 : st == 0 ? 9 : 5;
  for (int i = 0; i <= BREITE / 2; i++) {
    int x = i * 2 + versatz, y = bodenY[i];
    if (st == 3) { saeule(x, 2, 0, deckeY[i] - 4, g); saeule(x, 2, deckeY[i] - 4, deckeY[i], r); }
    saeule(x, 2, y, y + dicke, r);
    saeule(x, 2, y + dicke, HOEHE, g);
  }
  // Steine und Fenster im Boden, wandern mit der Welt mit
  const int GX = st == 4 ? 40 : 58, GY = st == 4 ? 44 : 38;
  int links = camPX - CX, wOben = camPY + CY - streifenY, wUnten = wOben - STREIFEN - 24;
  for (int cx = fdiv(links, GX) - 1; cx <= fdiv(links + BREITE, GX); cx++)
    for (int cy = fdiv(wUnten, GY); cy <= fdiv(wOben + 24, GY); cy++) {
      uint32_t h = hash32((uint32_t)(cx * 131 + cy * 977));
      if (h % 3 == 0) continue;
      int x = cx * GX + (st == 4 ? 10 : (h >> 4) % 34) - links, y = CY - (cy * GY + (st == 4 ? 14 : (h >> 9) % 20) - camPY);
      int i = constrain((x + 8 - versatz) / 2, 0, BREITE / 2);
      if (y < max(bodenY[i], max(bodenY[max(0, i - 8)], bodenY[min(BREITE / 2, i + 8)])) + dicke + 7) continue;
      if (st == 4) rechteck(x, y, 16, 20, h & 64 ? K.fleck : 0x5C3636U);
      else if (st == 7) rechteck(x, y, 10 + (h >> 14) % 22, 3, K.fleck);
      else kasten(x, y, 8 + (h >> 14) % 12, 6, 3, K.fleck);
    }
}

static void drawDecor(uint8_t st) {
  for (int i = 0; i < dekoZahl; i++) {
    int x = deko[i].x, y = deko[i].y + 1, t = deko[i].typ;
    if (x < -40 || x > BREITE + 40) continue;
    if (t == 99) {                                                // Schild alle 100 m
      char b[12]; snprintf(b, sizeof b, "%u m", deko[i].zahl);
      rechteck(x - 2, y - 44, 4, 44, 0x6B4A2EU);
      kasten(x - 34, y - 66, 68, 25, 5, 0xF1E6CCU);
      text(b, x, y - 60, KLEIN, 0x3A2A1CU, MITTIG);
      continue;
    }
    switch (st) {
      case 0:
        if (t < 2) { rechteck(x - 3, y - 30, 6, 30, 0x6B4A2EU); kreis(x, y - 40, 17, 0x3F8F46U); kreis(x - 10, y - 30, 11, 0x3F8F46U); kreis(x + 10, y - 31, 11, 0x3F8F46U); }
        else if (t == 2) { kreis(x, y - 5, 9, 0x4A9C4CU); kreis(x + 10, y - 3, 7, 0x4A9C4CU); }
        break;
      case 1:
        if (t < 2) { const Farbe k = 0x4E8F4FU; kasten(x - 4, y - 36, 9, 36, 4, k); kasten(x - 16, y - 28, 6, 14, 3, k); rechteck(x - 13, y - 18, 10, 5, k); kasten(x + 11, y - 32, 6, 14, 3, k); rechteck(x + 4, y - 22, 10, 5, k); }
        else if (t == 2) kasten(x - 9, y - 8, 20, 9, 4, 0xB07C46U);
        break;
      case 2:
        if (t < 3) { rechteck(x - 3, y - 10, 6, 10, 0x5B432FU); dreieck(x - 18, y - 9, x + 18, y - 9, x, y - 34, 0x2E6E62U); dreieck(x - 13, y - 25, x + 13, y - 25, x, y - 48, 0x2E6E62U); dreieck(x - 6, y - 37, x + 6, y - 37, x, y - 48, HELL); }
        break;
      case 3:
        if (t < 3) dreieck(x - 9, y, x + 9, y, x, y - 20 - t * 6, 0x5A5070U);
        else if (t == 3) { dreieck(x - 2, y, x + 12, y, x + 6, y - 18, 0x59D0C8U); dreieck(x - 10, y, x + 1, y, x - 5, y - 12, 0x3FA7B0U); }
        break;
      case 4:
        if (t == 0) { rechteck(x - 2, y - 40, 3, 40, 0x9AA3BCU); if ((bildZeit / 400) & 1) kreis(x, y - 42, 3, 0xE0483CU); }
        else if (t == 1) { kasten(x - 13, y - 14, 26, 14, 2, 0x8D96ADU); kreis(x, y - 7, 4, 0x4A5268U); }
        else if (t == 2) { rechteck(x - 15, y - 18, 3, 18, 0x4A5268U); rechteck(x + 12, y - 18, 3, 18, 0x4A5268U); kasten(x - 24, y - 46, 48, 30, 4, 0x3FA7D6U); rechteck(x - 15, y - 35, 30, 5, HELL); }
        break;
      case 5:
        if (t < 2) kasten(x - 9, y - 8, 19, 9, 4, 0x5F6474U);
        else if (t == 2) { rechteck(x - 1, y - 34, 3, 34, 0xC3C8D4U); rechteck(x + 2, y - 34, 18, 11, AKZENTE[einst.farbe]); }
        break;
      case 6:
        if (t < 2) dreieck(x - 11, y, x + 10, y, x - 2, y - 28 - t * 9, 0x7E3620U);
        else if (t == 2) kreis(x, y - 6, 9, 0x7E3620U);
        break;
      default:
        if (t < 3) dreieck(x - 10, y, x + 10, y, x, y - 32, 0x241A1FU);
        else if (t == 3) { int h = 10 + (int)((bildZeit / 80 + i) % 5) * 3; dreieck(x - 7, y, x + 7, y, x, y - h - 8, 0xF0702CU); dreieck(x - 4, y, x + 4, y, x, y - h, 0xFFD35AU); }
    }
  }
}

static void muenze(int x, int y, int r, int br) {
  kasten(x - br, y - r, 2 * br, 2 * r, br, 0xE0A020U);
  if (br > 3) kasten(x - br + 3, y - r + 3, 2 * br - 6, 2 * r - 6, br - 3, 0xFFD85AU);
}
static void drawItems() {
  for (auto& it : items) {
    if (!it.on) continue;
    int x = sxOf(it.x), y = syOf(it.y);
    if (x < -20 || x > BREITE + 20) continue;
    if (it.type == 0) muenze(x, y, 9, 3 + (int)(6.0f * fabsf(cosf(bildZeit * 0.004f + it.x))));
    else if (it.type == 1) {                                      // Goldbarren: 100
      float p[4][2] = {{x - 17.f, y + 9.f}, {x + 17.f, y + 9.f}, {x + 11.f, y - 8.f}, {x - 11.f, y - 8.f}};
      viereck(p, 0xE0A020U); rechteck(x - 9, y - 5, 18, 4, 0xFFE68AU);
    } else {                                                      // Kanister
      rechteck(x - 4, y - 18, 10, 4, 0x8E1F22U); rechteck(x + 7, y - 17, 5, 6, HELL);
      kasten(x - 11, y - 14, 22, 27, 4, 0xD9363AU);
      linie(x - 6, y - 7, x + 6, y + 6, 3, HELL); linie(x + 6, y - 7, x - 6, y + 6, 3, HELL);
    }
  }
}
static void drawParts() {
  for (int i = 0; i < MAX_PARTS; i++) {
    const Part& p = parts[i];
    if (p.life <= 0.0f) continue;
    int x = sxOf(p.x), y = syOf(p.y);
    if (p.t == 2) kreis(x, y, 2 + (int)((0.9f - p.life) * 5), 0x9A9FAEU);
    else if (p.t == 3) rechteck(x - 2, y - 2, 4, 3, 0xFFC040U);
    else if (p.t == 4) rechteck(x - 1, y - 1, 3, 3, 0xF0702CU);
    else rechteck(x - 2, y - 2, p.life > 0.3f ? 5 : 3, p.life > 0.3f ? 5 : 3, p.t == 1 ? HELL : LOOK[weltSt].kante);
  }
}

static void drawVehicle(const Vehicle& V, Farbe lack, float trav, float ox, float oy, float th, float sc,
                        float cR, float cF, float aR, float aF, float hdx, float hdy, bool dead) {
  if (!imStreifen((int)(oy - 3.4f * sc), (int)(6.8f * sc))) return;
  const float c = cosf(th), s = sinf(th);
  auto X = [&](float lx, float ly) { return ox + (lx * c - ly * s) * sc; };
  auto Y = [&](float lx, float ly) { return oy - (lx * s + ly * c) * sc; };
  auto L = [&](float ax, float ay, float bx, float by, float d, Farbe f) { linie(X(ax, ay), Y(ax, ay), X(bx, by), Y(bx, by), d * sc, f); };
  const Farbe dunkel = mische(lack, 0x000000U, 0.45f), metall = 0xAEB6CCU, reifen = 0x20242FU;
  // Fahrer, sitzt hinter dem Blech
  float hx = V.hx + hdx, hy = V.hy + hdy;
  float shx = V.sx + (hx - V.sx) * 0.7f, shy = V.sy + (hy - V.sy) * 0.7f;
  L(V.sx, V.sy, V.fx, V.fy, 0.16f, 0x35406BU);
  L(V.sx, V.sy, shx, shy, 0.3f, 0x25A797U);
  auto kopf = [&]() {
    int r = max(3, (int)(V.hr * sc));
    kreis(X(hx, hy), Y(hx, hy), r, 0xF4F1E8U);                    // Helm mit Visier
    L(hx + 0.02f, hy, hx + V.hr * 0.95f, hy, V.hr * 0.75f, dead ? 0xD9363AU : 0x26304CU);
  };
  for (int k = 0; k < V.nPoly; k++) {
    const Poly& p = V.poly[k];
    float ax = X(p.p[0][0], p.p[0][1]), ay = Y(p.p[0][0], p.p[0][1]);
    for (int i = 1; i + 1 < p.n; i++)
      dreieck(ax, ay, X(p.p[i][0], p.p[i][1]), Y(p.p[i][0], p.p[i][1]), X(p.p[i + 1][0], p.p[i + 1][1]), Y(p.p[i + 1][0], p.p[i + 1][1]), p.col ? lack : 0xA9DDF2U);
    for (int i = 0; i < p.n; i++) { int j = (i + 1) % p.n; L(p.p[i][0], p.p[i][1], p.p[j][0], p.p[j][1], 0.06f, dunkel); }
  }
  kopf();
  float wy[2];
  for (int i = 0; i < 2; i++) wy[i] = (i ? V.afy : V.ary) - (trav - (i ? cF : cR));
  if (V.arch > 1.01f)
    for (int i = 0; i < 2; i++) { float lx = i ? V.afx : V.arx; kreis(X(lx, wy[i]), Y(lx, wy[i]), (int)((i ? V.rf : V.rr) * V.arch * sc), 0x151823U); }
  for (int k = 0; k < V.nLines; k++)
    L(V.lines[k][0], V.lines[k][1], V.lines[k][2], V.lines[k][3], 0.09f, V.lines[k][4] > 0.5f ? metall : dunkel);
  L(shx, shy, V.ux, V.uy, 0.13f, 0x25A797U);                       // Arm zum Lenker
  for (int i = 0; i < 2; i++) {
    float lx = i ? V.afx : V.arx, r = (i ? V.rf : V.rr) * sc, a = i ? aF : aR;
    L(lx, i ? V.afy : V.ary, lx, wy[i], 0.12f, metall);
    float mx = X(lx, wy[i]), my = Y(lx, wy[i]);
    int zahl = V.knob == 1 ? 8 : V.knob == 2 ? 12 : 0;
    for (int k = 0; k < zahl; k++) {
      float w = a + k * (6.2832f / zahl);
      linie(mx + cosf(w) * r * 0.8f, my + sinf(w) * r * 0.8f, mx + cosf(w) * r * 1.1f, my + sinf(w) * r * 1.1f, r * 0.24f, reifen);
    }
    kreis(mx, my, (int)r, reifen);
    kreis(mx, my, (int)(r * 0.58f), metall);
    for (int k = 0; k < 2; k++) {
      float w = a + k * 1.5708f, dx = cosf(w) * r * 0.55f, dy = sinf(w) * r * 0.55f;
      linie(mx - dx, my - dy, mx + dx, my + dy, fmaxf(2, r * 0.13f), 0x5A6280U);
    }
  }
}

static void carPose(float& ix, float& iy, float& ith) {
  float a = renderAlpha;
  ix = car.px + (car.x - car.px) * a; iy = car.py + (car.y - car.py) * a; ith = car.pth + (car.th - car.pth) * a;
}
static void drawCarWorld() {
  const Vehicle& V = VEH[save.veh];
  float ix, iy, ith; carPose(ix, iy, ith);
  float ox = ix * SC - camPX + CX, oy = CY - (iy * SC - camPY);
  if (weltSt == 3 && !crashed) {                                   // Scheinwerfer in der Höhle
    float fx = ox + (V.afx + 0.7f) * SC * cosf(ith), fy = oy - (V.afx + 0.7f) * SC * sinf(ith);
    float a = ith - 0.16f, b = ith + 0.10f;
    dreieck(fx, fy, fx + 150 * cosf(a), fy - 150 * sinf(a), fx + 150 * cosf(b), fy - 150 * sinf(b), 0x3A3650U);
  }
  drawVehicle(V, LACK[save.veh], effTravel(save.veh), ox, oy, ith, SC, car.wh[0].comp, car.wh[1].comp,
              car.wh[0].ang, car.wh[1].ang, car.hdx, car.hdy, crashed);
}

static void vehBounds(const Vehicle& V, float& x0, float& x1, float& y0, float& y1) {
  x0 = fminf(V.arx - V.rr, V.afx - V.rf); x1 = fmaxf(V.arx + V.rr, V.afx + V.rf);
  y0 = 1e9f; y1 = -1e9f;
  for (int i = 0; i < V.nHull; i++) {
    x0 = fminf(x0, V.hull[i][0]); x1 = fmaxf(x1, V.hull[i][0]);
    y0 = fminf(y0, V.hull[i][1]); y1 = fmaxf(y1, V.hull[i][1]);
  }
  y1 = fmaxf(y1, V.hy + V.hr);
  y0 = fminf(y0, V.ary - V.travel * 0.87f - V.rr); y0 = fminf(y0, V.afy - V.travel * 0.87f - V.rf);
}
static void drawVehiclePreview(uint8_t idx, int cx, int cy, float maxW, float maxH) {
  const Vehicle& V = VEH[idx];
  float x0, x1, y0, y1; vehBounds(V, x0, x1, y0, y1);
  float sc = fminf(maxW / (x1 - x0), maxH / (y1 - y0));
  float a = bildZeit * 0.002f, bob = 0.02f * sinf(bildZeit * 0.004f);
  drawVehicle(V, LACK[idx], V.travel * (1.0f + 0.06f * save.upg[idx][1]), cx - 0.5f * (x0 + x1) * sc, cy + 0.5f * (y0 + y1) * sc,
              0.0f, sc, 0.3f * V.travel + bob, 0.3f * V.travel - bob, a, a, 0.0f, bob, false);
}

static void guthaben() {
  char b[16]; snprintf(b, sizeof b, "%lu", (unsigned long)save.coins);
  text(b, 466, 9, GROSS, HELL, RECHTSB);
  streifen.setFont(GROSS.font);
  if (imStreifen(0, KOPF)) muenze(466 - streifen.textWidth(b) - 15, 17, 8, 8);
}
static void drawHud() {
  rechteck(0, 0, BREITE, KOPF, DUNKEL);
  rechteck(12, 13, 10, 13, 0xD9363AU); rechteck(14, 9, 6, 3, 0xD9363AU);
  kasten(28, 10, 124, 15, 7, FLAECHE2);
  float anteil = fuel / VEH[save.veh].fuel;
  if (anteil > 0.2f || (bildZeit / 250) & 1) kasten(30, 12, (int)(120 * anteil), 11, 5, anteil > 0.3f ? 0x4CC26BU : 0xE0524DU);
  char b[20]; snprintf(b, sizeof b, "%d m", (int)dist);
  text(b, 240, 9, GROSS, HELL, MITTIG);
  guthaben();
  if (popT > 0.0f && state == S_PLAY) {
    kasten(110, 44, 260, 32, 10, AKZENTE[einst.farbe]);
    text(popTxt, 240, 53, MITTEL, HELL, MITTIG);
  }
}
static void kopfzeile(const char* s) { rechteck(0, 0, BREITE, KOPF, DUNKEL); text(s, 16, 9, GROSS, HELL); guthaben(); }

static void balken(int y, const char* name, float v) {
  text(name, 330, y, KLEIN, GRAU);
  kasten(330, y + 18, 130, 9, 4, FLAECHE2);
  kasten(330, y + 18, (int)(130 * constrain(v, 0.07f, 1.0f)), 9, 4, AKZENTE[einst.farbe]);
}
static void knopf(int x, int y, int w, int h, const char* s, bool an, const Schrift& sch = GROSS) {
  kasten(x, y, w, h, 10, an ? AKZENTE[einst.farbe] : FLAECHE2);
  text(s, x + w / 2, y + (h - sch.hoehe) / 2, sch, an ? HELL : GRAU, MITTIG);
}
static void zustand(char* b, size_t n, bool meins, bool gewaehlt, uint16_t preis) {
  if (gewaehlt) snprintf(b, n, "Selected");
  else if (meins) snprintf(b, n, "Press: select");
  else if (save.coins >= preis) snprintf(b, n, "Press: buy for %u", preis);
  else snprintf(b, n, "Costs %u coins", preis);
}

static void drawMain() {
  static const char* const namen[4] = {"Drive", "Vehicle", "Track", "Tuning"};
  char b[48];
  kopfzeile("Hill Racer");
  for (int i = 0; i < 4; i++) knopf(16, 50 + i * 58, 170, 48, namen[i], i == mainSel);
  kasten(202, 50, 262, 222, 14, FLAECHE);
  drawVehiclePreview(save.veh, 333, 130, 210, 120);
  text(VEH[save.veh].name, 333, 210, MITTEL, HELL, MITTIG);
  snprintf(b, sizeof b, "%s, best %u m", STAGES[save.stage].name, save.best[save.stage]);
  text(b, 333, 240, KLEIN, GRAU, MITTIG);
  text("Press: open     Press long: quit", 240, 294, KLEIN, GRAU, MITTIG);
}
static void drawVehScreen() {
  const Vehicle& V = VEH[vehCur];
  char b[48];
  kopfzeile(V.name);
  kasten(16, 50, 296, 186, 14, FLAECHE);
  dreieck(26, 143, 38, 131, 38, 155, GRAU); dreieck(302, 143, 290, 131, 290, 155, GRAU);
  drawVehiclePreview(vehCur, 164, 143, 220, 150);
  balken(54, "Speed", V.vmax / 40.0f); balken(100, "Power", V.fmax / V.mass / 10.0f);
  balken(146, "Grip", V.mu / 1.5f); balken(192, "Suspension", V.travel / 0.8f);
  zustand(b, sizeof b, save.vehOwned & (1 << vehCur), vehCur == save.veh, V.price);
  text(b, 240, 252, MITTEL, HELL, MITTIG);
  text("Left / right: browse     Press long: back", 240, 288, KLEIN, GRAU, MITTIG);
}
static void drawStageScreen() {
  char b[64];
  kopfzeile(STAGES[stCur].name);
  rechteck(0, 236, BREITE, 84, DUNKEL);
  dreieck(12, 136, 28, 120, 28, 152, HELL); dreieck(468, 136, 452, 120, 452, 152, HELL);
  zustand(b, sizeof b, save.stageOwned & (1 << stCur), stCur == save.stage, STAGES[stCur].price);
  text(b, 240, 246, MITTEL, HELL, MITTIG);
  snprintf(b, sizeof b, "Best %u m     Gravity %.1f     Grip %d%%", save.best[stCur], STAGES[stCur].g, (int)(STAGES[stCur].grip * 100 + 0.5f));
  text(b, 240, 270, KLEIN, HELL, MITTIG);
  text("Left / right: browse     Press long: back", 240, 296, KLEIN, GRAU, MITTIG);
}
static void drawTuneScreen() {
  char b[48];
  snprintf(b, sizeof b, "Tuning: %s", VEH[save.veh].name);
  kopfzeile(b);
  for (int i = 0; i < 4; i++) {
    int y = 50 + i * 57; bool an = i == tuneSel;
    uint8_t lv = save.upg[save.veh][i];
    kasten(16, y, 448, 48, 10, an ? AKZENTE[einst.farbe] : FLAECHE2);
    text(UPG_NAME[i], 34, y + 16, GROSS, an ? HELL : GRAU);
    for (int k = 0; k < UPG_MAX[i]; k++) kasten(190 + k * 28, y + 14, 20, 20, 4, k < lv ? HELL : mische(FLAECHE2, 0x000000U, 0.35f));
    if (lv >= UPG_MAX[i]) snprintf(b, sizeof b, "Max"); else snprintf(b, sizeof b, "%u", UPG_COST[i][lv]);
    text(b, 448, y + 18, MITTEL, an ? HELL : GRAU, RECHTSB);
  }
  text("Press: buy     Press long: back", 240, 294, KLEIN, GRAU, MITTIG);
}
static void fenster_(int h) {
  kasten(80, 56, 320, h, 18, AKZENTE[einst.farbe]);
  kasten(83, 59, 314, h - 6, 16, HINTERGRUND);
}
static void drawCrash() {
  char b[40];
  fenster_(236);
  text(crashReason == 1 ? "Out of fuel!" : "Crashed!", 240, 78, GROSS, HELL, MITTIG);
  snprintf(b, sizeof b, "%d m", (int)dist); text(b, 240, 108, RIESIG, HELL, MITTIG);
  if (newBest) text("New record!", 240, 160, MITTEL, AKZENTE[einst.farbe], MITTIG);
  else { snprintf(b, sizeof b, "Best: %u m", save.best[save.stage]); text(b, 240, 160, KLEIN, GRAU, MITTIG); }
  snprintf(b, sizeof b, "+%lu coins", (unsigned long)runCoins); text(b, 240, 188, MITTEL, 0xFFD85AU, MITTIG);
  knopf(98, 226, 136, 46, "Again", crashSel == 0, MITTEL); knopf(246, 226, 136, 46, "Garage", crashSel == 1, MITTEL);
}
static void drawPause() {
  static const char* const pn[3] = {"Resume", "Restart", "Quit"};
  fenster_(220);
  text("Pause", 240, 76, GROSS, HELL, MITTIG);
  for (int i = 0; i < 3; i++) knopf(110, 108 + i * 52, 260, 44, pn[i], i == pauseSel);
}

static void zeichne() {
  if (streifenY == 0) vorbereiten();
  if (state == S_PLAY || state == S_PAUSE || state == S_CRASH || state == S_STAGE) {
    if (state == S_PAUSE || state == S_CRASH) abdunkeln = 0.5f;
    drawBackground(weltSt); drawTerrain(weltSt); drawDecor(weltSt);
    if (state != S_STAGE) { drawParts(); drawItems(); drawCarWorld(); drawHud(); }
    abdunkeln = 0;
  }
  switch (state) {
    case S_MAIN: drawMain(); break;
    case S_VEH: drawVehScreen(); break;
    case S_STAGE: drawStageScreen(); break;
    case S_TUNE: drawTuneScreen(); break;
    case S_PAUSE: drawPause(); break;
    case S_CRASH: drawCrash(); break;
    default: break;
  }
  if (bildZeit < toastUntil) {
    kasten(110, 140, 260, 44, 12, HELL);
    text(toastTxt, 240, 155, MITTEL, DUNKEL, MITTIG);
  }
}

// ======================= ABLAUF =======================
// Liefert false, wenn das Spiel verlassen wird
static bool updateMenus(Aktion a) {
  int d = (a == LINKS || a == HOCH) ? -1 : (a == RECHTS || a == RUNTER) ? 1 : 0;
  bool back = a == ZURUECK, sel = a == BESTAETIGEN;
  switch (state) {
    case S_MAIN:
      if (d) mainSel = constrain(mainSel + d, 0, 3);
      if (back) return false;
      if (sel) {
        if (mainSel == 0) startRun();
        else if (mainSel == 1) { vehCur = save.veh; state = S_VEH; }
        else if (mainSel == 2) { stCur = save.stage; state = S_STAGE; }
        else { tuneSel = 0; state = S_TUNE; }
      }
      break;
    case S_VEH:
      if (d) vehCur = (vehCur + NV + d) % NV;
      if (back) state = S_MAIN;
      if (sel) {
        if (save.vehOwned & (1 << vehCur)) { save.veh = vehCur; saveNow(); }
        else if (save.coins >= VEH[vehCur].price) {
          save.coins -= VEH[vehCur].price; save.vehOwned |= (1 << vehCur); save.veh = vehCur; saveNow(); toast("Bought!");
        } else toast("Not enough coins");
      }
      break;
    case S_STAGE:
      if (d) stCur = (stCur + NS + d) % NS;
      if (back) state = S_MAIN;
      if (sel) {
        if (save.stageOwned & (1 << stCur)) { save.stage = stCur; saveNow(); }
        else if (save.coins >= STAGES[stCur].price) {
          save.coins -= STAGES[stCur].price; save.stageOwned |= (1 << stCur); save.stage = stCur; saveNow(); toast("Bought!");
        } else toast("Not enough coins");
      }
      break;
    case S_TUNE:
      if (d) tuneSel = constrain(tuneSel + d, 0, 3);
      if (back) state = S_MAIN;
      if (sel) {
        uint8_t& lv = save.upg[save.veh][tuneSel];
        if (lv >= UPG_MAX[tuneSel]) toast("Already maxed out");
        else {
          uint16_t cost = UPG_COST[tuneSel][lv];
          if (save.coins >= cost) { save.coins -= cost; lv++; saveNow(); toast("Upgraded!"); } else toast("Not enough coins");
        }
      }
      break;
    case S_PAUSE:
      if (d) pauseSel = constrain(pauseSel + d, 0, 2);
      if (back || (sel && pauseSel == 0)) { state = S_PLAY; resetTiming(); }
      else if (sel && pauseSel == 1) startRun();
      else if (sel && pauseSel == 2) { saveNow(); state = S_MAIN; }
      break;
    case S_CRASH:
      if (d) crashSel = d > 0;
      if (back) state = S_MAIN;
      if (sel) { if (crashSel == 0) startRun(); else state = S_MAIN; }
      break;
    default: break;
  }
  return true;
}

static void updatePlay(Aktion a) {
  const Vehicle& V = VEH[save.veh];
  if (a == ZURUECK && !crashed) { pauseSel = 0; saveNow(); state = S_PAUSE; return; }
  bool gas = spielX > 0.35f, brake = spielX < -0.35f;

  uint32_t nu = micros();
  float dtf = (nu - lastUs) * 1e-6f; lastUs = nu;
  if (dtf > 0.08f) dtf = 0.08f;
  accT += dtf;
  while (accT >= PHYS_DT) { physicsStep(PHYS_DT, gas, brake); accT -= PHYS_DT; }
  renderAlpha = accT / PHYS_DT;

  if (!crashed) collectItems();
  spawnItems();
  if (popT > 0) popT -= dtf;
  shakeAmp *= fmaxf(0.0f, 1.0f - 9.0f * dtf);

  const uint8_t st = save.stage;
  for (int i = 0; i < 2; i++) {
    Wheel& W = car.wh[i];
    if (!W.contact) continue;
    float sp = fabsf(W.vt);
    int n = 0;
    if (W.slip || (brake && sp > 2.5f)) n = 2;
    else if (sp > 5.0f && (int)(rnd() % 100) < 20 + (int)sp) n = 1;
    uint8_t type = (st == 2) ? 1 : (st == 7 ? 3 : 0);
    for (int k = 0; k < n; k++)
      emit(W.cx, W.cy + 0.1f, -W.vt * 0.25f + frand() * 1.2f, 0.8f + fabsf(frand()) * 1.8f, 0.55f, type);
  }
  if (V.ey > -50.0f && gas && fuel > 0.0f && !crashed && (rnd() % 100) < 45) {
    float c = cosf(car.th), s = sinf(car.th);
    emit(car.x + V.ex * c - V.ey * s, car.y + V.ex * s + V.ey * c, -car.vx * 0.15f - 0.6f, 0.8f + fabsf(frand()), 0.9f, 2);
  }
  if (st == 7 && (rnd() % 100) < 25) {
    float ex = car.x - 6.0f + (float)(rnd() % 120) * 0.1f;
    emit(ex, terrainH(7, ex) + 0.2f, frand() * 0.5f, 1.5f + fabsf(frand()) * 2.0f, 1.3f, 4);
  }
  updateParts(dtf);

  float ix, iy, ith; carPose(ix, iy, ith);
  float tx = ix + 3.0f + constrain(car.vx * 0.12f, -1.0f, 3.0f);
  camX += (tx - camX) * fminf(1.0f, dtf * 6.0f);
  float ty = iy + STAGES[st].camBias;
  camY += (ty - camY) * fminf(1.0f, dtf * 3.5f);
  if (ty - camY > 2.0f) camY = ty - 2.0f;
  if (ty - camY < -1.6f) camY = ty + 1.6f;

  if (crashed && crashT > 1.0f) endRun();
}

static void starten() {
  spiel = nullptr;
  prefs.begin("huegel", false);
  loadSave();
  rngState = esp_random() | 1u;
  setupCar();
  state = S_MAIN; mainSel = 0; toastUntil = 0;
  szene = zeichne;
  allesNeuSenden();
  bool weiter = true;
  while (weiter) {
    if (state == S_PLAY) updatePlay(spielEingabe());
    else { renderAlpha = 1.0f; weiter = updateMenus(eingabe()); }
    bild();
    if (saveDirty && millis() - lastSaveMs > SAVE_INTERVAL_MS) saveNow();
    delay(1);
  }
  saveNow();
  prefs.end();
}
}  // namespace huegel
#pragma GCC pop_options

static void huegelStarten() { huegel::starten(); }
