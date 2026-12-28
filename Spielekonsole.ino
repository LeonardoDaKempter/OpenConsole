/*
  Spielekonsole REV2: Ladebildschirm, Menü, Spieleseite, Einstellungen

  Bibliothek: LovyanGFX (über den Bibliotheksverwalter installieren)
  Board:      Heltec WiFi LoRa 32 (V4)
  Bedienung:  Stick kippen = auswählen, kurz drücken = OK, lange drücken = zurück
*/
#include "config.h"
#include "anzeige.h"
#include "eingabe.h"
#include "symbole.h"
#include "dachkatze.h"
#include "huegelrennen.h"
#include "blattsprung.h"
#include "lindwurm.h"
#include "steinregen.h"
#include "nachtkurier.h"

Farbe akzent() { return AKZENTE[einst.farbe]; }

// ---------------------------------------------------------------- Spiele
// Neues Spiel: eigene Datei wie dachkatze.h anlegen und die Startfunktion hier statt nullptr eintragen.
struct Spiel { const char* name; Symbol symbol; void (*starten)(); };
const Spiel SPIELE[] = {
  {"Roof Cat", S_KATZE, katzeStarten}, {"Hill Climb", S_AUTO, huegelStarten}, {"Doodle Jump", S_FROSCH, froschStarten},
  {"Snake", S_WURM, wurmStarten},    {"Tetris", S_STEINE, steineStarten}, {"Night Courier", S_KURIER, kurierStarten},
};
const int SPIELE_ANZAHL = sizeof(SPIELE) / sizeof(SPIELE[0]);

// ---------------------------------------------------------------- Zustand
Seite seite = MENUE;
int menueWahl = 0, spielWahl = 0, einstWahl = 0;
float menuePos = 0;          // gleitet zu menueWahl
float fenster = 0;           // 0 = Fenster zu, 1 = ganz offen
bool hinweis = false;        // "Kommt bald" sichtbar
const int EINST_ANZAHL = 6;

const int FENSTER_Y = 28;

// ---------------------------------------------------------------- Zeichnen
void fusszeile(const char* s, int versatz = 0) { text(s, BREITE / 2, 298 + versatz, KLEIN, GRAU, MITTIG); }

void zeichneMenue() {
  if (fenster < 0.5f) {      // sonst schaut der Titel über dem Fenster hervor
    text("OpenConsole V2", 24, 26, GROSS, HELL);
    kasten(24, 52, 44, 4, 2, akzent());
  }
  const char* namen[2] = {"Games", "Settings"};
  for (int i = 0; i < 2; i++) {
    float nah = 1 - min(1.0f, fabsf(menuePos - i));     // 1 = ausgewählt
    int x = 24 + i * 224, y = 84 - (int)(nah * 8);
    Farbe grund = mische(FLAECHE, akzent(), nah), zeichen = mische(GRAU, HELL, nah);
    kasten(x, y + 6, 208, 180, 18, DUNKEL);
    kasten(x, y, 208, 180, 18, grund);
    if (i == 0) symbolKonsole(x + 104, y + 74, zeichen, grund);
    else symbolZahnrad(x + 104, y + 74, zeichen, grund);
    text(namen[i], x + 104, y + 138, GROSS, zeichen, MITTIG);
  }
  fusszeile("Up / down: choose     Press: Enter");
}

void zeichneSpiele(int v) {
  text("Games", 32, FENSTER_Y + 20 + v, GROSS, HELL);
  for (int i = 0; i < SPIELE_ANZAHL; i++) {
    int x = 28 + (i % 3) * 144, y = 80 + (i / 3) * 104 + v;
    bool an = i == spielWahl;
    kasten(x, y, 136, 96, 12, an ? akzent() : FLAECHE2);
    symbolSpiel(SPIELE[i].symbol, x + 68, y + 37, an ? HELL : GRAU, an ? DUNKEL : akzent());
    text(SPIELE[i].name, x + 68, y + 73, MITTEL, an ? HELL : GRAU, MITTIG);
  }
  fusszeile("Press: Start     Press long: back", v);
}

