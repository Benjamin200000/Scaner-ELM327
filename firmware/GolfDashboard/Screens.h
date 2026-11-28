#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "DashboardState.h"

// Pantallas de la OLED configurables desde la pagina. Cada pantalla tiene un
// diseno y hasta 4 datos en orden de prioridad (el primero es el principal y
// el que mas seguido se consulta).
enum ScreenLayout : uint8_t { LAYOUT_OFF = 0, LAYOUT_ONE = 1, LAYOUT_TWO = 2, LAYOUT_FOUR = 3, LAYOUT_GAUGE = 4, LAYOUT_COUNT };
constexpr uint8_t SCREEN_COUNT = 3;
constexpr uint8_t SLOT_NONE = 0xFF;

struct ScreenConfig {
  uint8_t layout = LAYOUT_OFF;
  uint8_t slot[4] = {SLOT_NONE, SLOT_NONE, SLOT_NONE, SLOT_NONE};
};

// Cuantos datos usa cada diseno. El tacometro siempre muestra RPM con la
// aguja; su primer lugar es un dato chico adicional.
inline uint8_t layoutSlots(uint8_t layout) {
  switch (layout) {
    case LAYOUT_ONE: return 1;
    case LAYOUT_TWO: return 2;
    case LAYOUT_FOUR: return 4;
    case LAYOUT_GAUGE: return 1;
    default: return 0;
  }
}

inline void defaultScreens(ScreenConfig s[SCREEN_COUNT]) {
  s[0].layout = LAYOUT_FOUR;  uint8_t a[4] = {RPM, SPEED, COOLANT, BATTERY};
  s[1].layout = LAYOUT_FOUR;  uint8_t b[4] = {STFT, LTFT, O2S1, ADVANCE};
  s[2].layout = LAYOUT_GAUGE; uint8_t c[4] = {SPEED, SLOT_NONE, SLOT_NONE, SLOT_NONE};
  for (int i = 0; i < 4; ++i) { s[0].slot[i] = a[i]; s[1].slot[i] = b[i]; s[2].slot[i] = c[i]; }
}

// Datos que hay que consultar para una pantalla, sin repetir, en orden.
inline uint8_t screenFields(const ScreenConfig& s, uint8_t out[5]) {
  uint8_t n = 0;
  auto add = [&](uint8_t id) {
    if (id >= FIELD_COUNT) return;
    for (uint8_t i = 0; i < n; ++i) if (out[i] == id) return;
    out[n++] = id;
  };
  if (s.layout == LAYOUT_GAUGE) add(RPM);
  for (uint8_t i = 0; i < layoutSlots(s.layout); ++i) add(s.slot[i]);
  // El caudal calculado usa RPM y temperatura de admision: se consultan tambien.
  for (uint8_t i = 0; i < n; ++i) if (out[i] == MAF_CALC) { add(RPM); add(IAT); break; }
  return n;
}

// Texto "l,a,b,c,d;l,a,b,c,d;l,a,b,c,d" (255 = vacio). Rechaza todo si algo no cuadra.
inline bool parseScreens(const char* text, ScreenConfig out[SCREEN_COUNT]) {
  ScreenConfig tmp[SCREEN_COUNT];
  const char* p = text;
  for (uint8_t s = 0; s < SCREEN_COUNT; ++s) {
    long v[5];
    for (int k = 0; k < 5; ++k) {
      char* end = nullptr;
      v[k] = strtol(p, &end, 10);
      if (end == p) return false;
      p = end;
      const char sep = k < 4 ? ',' : (s + 1 < SCREEN_COUNT ? ';' : '\0');
      if (*p != sep) return false;
      if (*p) ++p;
    }
    if (v[0] < 0 || v[0] >= LAYOUT_COUNT) return false;
    tmp[s].layout = uint8_t(v[0]);
    for (int k = 0; k < 4; ++k) {
      if (v[k + 1] != SLOT_NONE && (v[k + 1] < 0 || v[k + 1] >= FIELD_COUNT)) return false;
      tmp[s].slot[k] = uint8_t(v[k + 1]);
    }
  }
  bool any = false;
  for (uint8_t s = 0; s < SCREEN_COUNT; ++s) any |= tmp[s].layout != LAYOUT_OFF;
  if (!any) return false;  // al menos una pantalla encendida
  for (uint8_t s = 0; s < SCREEN_COUNT; ++s) out[s] = tmp[s];
  return true;
}

inline void formatScreens(const ScreenConfig s[SCREEN_COUNT], char* out, size_t size) {
  size_t used = 0;
  out[0] = 0;
  for (uint8_t i = 0; i < SCREEN_COUNT && used < size; ++i)
    used += snprintf(out + used, size - used, "%s%u,%u,%u,%u,%u", i ? ";" : "", s[i].layout,
                     s[i].slot[0], s[i].slot[1], s[i].slot[2], s[i].slot[3]);
}

// Siguiente pantalla encendida (boton BOOT corto).
inline uint8_t nextScreen(const ScreenConfig s[SCREEN_COUNT], uint8_t current) {
  for (uint8_t n = 1; n <= SCREEN_COUNT; ++n) {
    const uint8_t i = uint8_t((current + n) % SCREEN_COUNT);
    if (s[i].layout != LAYOUT_OFF) return i;
  }
  return current;
}
