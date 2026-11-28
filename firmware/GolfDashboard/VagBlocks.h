#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

// Bloques de medicion VAG (KWP2000, servicio 21): cada bloque trae hasta 4
// valores, cada uno como formula + dos bytes (A, B). Formulas tomadas de
// gmenounos/kw1281test (licencia MIT), las mismas que usa VCDS para KW1281.
// Solo lectura: no hay escrituras ni adaptaciones.
struct VagValue {
  uint8_t code = 0, a = 0, b = 0;
  bool numeric = false;
  float value = 0;
  char unit[8] = "";
  char text[28] = "";
};

inline VagValue vagDecode(uint8_t code, uint8_t a, uint8_t b) {
  VagValue v;
  v.code = code; v.a = a; v.b = b;
  auto num = [&](double x, const char* unit, int decimals) {
    v.numeric = true;
    v.value = float(x);
    snprintf(v.unit, sizeof(v.unit), "%s", unit);
    snprintf(v.text, sizeof(v.text), "%.*f%s%s", decimals, x, unit[0] ? " " : "", unit);
    return v;
  };
  auto txt = [&](const char* t) { snprintf(v.text, sizeof(v.text), "%s", t); return v; };
  auto ch = [](uint8_t c) { return c >= 32 && c <= 126 ? char(c) : '.'; };
  char t[28];
  switch (code) {
    case 0: return txt("-");
    case 4: snprintf(t, sizeof(t), "%.1f grados %s", fabs(b - 127) * 0.01 * a, b > 127 ? "despues PMS" : "antes PMS"); return txt(t);
    case 10: return txt(b == 0 ? "Frio" : "Caliente");
    case 16: {
      char* p = t;
      for (int i = 7; i >= 0; --i) *p++ = char('0' + ((a >> i) & 1));
      *p++ = ' ';
      for (int i = 7; i >= 0; --i) *p++ = char('0' + ((b >> i) & 1));
      *p = 0;
      return txt(t);
    }
    case 17: snprintf(t, sizeof(t), "\"%c%c\"", ch(a), ch(b)); return txt(t);
    case 27: snprintf(t, sizeof(t), "%.1f grados %s", fabs(b - 128) * 0.01 * a, b < 128 ? "despues PMS" : "antes PMS"); return txt(t);
    case 29: return txt(b < a ? "Mapa 1" : "Mapa 2");
    case 44: snprintf(t, sizeof(t), "%02u:%02u", a, b); return txt(t);
    case 63: snprintf(t, sizeof(t), "\"%c%c\"?", ch(a), ch(b)); return txt(t);
    case 1: return num(0.2f * a * b, "rpm", 0);
    case 2: return num(a * 0.002f * b, "%", 1);
    case 3: return num(0.002f * a * b, "°", 1);
    case 5: return num(a * (b - 100) * 0.1f, "°C", 1);
    case 6: return num(0.001f * a * b, "V", 2);
    case 7: return num(0.01f * a * b, "km/h", 0);
    case 8: return num(0.1f * a * b, "", 1);
    case 9: return num((b - 127) * 0.02f * a, "°", 1);
    case 11: return num(0.0001f * a * (b - 128) + 1, "", 1);
    case 12: return num(0.001f * a * b, "Ω", 1);
    case 13: return num((b - 127) * 0.001f * a, "mm", 1);
    case 14: return num(0.005f * a * b, "bar", 2);
    case 15: return num(0.01f * a * b, "ms", 1);
    case 18: return num(0.04f * a * b, "mbar", 0);
    case 19: return num(a * b * 0.01f, "l", 1);
    case 20: return num(a * (b - 128) / 128.0f, "%", 1);
    case 21: return num(0.001f * a * b, "V", 2);
    case 22: return num(0.001f * a * b, "ms", 2);
    case 23: return num(b / 256.0f * a, "%", 1);
    case 24: return num(0.001f * a * b, "A", 2);
    case 25: return num(b * 1.421f + a / 182.0f, "g/s", 2);
    case 26: return num(b - a, "°C", 0);
    case 28: return num(b - a, "", 0);
    case 30: return num(b / 12.0f * a, "° k/w", 1);
    case 31: return num(b / 2560.0f * a, "", 1);
    case 32: return num(b > 128 ? b - 256 : b, "", 0);
    case 33: return num(a == 0 ? 100 * b : 100.0f * b / a, "%", 1);
    case 34: return num((b - 128) * 0.01f * a, "kW", 2);
    case 35: return num(0.01f * a * b, "l/h", 2);
    case 36: return num(a * 2560 + b * 10, "km", 0);
    case 38: return num((b - 128) * 0.001f * a, "° k/w", 1);
    case 39: return num(b / 256.0f * a, "mg/h", 0);
    case 40: return num(b * 0.1f + 25.5f * a - 400, "A", 1);
    case 41: return num(b + a * 255, "Ah", 0);
    case 42: return num(b * 0.1f + 25.5f * a - 400, "kW", 1);
    case 43: return num(b * 0.1f + 25.5f * a, "V", 1);
    case 45: return num(0.1f * a * b / 100, "", 1);
    case 46: return num((a * b - 3200) * 0.0027f, "° k/w", 1);
    case 47: return num((b - 128) * a, "ms", 0);
    case 48: return num(b + a * 255, "", 0);
    case 49: return num(b / 4.0f * a * 0.1f, "mg/h", 1);
    case 50: return num(a == 0 ? (b - 128) / 0.01f : (b - 128) / (0.01f * a), "mbar", 0);
    case 51: return num((b - 128) / 255.0f * a, "mg/h", 1);
    case 52: return num(b * 0.02f * a - a, "Nm", 1);
    case 53: return num((b - 128) * 1.4222f + 0.006f * a, "g/s", 2);
    case 54: return num(a * 256 + b, "", 0);
    case 55: return num(a * b / 200.0f, "s", 2);
    case 56: return num(a * 256 + b, "WSC", 0);
    case 57: return num(a * 256 + b + 65536, "WSC", 0);
    case 58: return num(b > 128 ? 1.0225f * (256 - b) : 1.0225f * b, "/s", 1);
    case 59: return num((a * 256 + b) / 32768.0f, "", 1);
    case 60: return num((a * 256 + b) * 0.01f, "s", 2);
    case 61: return num(a == 0 ? b - 128 : (b - 128) / (double)a, "", 1);
    case 62: return num(0.256f * a * b, "S", 0);
    case 64: return num(a + b, "Ω", 0);
    case 65: return num(0.01f * a * (b - 127), "mm", 1);
    case 66: return num(a * b / 511.12f, "V", 2);
    case 67: return num(640 * a + b * 2.5f, "°", 1);
    case 68: return num((256 * a + b) / 7.365f, "°/s", 1);
    case 69: return num((256 * a + b) * 0.3254f, "bar", 2);
    case 70: return num((256 * a + b) * 0.192f, "m/s²", 1);
    default: snprintf(t, sizeof(t), "formula %u A=%u B=%u", code, a, b); return txt(t);
  }
}