void zeichneEinstellungen(int v) {
  text("Settings", 32, FENSTER_Y + 20 + v, GROSS, HELL);
  const char* namen[EINST_ANZAHL] = {"Color", "Rotate Picture", "Calibrate Stick", "Invert Stick", "Info and Stick Test", "Back"};
  for (int i = 0; i < EINST_ANZAHL; i++) {
    int y = 78 + i * 35 + v;
    bool an = i == einstWahl;
    kasten(28, y, 424, 31, 9, an ? akzent() : FLAECHE2);
    text(namen[i], 44, y + 9, MITTEL, an ? HELL : GRAU);
    if (i == 0)
      for (int k = 0; k < 4; k++) {
        if (k == einst.farbe) kreis(356 + k * 25, y + 15, 10, HELL);
        kreis(356 + k * 25, y + 15, 7, AKZENTE[k]);
      }
    if (i == 1) text(einst.gedreht ? "180 degrees" : "normal", 436, y + 9, KLEIN, an ? HELL : GRAU, RECHTSB);
  }
  fusszeile("Press: change     Press long: back", v);
}

void zeichneInfo(int v) {
  text("Info and Stick Test", 32, FENSTER_Y + 20 + v, GROSS, HELL);
  char z[48];
  text("Software " VERSION, 32, 92 + v, MITTEL, HELL);
  snprintf(z, sizeof z, "Free memory: %u KB", (unsigned)(ESP.getFreeHeap() / 1024));
  text(z, 32, 120 + v, KLEIN, GRAU);
  text(!stickGefunden ? "Stick: not found" : stickAn5V ? "Stick on 5V! Move to Ve" : "Stick: OK", 32, 148 + v, KLEIN, stickAn5V ? HELL : GRAU);
  snprintf(z, sizeof z, "Readings: X %d, Y %d", analogRead(PIN_JOY_X), analogRead(PIN_JOY_Y));
  text(z, 32, 176 + v, KLEIN, GRAU);
  bool gedrueckt = digitalRead(PIN_JOY_SW) == LOW;
  text(gedrueckt ? "Button: pressed" : "Button: released", 32, 204 + v, KLEIN, GRAU);
  float x, y;
  stickLesen(x, y);
  kreis(364, 176 + v, 70, FLAECHE2);
  kreis(364, 176 + v, 3, GRAU);
  kreis(364 + (int)(x * 46), 176 + (int)(y * 46) + v, 20, gedrueckt ? HELL : akzent());
  fusszeile("Press: back", v);
}

void zeichneAlles() {
  abdunkeln = fenster * 0.55f + (hinweis ? 0.2f : 0);
  zeichneMenue();
  abdunkeln = hinweis ? 0.55f : 0;
  if (fenster > 0) {
    int v = (int)((1 - fenster) * (HOEHE - FENSTER_Y));
    kasten(12, FENSTER_Y + v, 456, HOEHE, 20, FLAECHE);
    if (seite == SPIELE_SEITE) zeichneSpiele(v);
    else if (seite == INFO) zeichneInfo(v);
    else zeichneEinstellungen(v);
  }
  abdunkeln = 0;
  if (hinweis) {
    kasten(90, 92, 300, 136, 18, akzent());
    kasten(93, 95, 294, 130, 16, HINTERGRUND);
    text(SPIELE[spielWahl].name, 240, 118, GROSS, HELL, MITTIG);
    text("This game is coming soon.", 240, 154, KLEIN, HELL, MITTIG);
    text("Press: continue", 240, 190, KLEIN, GRAU, MITTIG);
  }
}

// ---------------------------------------------------------------- Ladebildschirm
float ladeStand = 0;
uint32_t ladeBeginn = 0;
const char* ladeText = "";

void zeichneLaden() {
  float w = (millis() - ladeBeginn) / 180.0f;
  symbolKonsole(240, 96, akzent(), HINTERGRUND, cosf(w), sinf(w));
  text("OpenConsole V2", 240, 156, RIESIG, HELL, MITTIG);
  kasten(90, 230, 300, 14, 7, FLAECHE2);
  kasten(90, 230, max(14, (int)(300 * ladeStand)), 14, 7, akzent());
  text(ladeText, 240, 260, KLEIN, GRAU, MITTIG);
}

// Lässt den Balken in etwa 'dauer' Millisekunden bis 'ziel' laufen.
void ladeBis(float ziel, const char* was, uint32_t dauer) {
  float von = ladeStand;
  ladeText = was;
  uint32_t start = millis();
  bild(240, 320);
  while (true) {
    float t = min(1.0f, (millis() - start) / (float)dauer);
    ladeStand = von + (ziel - von) * t;
    bild(40, 160);
    bild(200, 280);
    tastaturLesen();
    if (t >= 1) return;
  }
}

