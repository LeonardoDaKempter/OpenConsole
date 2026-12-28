// Alle Symbole, aus einfachen Formen gezeichnet. x, y ist die Mitte.
#pragma once
#include "anzeige.h"

enum Symbol { S_WURM, S_STEINE, S_KURIER, S_KATZE, S_AUTO, S_FROSCH };

static void rechteckRoh(int x, int y, int w, int h, Farbe c) {
  if (imStreifen(y, h)) streifen.fillRect(x, y - streifenY, w, h, f(c));
}

// Kleine Konsole; sx, sy kippen den Stick (-1 bis 1)
static void symbolKonsole(int x, int y, Farbe c, Farbe innen, float sx = 0, float sy = 0) {
  kasten(x - 60, y - 30, 120, 52, 16, c);
  kasten(x - 60, y - 10, 34, 44, 14, c);
  kasten(x + 26, y - 10, 34, 44, 14, c);
  kasten(x - 24, y - 20, 48, 32, 4, innen);
  kreis(x - 42, y - 4, 11, innen);
  kreis(x - 42 + (int)(sx * 4), y - 4 + (int)(sy * 4), 7, c);
  kreis(x + 42, y - 4, 5, innen);
}

static void symbolZahnrad(int x, int y, Farbe c, Farbe innen) {
  for (int i = 0; i < 8; i++) {
    float w = i * PI / 4;
    kreis(x + (int)roundf(cosf(w) * 28), y + (int)roundf(sinf(w) * 28), 8, c);
  }
  kreis(x, y, 27, c);
  kreis(x, y, 11, innen);
}

static void symbolSpiel(Symbol s, int x, int y, Farbe c, Farbe akzent) {
  switch (s) {
    case S_WURM:
      for (int i = 0; i < 5; i++) kreis(x - 32 + i * 9, y + 8 + (i & 1 ? 5 : -3) + (i == 4 ? -4 : 0), 6 + i / 2, c);
      dreieck(x + 6, y - 6, x + 12, y - 8, x + 2, y - 21, akzent);
      dreieck(x + 13, y - 8, x + 19, y - 7, x + 11, y - 22, akzent);
      kreis(x + 13, y - 1, 11, c);
      kasten(x + 14, y - 3, 19, 12, 6, c);
      kreis(x + 16, y - 4, 3, akzent);
      break;
    case S_STEINE: {
      const int8_t p[][3] = {{-2, 1, 0}, {-1, 1, 0}, {0, 1, 0}, {-2, 0, 0}, {1, 1, 0}, {0, -1, 1}, {1, -1, 1}, {2, -1, 1}, {1, 0, 1}};
      for (auto& q : p) kasten(x + q[0] * 14 - 7, y + q[1] * 14 - 7, 13, 13, 2, q[2] ? akzent : c);
      break;
    }
    case S_KURIER:
      kasten(x - 28, y - 16, 36, 25, 4, c);
      kasten(x + 5, y - 8, 21, 17, 5, c);
      rechteckRoh(x + 13, y - 5, 8, 7, akzent);
      rechteckRoh(x - 18, y - 10, 12, 11, akzent);
      kreis(x - 16, y + 11, 7, c);
      kreis(x + 14, y + 11, 7, c);
      kreis(x - 16, y + 11, 3, akzent);
      kreis(x + 14, y + 11, 3, akzent);
      break;
    case S_KATZE:
      kasten(x - 18, y - 6, 32, 15, 7, c);
      for (int i = 0; i < 4; i++) rechteckRoh(x - 14 + i * 8, y + 7, 4, 9, c);
      for (int i = 0; i < 3; i++) kreis(x - 20 - i * 4, y - 5 - i * 5, 3, c);
      dreieck(x + 7, y - 11, x + 9, y - 22, x + 15, y - 14, c);
      dreieck(x + 17, y - 14, x + 23, y - 22, x + 25, y - 11, c);
      kreis(x + 16, y - 7, 9, c);
      kreis(x + 19, y - 8, 2, akzent);
      rechteckRoh(x - 34, y + 17, 68, 4, akzent);
      break;
    case S_AUTO:
      dreieck(x - 36, y + 22, x + 36, y + 22, x + 36, y + 8, akzent);
      kasten(x - 26, y - 6, 52, 13, 4, c);
      dreieck(x - 12, y - 6, x + 12, y - 6, x + 2, y - 19, c);
      dreieck(x - 12, y - 6, x - 6, y - 19, x + 2, y - 19, c);
      kreis(x - 15, y + 9, 8, c);
      kreis(x + 16, y + 7, 8, c);
      kreis(x - 15, y + 9, 3, akzent);
      kreis(x + 16, y + 7, 3, akzent);
      break;
    case S_FROSCH:
      kasten(x - 15, y - 14, 30, 20, 9, c);
      kreis(x - 8, y - 15, 6, c);
      kreis(x + 8, y - 15, 6, c);
      kreis(x - 7, y - 15, 2, akzent);
      kreis(x + 9, y - 15, 2, akzent);
      kasten(x - 30, y + 12, 60, 9, 4, akzent);
      break;
  }
}
