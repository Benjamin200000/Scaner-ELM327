#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include "../GolfDashboard/VagBlocks.h"

int main() {
  // Formulas: RPM (1), temperatura (5), tension (6), MAF (25), texto (10, 16, 17).
  VagValue v = vagDecode(1, 200, 47);
  assert(v.numeric && std::fabs(v.value - 1880) < 1e-3 && !strcmp(v.unit, "rpm"));
  v = vagDecode(5, 10, 190);
  assert(std::fabs(v.value - 90) < 1e-3 && !strcmp(v.text, "90.0 °C"));
  v = vagDecode(6, 1, 141);  assert(std::fabs(v.value - 0.141f) < 1e-4);
  v = vagDecode(25, 1, 2);   assert(std::fabs(v.value - (2 * 1.421f + 1 / 182.0f)) < 1e-4 && !strcmp(v.unit, "g/s"));
  v = vagDecode(10, 0, 0);   assert(!v.numeric && !strcmp(v.text, "Frio"));
  v = vagDecode(16, 0x81, 0x0F); assert(!strcmp(v.text, "10000001 00001111"));
  v = vagDecode(17, 'O', 'K');   assert(!strcmp(v.text, "\"OK\""));
  v = vagDecode(200, 1, 2);      assert(!v.numeric && strstr(v.text, "formula 200"));
  // Respuesta del ELM a "21 02": 61 02 + 4 grupos de 3 bytes, con lineas de estado.
  VagValue out[4];
  assert(vagParseBlock("BUS INIT: ...OK\r61 02 01 C8 2F 05 0A BE 06 01 8D 19 01 02\r\r>", 2, out) == 4);
  assert(std::fabs(out[0].value - 1880) < 1e-3 && std::fabs(out[1].value - 90) < 1e-3);
  assert(!strcmp(out[3].unit, "g/s"));
  // Partida en dos lineas.
  assert(vagParseBlock("6102 01C82F 050ABE\r06018D 190102\r>", 2, out) == 4);
  // Bloque con menos de 4 valores.
  assert(vagParseBlock("6103 01C82F\r>", 3, out) == 1);
  // Rechazo de la ECU.
  uint8_t nrc = 0;
  assert(vagParseBlock("7F 21 31\r>", 2, out, &nrc) == -1 && nrc == 0x31);
  // Otro bloque o nada util.
  assert(vagParseBlock("6105 01C82F\r>", 2, out) == 0);
  assert(vagParseBlock("NO DATA\r>", 2, out) == 0);
  assert(vagParseBlock("BUS INIT: ERROR\r>", 2, out) == 0);
  std::cout << "Pruebas correctas: formulas VAG y lectura de bloques de medicion.\n";
}