void ladebildschirm() {
  szene = zeichneLaden;
  ladeBeginn = millis();
  bild();
  ladeBis(0.35f, "Loading settings", 700);
  ladeBis(0.45f, "Calibrating stick, please let go", 500);
  stickEinmessen();
  ladeBis(0.7f, "Calibrating stick, please let go", 400);
  ladeBis(1.0f, "Preparing menu", 800);
}

// ---------------------------------------------------------------- Stick einrichten
int einrichtSchritt = 0;     // 0 = nach oben, 1 = nach rechts, 2 = fertig

void zeichneEinrichten() {
  text("Calibrate Stick", 240, 34, GROSS, HELL, MITTIG);
  kreis(240, 146, 62, FLAECHE);
  if (einrichtSchritt == 0) {
    dreieck(240, 100, 210, 146, 270, 146, akzent());
    kasten(229, 144, 22, 42, 4, akzent());
    text("Tilt the stick up", 240, 226, GROSS, HELL, MITTIG);
  } else if (einrichtSchritt == 1) {
    dreieck(286, 146, 240, 116, 240, 176, akzent());
    kasten(200, 135, 42, 22, 4, akzent());
    text("Tilt the stick right", 240, 226, GROSS, HELL, MITTIG);
  } else {
    kreis(240, 146, 30, akzent());
    text("Done", 240, 226, GROSS, HELL, MITTIG);
  }
  if (einrichtSchritt < 2) text("Picture upside down? Press the stick.", 240, 276, KLEIN, GRAU, MITTIG);
}

void bildDrehen() {
  einst.gedreht = !einst.gedreht;
  tft.setRotation(einst.gedreht ? 1 : 3);
  allesNeuSenden();
  einst.xUmkehren = !einst.xUmkehren;      // oben und rechts drehen sich mit
  einst.yUmkehren = !einst.yUmkehren;
  einstellungenSpeichern();
  bild();
}

// Wartet auf einen klaren Ausschlag. Liefert false nach 30 s ohne Bewegung.
bool ausschlag(bool& achseY, bool& positiv) {
  uint32_t start = millis(), seit = 0;
  while (millis() - start < 30000) {
    Aktion t = tastaturLesen();
    if (t == UEBERSPRINGEN) return false;
    if (t == BESTAETIGEN || knopfLesen() == BESTAETIGEN) { bildDrehen(); start = millis(); }
    float a, b;
    stickRoh(a, b);
    bool y = fabsf(b) > fabsf(a);
    float w = y ? b : a, neben = y ? a : b;
    if (fabsf(w) > 0.8f && fabsf(neben) < 0.6f * fabsf(w)) {
      if (!seit || y != achseY || (w > 0) != positiv) { seit = millis(); achseY = y; positiv = w > 0; }
      else if (millis() - seit > 150) return true;
    } else seit = 0;
    delay(5);
  }
  return false;
}
void stickLoslassen() {
  float a = 1, b = 1;
  uint32_t start = millis();
  while ((fabsf(a) > 0.25f || fabsf(b) > 0.25f) && millis() - start < 5000) { stickRoh(a, b); delay(5); }
}

void stickEinrichten() {
  szene = zeichneEinrichten;
  einrichtSchritt = 0;
  bild();
  bool obenY, obenPos, rechtsY, rechtsPos;
  bool ok = ausschlag(obenY, obenPos);
  if (ok) {
    stickLoslassen();
    einrichtSchritt = 1;
    bild();
    bool vorher = einst.gedreht;
    do {
      ok = ausschlag(rechtsY, rechtsPos);
      if (ok) stickLoslassen();
    } while (ok && rechtsY == obenY);     // dieselbe Achse wie "oben" gilt nicht
    if (einst.gedreht != vorher) obenPos = !obenPos;   // Bild wurde zwischendurch gedreht
  }
  if (ok) {
    einst.achsenTausch = !obenY;
    einst.yUmkehren = obenPos;
    einst.xUmkehren = !rechtsPos;
    einst.eingerichtet = true;
    einstellungenSpeichern();
    einrichtSchritt = 2;
    bild();
    delay(700);
  }
  szene = zeichneAlles;
}

