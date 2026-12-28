// Gemeinsamer Ablauf aller Spiele: Startseite, Spiel, Pause, Ende, Rekord.
#pragma once
#include "eingabe.h"

struct SpielDef {
  const char* name;
  const char* hilfe1;
  const char* hilfe2;
  const char* schluessel;            // Name des Rekords im Speicher
  void (*neu)();                     // alles auf Anfang
  bool (*schritt)(float dt);         // ein Rechenschritt, false = Spiel vorbei
  void (*zeichne)();
  uint32_t (*punkte)();
};

enum SpielZustand { START, LAEUFT, PAUSE, ENDE };
static const SpielDef* spiel = nullptr;
static SpielZustand spielZustand = START;
static uint32_t rekord = 0;
static bool neuerRekord = false;

// Eingabe während des Spiels
static float spielX = 0, spielY = 0;
static bool spielKnopf = false;

static void rechteck(int x, int y, int w, int h, Farbe c) {
  if (w > 0 && h > 0 && imStreifen(y, h)) streifen.fillRect(x, y - streifenY, w, h, f(c));
}
static void viereck(const float (&p)[4][2], Farbe c) {
  dreieck(p[0][0], p[0][1], p[1][0], p[1][1], p[2][0], p[2][1], c);
  dreieck(p[0][0], p[0][1], p[2][0], p[2][1], p[3][0], p[3][1], c);
}
static float zufall(float von, float bis) { return von + (bis - von) * random(10001) / 10000.0f; }

static Aktion spielEingabe() {
  static float tx = 0, ty = 0;
  static uint32_t tBis = 0, kBis = 0;
  Aktion a = tastaturLesen();
  uint32_t jetzt = millis();
  if (a >= HOCH && a <= RECHTS) {
    tx = a == RECHTS ? 1 : a == LINKS ? -1 : 0;
    ty = a == RUNTER ? 1 : a == HOCH ? -1 : 0;
    tBis = jetzt + 250;
  }
  if (a == BESTAETIGEN) kBis = jetzt + 150;
  if (a == NICHTS) a = knopfLesen();
  stickLesen(spielX, spielY);
  if (fabsf(spielX) < 0.15f) spielX = 0;
  if (fabsf(spielY) < 0.15f) spielY = 0;
  if (jetzt < tBis) { spielX = tx; spielY = ty; }
  spielKnopf = digitalRead(PIN_JOY_SW) == LOW || jetzt < kBis;
  return a;
}

static void zeichneSpiel() {
  abdunkeln = spielZustand == LAEUFT ? 0 : 0.55f;
  spiel->zeichne();
  abdunkeln = 0;
  char z[48];
  if (spielZustand == LAEUFT) return;
  kasten(60, 70, 360, 180, 18, AKZENTE[einst.farbe]);
  kasten(63, 73, 354, 174, 16, HINTERGRUND);
  if (spielZustand == START) {
    text(spiel->name, 240, 92, GROSS, HELL, MITTIG);
    text(spiel->hilfe1, 240, 128, KLEIN, HELL, MITTIG);
    text(spiel->hilfe2, 240, 152, KLEIN, HELL, MITTIG);
    snprintf(z, sizeof z, "Best: %lu", (unsigned long)rekord);
    text(z, 240, 182, MITTEL, AKZENTE[einst.farbe], MITTIG);
    text("Press: start     Press long: back", 240, 216, KLEIN, GRAU, MITTIG);
  } else if (spielZustand == PAUSE) {
    text("Pause", 240, 108, GROSS, HELL, MITTIG);
    text("Press: continue", 240, 156, KLEIN, HELL, MITTIG);
    text("Press long: quit", 240, 186, KLEIN, GRAU, MITTIG);
  } else {
    text(neuerRekord ? "New record!" : "Game over!", 240, 92, GROSS, neuerRekord ? AKZENTE[einst.farbe] : HELL, MITTIG);
    snprintf(z, sizeof z, "%lu points", (unsigned long)spiel->punkte());
    text(z, 240, 130, GROSS, HELL, MITTIG);
    snprintf(z, sizeof z, "Best: %lu", (unsigned long)rekord);
    text(z, 240, 168, KLEIN, GRAU, MITTIG);
    text("Press: again     Press long: back", 240, 216, KLEIN, GRAU, MITTIG);
  }
}

static void punktestand(uint32_t p) {
  char z[24];
  snprintf(z, sizeof z, "%lu", (unsigned long)p);
  text(z, 468, 12, GROSS, HELL, RECHTSB);
}

static void spielLauf(const SpielDef& s) {
  const float SCHRITT = 0.005f;
  spiel = &s;
  spielZustand = START;
  rekord = speicher.getUInt(s.schluessel, 0);
  randomSeed(esp_random());
  s.neu();
  szene = zeichneSpiel;
  allesNeuSenden();
  bild();
  uint32_t zuletzt = micros(), endeZeit = 0;
  float rest = 0;
  while (true) {
    Aktion a = spielEingabe();
    uint32_t jetzt = micros();
    float dt = min((jetzt - zuletzt) / 1e6f, 0.08f);   // nach einem Hänger nicht springen
    zuletzt = jetzt;
    if (spielZustand == LAEUFT) {
      if (a == ZURUECK) { spielZustand = PAUSE; bild(); continue; }
      bool laeuft = true;
      for (rest += dt; rest >= SCHRITT && laeuft; rest -= SCHRITT) laeuft = s.schritt(SCHRITT);
      if (!laeuft) {
        spielZustand = ENDE;
        endeZeit = millis();
        neuerRekord = s.punkte() > rekord;
        if (neuerRekord) { rekord = s.punkte(); speicher.putUInt(s.schluessel, rekord); }
      }
      bild();
      continue;
    }
    if (spielZustand == ENDE && millis() - endeZeit < 500) a = NICHTS;   // kein versehentlicher Neustart
    if (a == ZURUECK) break;
    if (a == BESTAETIGEN) {
      if (spielZustand != PAUSE) s.neu();
      spielZustand = LAEUFT;
      rest = 0;
      bild();
    }
    delay(4);
  }
  spiel = nullptr;
}