// Lee la respuesta del ELM327 a "21 XX". Junta los bytes de las lineas
// hexadecimales (ignora "SEARCHING", "BUS INIT: ...OK" y similares), busca
// 61 XX y toma los grupos de 3 bytes. Devuelve cuantos valores leyo, -1 si la
// ECU respondio con un rechazo (7F 21 NN, codigo en *negative) o 0 si no hubo
// respuesta valida.
inline int vagParseBlock(const char* response, uint8_t block, VagValue out[4], uint8_t* negative = nullptr) {
  uint8_t bytes[128];
  size_t n = 0;
  const char* p = response;
  while (*p) {
    char hex[200];
    size_t h = 0;
    bool valid = true;
    while (*p && *p != '\r' && *p != '\n' && *p != '>') {
      const char c = *p++;
      if (isspace(static_cast<unsigned char>(c))) continue;
      if (!isxdigit(static_cast<unsigned char>(c)) || h + 1 >= sizeof(hex)) valid = false;
      else hex[h++] = c;
    }
    if (*p) ++p;
    if (!valid || h < 2 || h % 2) continue;
    for (size_t i = 0; i + 1 < h && n < sizeof(bytes); i += 2) {
      char pair[3] = {hex[i], hex[i + 1], 0};
      bytes[n++] = uint8_t(strtoul(pair, nullptr, 16));
    }
  }
  for (size_t i = 0; i + 2 < n; ++i)
    if (bytes[i] == 0x7F && bytes[i + 1] == 0x21) { if (negative) *negative = bytes[i + 2]; return -1; }
  for (size_t i = 0; i + 1 < n; ++i) {
    if (bytes[i] != 0x61 || bytes[i + 1] != block) continue;
    int count = 0;
    for (size_t k = i + 2; k + 2 < n && count < 4; k += 3) out[count++] = vagDecode(bytes[k], bytes[k + 1], bytes[k + 2]);
    return count;
  }
  return 0;
}
