// Anschlüsse und feste Werte. Stimmt ein Pin nicht, nur hier ändern.
#pragma once
#include <stdint.h>

#define VERSION "2.0"

// Display 4.0" ST7796S, 480x320
constexpr int PIN_TFT_SCK  = 41;   // weiß
constexpr int PIN_TFT_MOSI = 42;   // schwarz
constexpr int PIN_TFT_MISO = 2;    // violett
constexpr int PIN_TFT_DC   = 45;   // braun
constexpr int PIN_TFT_CS   = 46;   // orange
constexpr int PIN_TFT_RST  = 1;    // rot (Akku-Version: 40)
constexpr uint32_t TFT_TAKT = 40000000;   // bei Bildstörungen auf 20000000 senken
constexpr bool TFT_FARBEN_INVERTIEREN = false;  // true, falls das Bild wie ein Negativ aussieht
constexpr bool TFT_ROT_BLAU_TAUSCHEN  = false;  // true, falls Rot und Blau vertauscht sind

// Joystick
constexpr int PIN_JOY_X  = 3;      // blau
constexpr int PIN_JOY_Y  = 4;      // violett
constexpr int PIN_JOY_SW = 5;      // grau
constexpr int PIN_VE     = 36;     // LOW schaltet Ve (3,3 V) für den Joystick ein
