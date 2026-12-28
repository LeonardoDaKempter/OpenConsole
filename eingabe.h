// Einstellungen und Joystick.
// Zum Testen geht auch der serielle Monitor: w a s d = Richtung, e = OK, q = zurück, p = Bildschirmfoto.
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "anzeige.h"

struct Einstellungen {
  uint8_t farbe = 0;
  bool gedreht = false;
  bool eingerichtet = false;                       // Stick-Richtungen schon gelernt?
  bool achsenTausch = false, xUmkehren = false, yUmkehren = false;
};
static Einstellungen einst;
static Preferences speicher;

static void einstellungenLaden() {
  speicher.begin("konsole", false);
  einst.farbe = speicher.getUChar("farbe", 0) % 4;
  einst.gedreht = speicher.getBool("gedreht", false);
  einst.eingerichtet = speicher.getBool("fertig2", false);
  einst.achsenTausch = speicher.getBool("tausch", false);
  einst.xUmkehren = speicher.getBool("xum", false);
  einst.yUmkehren = speicher.getBool("yum", false);
}
static void einstellungenSpeichern() {
  speicher.putUChar("farbe", einst.farbe);
  speicher.putBool("gedreht", einst.gedreht);
  speicher.putBool("fertig2", einst.eingerichtet);
  speicher.putBool("tausch", einst.achsenTausch);
  speicher.putBool("xum", einst.xUmkehren);
  speicher.putBool("yum", einst.yUmkehren);
}

enum Seite { MENUE, SPIELE_SEITE, EINSTELLUNGEN, INFO };
enum Aktion { NICHTS, HOCH, RUNTER, LINKS, RECHTS, BESTAETIGEN, ZURUECK, UEBERSPRINGEN };

static int mitteX = 2048, mitteY = 2048;
static bool stickGefunden = false;
static bool stickAn5V = false;    // Ruhelage zu hoch: Plus-Kabel steckt an 5V statt an Ve

static void stickStart() {
  pinMode(PIN_VE, OUTPUT);
  digitalWrite(PIN_VE, LOW);
  pinMode(PIN_JOY_SW, INPUT_PULLUP);
}

// Ruhelage messen. Der Stick darf dabei nicht berührt werden.
static void stickEinmessen() {
  long x = 0, y = 0;
  for (int i = 0; i < 64; i++) { x += analogRead(PIN_JOY_X); y += analogRead(PIN_JOY_Y); delay(1); }
  mitteX = x / 64;
  mitteY = y / 64;
  stickGefunden = mitteX > 800 && mitteX < 3700 && mitteY > 800 && mitteY < 3700;
  stickAn5V = stickGefunden && (mitteX + mitteY) / 2 > 2600;
  if (!stickGefunden) mitteX = mitteY = 2048;
}

// Beide Seiten bekommen denselben Maßstab, damit der Stick überall gleich schnell reagiert,
// auch wenn die Ruhelage nicht in der Mitte des Messbereichs liegt.
static float normiert(int wert, int mitte) {
  return (wert - mitte) / (min(mitte, 4095 - mitte) * 0.85f);
}
static void stickRoh(float& a, float& b) {
  a = stickGefunden ? normiert(analogRead(PIN_JOY_X), mitteX) : 0;
  b = stickGefunden ? normiert(analogRead(PIN_JOY_Y), mitteY) : 0;
}
// Ungebremste Werte, können über 1 liegen: stickRoh. Fertige Werte: stickLesen.
// x: -1 links bis 1 rechts, y: -1 oben bis 1 unten
static void stickLesen(float& x, float& y) {
  float a, b;
  stickRoh(a, b);
  x = einst.achsenTausch ? b : a;
  y = einst.achsenTausch ? a : b;
  if (einst.xUmkehren) x = -x;
  if (einst.yUmkehren) y = -y;
  x = constrain(x, -1.0f, 1.0f);
  y = constrain(y, -1.0f, 1.0f);
}

static Aktion tastaturLesen() {
  while (Serial.available()) {
    switch (Serial.read()) {
      case 'w': return HOCH;
      case 's': return RUNTER;
      case 'a': return LINKS;
      case 'd': return RECHTS;
      case 'e': return BESTAETIGEN;
      case 'q': return ZURUECK;
      case 'x': return UEBERSPRINGEN;
      case 'p': bildschirmfoto(); break;
    }
  }
  return NICHTS;
}

// Kurz drücken = OK (beim Loslassen), 0,6 s halten = zurück.
static Aktion knopfLesen() {
  static bool roh = false, stabil = false, gehalten = false;
  static uint32_t wechsel = 0, seit = 0;
  uint32_t jetzt = millis();
  bool r = digitalRead(PIN_JOY_SW) == LOW;
  if (r != roh) { roh = r; wechsel = jetzt; }
  if (roh != stabil && jetzt - wechsel > 25) {
    stabil = roh;
    if (stabil) { seit = jetzt; gehalten = false; }
    else if (!gehalten) return BESTAETIGEN;
  }
  if (stabil && !gehalten && jetzt - seit > 600) { gehalten = true; return ZURUECK; }
  return NICHTS;
}

// Richtungen wiederholen sich, solange der Stick gekippt bleibt.
static Aktion richtungLesen() {
  static Aktion letzte = NICHTS;
  static uint32_t naechste = 0;
  float x, y;
  stickLesen(x, y);
  float grenze = letzte == NICHTS ? 0.6f : 0.4f;
  if (stickAn5V) grenze += 0.25f;      // dort ist der nutzbare Weg viel kürzer
  Aktion r = NICHTS;
  if (fabsf(x) > fabsf(y)) { if (fabsf(x) > grenze) r = x > 0 ? RECHTS : LINKS; }
  else if (fabsf(y) > grenze) r = y > 0 ? RUNTER : HOCH;
  uint32_t jetzt = millis();
  if (r != letzte) { letzte = r; naechste = jetzt + 420; return r; }
  if (r != NICHTS && (int32_t)(jetzt - naechste) >= 0) { naechste = jetzt + 170; return r; }
  return NICHTS;
}

static Aktion eingabe() {
  Aktion a = tastaturLesen();
  if (a == NICHTS) a = knopfLesen();
  if (a == NICHTS) a = richtungLesen();
  return a;
}
