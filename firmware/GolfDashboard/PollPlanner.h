#pragma once
#include "DashboardState.h"
#include "Config.h"

// Planificador de consultas: primero los datos de la pantalla OLED visible, en
// el orden elegido (prioridad); entre dos de ellos, como maximo una consulta de
// los datos marcados en la pagina. Los datos lentos (temperaturas, bateria,
// correccion larga) respetan un intervalo minimo para no quitar tiempo a los
// rapidos. La cadencia real depende de la ECU, el protocolo y el ELM327.
class PollPlanner {
  uint32_t last[FIELD_COUNT] = {};
  bool seen[FIELD_COUNT] = {};
  unsigned screenCursor = 0, extraCursor = 0;
  bool extraTurn = false;

  bool pickExtra(const Dashboard& d, const uint8_t* fields, unsigned count, uint32_t now, FieldId& out) {
    for (unsigned n = 0; n < FIELD_COUNT; ++n) {
      const unsigned id = (extraCursor + n) % FIELD_COUNT;
      if (!(d.extraMask & (uint32_t(1) << id)) || d.fields[id].support != Support::Yes) continue;
      bool onScreen = false;
      for (unsigned k = 0; k < count; ++k) onScreen |= fields[k] == id;
      if (onScreen) continue;
      const uint32_t slow = minInterval(FieldId(id));
      const uint32_t interval = slow > EXTRA_INTERVAL_MS ? slow : EXTRA_INTERVAL_MS;
      if (seen[id] && uint32_t(now - last[id]) < interval) continue;
      extraCursor = id + 1;
      take(FieldId(id), now);
      out = FieldId(id);
      return true;
    }
    return false;
  }
  void take(FieldId id, uint32_t now) { seen[id] = true; last[id] = now; }

 public:
  static uint32_t minInterval(FieldId id) {
    switch (id) {
      case COOLANT: case LTFT: return COOLANT_INTERVAL_MS;
      case OIL: return OIL_INTERVAL_MS;
      case IAT: case BATTERY: case VOLTAGE: return 2000;
      default: return 0;
    }
  }

  // fields: datos de la pantalla visible en orden de prioridad (sin repetir).
  FieldId next(const Dashboard& d, const uint8_t* fields, unsigned count, uint32_t now) {
    FieldId id;
    if (extraTurn) {
      extraTurn = false;
      if (pickExtra(d, fields, count, now, id)) return id;
    }
    for (unsigned n = 0; n < count; ++n) {
      const unsigned k = (screenCursor + n) % count;
      const uint8_t f = fields[k];
      if (f >= FIELD_COUNT || d.fields[f].support != Support::Yes) continue;
      if (seen[f] && uint32_t(now - last[f]) < minInterval(FieldId(f))) continue;
      screenCursor = k + 1;
      extraTurn = true;
      take(FieldId(f), now);
      return FieldId(f);
    }
    if (pickExtra(d, fields, count, now, id)) return id;
    return FIELD_COUNT;
  }
};
