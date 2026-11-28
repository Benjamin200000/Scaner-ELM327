#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include "../GolfDashboard/ObdCodec.h"
#include "../GolfDashboard/PollPlanner.h"
#include "../GolfDashboard/Screens.h"

int main() {
  float v = 0;
  assert(Obd::value("SEARCHING...\r41 0C 1A F8\r>", 0x0C, v) && v == 1726);
  assert(Obd::value("010D\r410D44\r>", 0x0D, v) && v == 68);
  assert(Obd::value("410584\r", 0x05, v) && v == 92);
  assert(Obd::value("415C8C\r", 0x5C, v) && v == 100);
  assert(Obd::value("410500\r", 0x05, v) && v == -40);
  assert(!Obd::value("NO DATA\r>", 0x5C, v));
  assert(!Obd::value("CAN ERROR\r>", 0x0C, v));
  assert(!Obd::value("BUS INIT: ERROR\r>", 0x0C, v));
  assert(!Obd::value("410C1A\r", 0x0C, v));
  assert(!Obd::value("410C1AF8garbage\r", 0x0C, v));
  assert(!Obd::value("410D44\r", 0x0C, v));
  assert(Obd::value("410C1AF8\r410C0000\r", 0x0C, v) && v == 1726);
  // Datos que informa el Golf 2.0 8V (ME7.5) por OBD-II estandar.
  assert(Obd::value("410680\r", 0x06, v) && v == 0);                      // correccion corta 0 %
  assert(Obd::value("41078C\r", 0x07, v) && std::fabs(v - 9.375f) < 1e-4); // correccion larga +9,4 %
  assert(Obd::value("410E90\r", 0x0E, v) && v == 8);                      // avance 8 grados
  assert(Obd::value("41145AFF\r", 0x14, v) && std::fabs(v - 0.45f) < 1e-4); // sonda O2 0,45 V
  assert(Obd::value("41151480\r", 0x15, v) && std::fabs(v - 0.10f) < 1e-4);
  assert(!Obd::value("41145A\r", 0x14, v));                               // falta el byte B
  // Bateria medida por el ELM327 (ATRV).
  assert(Obd::voltage("12.4V\r>", v) && std::fabs(v - 12.4f) < 1e-4);
  assert(Obd::voltage("ATRV\r13.9V\r", v) && std::fabs(v - 13.9f) < 1e-4);
  assert(!Obd::voltage("?\r>", v));
  assert(!Obd::voltage("0.2V\r", v));
  // Caudal de aire calculado: 2,0 L, ralenti 850 rpm, MAP 33 kPa, aire 30 C, 85 %.
  {
    const float maf = Obd::calcMaf(33, 850, 30, 2.0f, 0.85f);
    assert(maf > 4.4f && maf < 4.8f);                 // ~4,6 g/s, tipico de un 2.0 en ralenti
    { const float full = Obd::calcMaf(100, 6000, 25, 2.0f, 0.85f); assert(full > 90 && full < 110); }  // plena carga ~99 g/s
    assert(Obd::calcMaf(0, 850, 30, 2.0f, 0.85f) < 0);       // sin presion: invalido
    assert(Obd::calcMaf(33, 850, 30, 0, 0.85f) < 0);         // sin cilindrada: invalido
  }
  uint32_t bits = 0;
  // Mapa real del Golf del usuario: no informa MAF (10) ni tension ECU (42).
  assert(Obd::bitmap("4100BE3EB811\r", 0x00, bits));
  for (uint8_t pid : {0x04, 0x05, 0x06, 0x07, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x11, 0x14, 0x15}) assert(Obd::supported(bits, 0x00, pid));
  assert(!Obd::supported(bits, 0x00, 0x10));
  assert(Obd::bitmap("410008180001\r", 0x00, bits));
  assert(Obd::supported(bits, 0x00, 0x05));
  assert(Obd::supported(bits, 0x00, 0x0C));
  assert(Obd::supported(bits, 0x00, 0x0D));
  assert(Obd::supported(bits, 0x00, 0x20));
  assert(!Obd::supported(bits, 0x00, 0x00));
  assert(!Obd::supported(bits, 0x00, 0x21));
  // Varias computadoras: se suman los mapas (caja responde primero, motor despues).
  assert(Obd::bitmap("4100 80 00 00 01\r4100 18 18 00 01\r>", 0x00, bits));
  assert(Obd::supported(bits, 0x00, 0x01) && Obd::supported(bits, 0x00, 0x0C) && Obd::supported(bits, 0x00, 0x05));
  assert(Obd::bitmap("NO DATA\r410008180001\r", 0x00, bits) && Obd::supported(bits, 0x00, 0x0D));
  assert(!Obd::bitmap("NO DATA\r>", 0x00, bits));
  // Protocolo detectado por ATDPN.
  assert(Obd::protocolNumber("A6\r>") == 6 && Obd::isCan11(Obd::protocolNumber("A6\r>")));
  assert(Obd::protocolNumber("7\r") == 7 && Obd::isCan29(7));
  assert(Obd::protocolNumber("A3\r") == 3 && !Obd::isCan11(3) && !Obd::isCan29(3));
  assert(Obd::protocolNumber("A\r") == 10);
  assert(Obd::protocolNumber("?\r") == 0);
  // Combustible informado por la ECU.
  assert(Obd::stoichForFuel(1) == 14.7f && Obd::stoichForFuel(4) == 14.5f && Obd::stoichForFuel(9) == 0.0f);
  assert(std::string(Obd::fuelName(4)) == "diesel");
  assert(Obd::bitmap("414000000010\r", 0x40, bits));
  assert(Obd::supported(bits, 0x40, 0x5C));
  assert(!Obd::supported(bits, 0x40, 0x5B));
  assert(!Obd::bitmap("41200000\r", 0x20, bits));
  assert(Obd::value("41103E80\r", 0x10, v) && v == 160.0f);
  assert(Obd::value("41100000\r", 0x10, v) && v == 0.0f);
  assert(Obd::value("4124800003E8\r", 0x24, v) && v == 1.0f);
  assert(Obd::value("4124600003E8\r", 0x24, v) && v == 0.75f);
  assert(Obd::value("4134A0008000\r", 0x34, v) && v == 1.25f);
  assert(!Obd::value("41248000\r", 0x24, v));
  assert(!Obd::value("412400000000\r", 0x24, v));
  assert(!Obd::value("41448000\r", 0x44, v));
  // PID 14 es una sonda de salto: se decodifica como voltaje (campo O2S1, en
  // voltios), nunca como lambda. La lambda solo sale de 24/34 (banda ancha).
  assert(Obd::value("41148080\r", 0x14, v) && std::fabs(v - 0.64f) < 1e-4 && v < 1.1f);
  assert(Obd::value("410F50\r", 0x0F, v) && v == 40);
  assert(Obd::value("410B64\r", 0x0B, v) && v == 1.0f);
  assert(Obd::value("4104FF\r", 0x04, v) && v == 100.0f);
  assert(Obd::value("411100\r", 0x11, v) && v == 0.0f);
  assert(Obd::value("414236B0\r", 0x42, v) && v == 14.0f);
  assert(Obd::bitmap("412010001000\r", 0x20, bits));
  assert(Obd::supported(bits, 0x20, 0x24));
  assert(Obd::supported(bits, 0x20, 0x34));

  // ---- Planificador por pantalla ----
  Dashboard d;
  for (auto& r : d.fields) r.support = Support::Yes;
  {
    // Pantalla con RPM y velocidad: se alternan, y los lentos esperan su turno.
    const uint8_t f[] = {RPM, SPEED, COOLANT};
    PollPlanner p;
    assert(p.next(d, f, 3, 0) == RPM);
    assert(p.next(d, f, 3, 1) == SPEED);
    assert(p.next(d, f, 3, 2) == COOLANT);
    for (unsigned i = 0; i < 20; ++i) { const FieldId id = p.next(d, f, 3, 10 + i); assert(id == RPM || id == SPEED); }
    unsigned coolant = 0;
    for (unsigned i = 0; i < 40; ++i) coolant += p.next(d, f, 3, 2000 + i * 100) == COOLANT;
    assert(coolant >= 2 && coolant <= 4);  // ~cada 1,5 s en 4 s
  }
  {
    // Lo no informado por el auto se salta; si nada se puede, FIELD_COUNT.
    const uint8_t f[] = {MAF, RPM};
    d.fields[MAF].support = Support::No;
    PollPlanner p;
    for (unsigned i = 0; i < 5; ++i) assert(p.next(d, f, 2, i) == RPM);
    d.fields[RPM].support = Support::No;
    assert(p.next(d, f, 2, 100) == FIELD_COUNT);
    d.fields[MAF].support = d.fields[RPM].support = Support::Yes;
  }
  {
    // Datos marcados en la pagina: como maximo uno entre dos de la pantalla.
    const uint8_t f[] = {RPM, SPEED};
    d.extraMask = uint32_t(1) << IAT;
    PollPlanner p;
    assert(p.next(d, f, 2, 0) == RPM);
    assert(p.next(d, f, 2, 1) == IAT);
    assert(p.next(d, f, 2, 2) == SPEED);
    assert(p.next(d, f, 2, 3) == RPM);
    assert(p.next(d, f, 2, 4) == SPEED);  // IAT no toca de nuevo hasta 2 s
    d.extraMask = 0;
  }
  {
    // Desborde de millis(): los intervalos siguen funcionando.
    const uint8_t f[] = {RPM, COOLANT};
    PollPlanner p;
    assert(p.next(d, f, 2, UINT32_MAX - 1) == RPM);
    assert(p.next(d, f, 2, UINT32_MAX) == COOLANT);
    assert(p.next(d, f, 2, 5) == RPM);
    assert(p.next(d, f, 2, 6) == RPM);  // COOLANT aun no
    bool again = false;
    for (unsigned i = 0; i < 30 && !again; ++i) again = p.next(d, f, 2, 100 + i * 100) == COOLANT;
    assert(again);
  }
  // ---- Configuracion de pantallas ----
  {
    ScreenConfig s[SCREEN_COUNT];
    defaultScreens(s);
    char text[96];
    formatScreens(s, text, sizeof(text));
    ScreenConfig back[SCREEN_COUNT];
    assert(parseScreens(text, back));
    for (int i = 0; i < SCREEN_COUNT; ++i) {
      assert(back[i].layout == s[i].layout);
      for (int k = 0; k < 4; ++k) assert(back[i].slot[k] == s[i].slot[k]);
    }
    assert(parseScreens("1,0,255,255,255;0,255,255,255,255;4,1,255,255,255", back));
    assert(back[0].layout == LAYOUT_ONE && back[0].slot[0] == RPM && back[2].layout == LAYOUT_GAUGE);
    assert(!parseScreens("0,0,0,0,0;0,0,0,0,0;0,0,0,0,0", back));      // ninguna encendida
    assert(!parseScreens("9,0,0,0,0;1,0,0,0,0;1,0,0,0,0", back));      // diseno invalido
    assert(!parseScreens("1,99,0,0,0;1,0,0,0,0;1,0,0,0,0", back));     // dato invalido
    assert(!parseScreens("1,0,0,0,0;1,0,0,0,0", back));                // faltan pantallas
    assert(!parseScreens("1,0,0,0,0;1,0,0,0,0;1,0,0,0,0;x", back));    // sobra texto
    // Datos a consultar: el tacometro agrega RPM primero; sin repetir.
    uint8_t f[5];
    ScreenConfig g; g.layout = LAYOUT_GAUGE; g.slot[0] = SPEED;
    assert(screenFields(g, f) == 2 && f[0] == RPM && f[1] == SPEED);
    ScreenConfig q; q.layout = LAYOUT_FOUR; q.slot[0] = RPM; q.slot[1] = RPM; q.slot[2] = SLOT_NONE; q.slot[3] = COOLANT;
    assert(screenFields(q, f) == 2 && f[0] == RPM && f[1] == COOLANT);
    // BOOT corto salta las pantallas apagadas.
    ScreenConfig h[SCREEN_COUNT];
    h[0].layout = LAYOUT_ONE; h[1].layout = LAYOUT_OFF; h[2].layout = LAYOUT_GAUGE;
    assert(nextScreen(h, 0) == 2 && nextScreen(h, 2) == 0);
  }
  std::cout << "Pruebas correctas: OBD, planificador por pantalla, extras y configuracion de pantallas.\n";
}