// ---------------------------------------------------------------- Ablauf
void fensterBewegen(bool auf) {
  const uint32_t dauer = 260;
  uint32_t start = millis();
  float t;
  do {
    t = min(1.0f, (millis() - start) / (float)dauer);
    float e = 1 - (1 - t) * (1 - t) * (1 - t);    // schnell los, sanft ankommen
    fenster = auf ? e : 1 - e;
    bild();
  } while (t < 1);
}
void oeffnen(Seite s) { seite = s; fensterBewegen(true); }
void schliessen() { fensterBewegen(false); seite = MENUE; }

void menueAktion(Aktion a) {
  if (a == LINKS || a == HOCH) menueWahl = 0;
  if (a == RECHTS || a == RUNTER) menueWahl = 1;
  if (a == BESTAETIGEN) oeffnen(menueWahl == 0 ? SPIELE_SEITE : EINSTELLUNGEN);
}

void spieleAktion(Aktion a) {
  if (hinweis) {
    if (a == BESTAETIGEN || a == ZURUECK) { hinweis = false; bild(); }
    return;
  }
  int alt = spielWahl;
  if (a == LINKS && spielWahl % 3 > 0) spielWahl--;
  if (a == RECHTS && spielWahl % 3 < 2 && spielWahl + 1 < SPIELE_ANZAHL) spielWahl++;
  if (a == HOCH && spielWahl >= 3) spielWahl -= 3;
  if (a == RUNTER && spielWahl + 3 < SPIELE_ANZAHL) spielWahl += 3;
  if (spielWahl != alt) bild(80, 280);
  if (a == ZURUECK) schliessen();
  if (a == BESTAETIGEN) {
    if (SPIELE[spielWahl].starten) {
      SPIELE[spielWahl].starten();
      szene = zeichneAlles;
      allesNeuSenden();
    } else hinweis = true;
    bild();
  }
}

void einstellungenAktion(Aktion a) {
  int alt = einstWahl;
  if (a == HOCH && einstWahl > 0) einstWahl--;
  if (a == RUNTER && einstWahl < EINST_ANZAHL - 1) einstWahl++;
  if (einstWahl != alt) bild(76, 290);
  if (a == ZURUECK) { schliessen(); return; }
  if (einstWahl == 0 && (a == BESTAETIGEN || a == RECHTS || a == LINKS)) {
    einst.farbe = (einst.farbe + (a == LINKS ? 3 : 1)) % 4;
    einstellungenSpeichern();
    bild();
  } else if (a == BESTAETIGEN) {
    if (einstWahl == 1) bildDrehen();
    if (einstWahl == 2) { stickEinrichten(); bild(); }
    if (einstWahl == 3) {          // oben/unten und links/rechts tauschen
      einst.xUmkehren = !einst.xUmkehren;
      einst.yUmkehren = !einst.yUmkehren;
      einstellungenSpeichern();
    }
    if (einstWahl == 4) { seite = INFO; bild(); }
    if (einstWahl == 5) schliessen();
  }
}

void setup() {
  Serial.begin(115200);
  stickStart();
  einstellungenLaden();
  if (!anzeigeStart(einst.gedreht)) Serial.println("Display or memory: start failed");
  ladebildschirm();
  if (!einst.eingerichtet && stickGefunden) stickEinrichten();
  szene = zeichneAlles;
  bild();
}

void loop() {
  Aktion a = eingabe();
  if (a != NICHTS) {
    switch (seite) {
      case MENUE: menueAktion(a); break;
      case SPIELE_SEITE: spieleAktion(a); break;
      case EINSTELLUNGEN: einstellungenAktion(a); break;
      case INFO: if (a == BESTAETIGEN || a == ZURUECK) { seite = EINSTELLUNGEN; bild(); } break;
    }
  }
  if (seite == MENUE && menuePos != menueWahl) {        // Karten weich umschalten
    menuePos += (menueWahl - menuePos) * 0.45f;
    if (fabsf(menuePos - menueWahl) < 0.02f) menuePos = menueWahl;
    bild(76, 272);
  }
  static uint32_t infoZeit = 0;
  if (seite == INFO && millis() - infoZeit > 60) { infoZeit = millis(); bild(80, 260); }
  delay(4);
}
