/* Golf MK4/A4: tablero OBD de lectura. No modifica la ECU ni borra DTC.
 * Arduino-ESP32 3.3.4 / ESP32 Dev Module / particion Minimal SPIFFS (1.9MB APP with OTA).
 * Bluetooth clasico SPP + OLED SSD1306 128x64 I2C.
 */
#include <Arduino.h>
#include <BluetoothSerial.h>
#include <NimBLEDevice.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <esp_gap_bt_api.h>
#include <Preferences.h>
#include <Update.h>
#include <atomic>
#include <string>
#include "Config.h"
#include "ObdCodec.h"
#include "DashboardState.h"
#include "PollPlanner.h"
#include "Screens.h"
#include "VagBlocks.h"
#include "WebUi.h"
#include "BleLink.h"

#if !defined(CONFIG_BT_SPP_ENABLED)
#error "Seleccione ESP32 original con Bluetooth SPP (ESP32 Dev Module), no S3/C3."
#endif

BluetoothSerial elm;
BleElm ble;
// Tipo de Bluetooth del ELM327: LE (compatibles con iPhone) o clasico.
bool useBle = true;
// Nombres vistos en la ultima busqueda BLE, para mostrarlos en la pagina.
char foundNames[160] = "";
Adafruit_SSD1306 oled(128, 64, &Wire, -1, OLED_I2C_HZ, OLED_I2C_HZ);
constexpr uint8_t PIDS[] = {0x0C, 0x0D, 0x05, 0x5C, 0x10, 0x00, 0x0F, 0x0B, 0x04, 0x11, 0x42,
                                 0x06, 0x07, 0x0E, 0x14, 0x15, 0x00, 0x0B};  // MAF_CALC pide MAP
Dashboard shared;
AdapterSettings adapter;
Preferences preferences;
// Servidor asincrono: atiende varias conexiones a la vez. El WebServer sincrono
// del core atendia una sola y esperaba hasta 5 s a una conexion abierta sin
// pedido (Safari y Chrome las abren por adelantado), y la pagina no cargaba.
AsyncWebServer web{80};
// Hasta cuando no buscar el ELM porque un telefono acaba de unirse al Wi-Fi.
std::atomic<uint32_t> searchHoldUntil{0};
// Dos modos. Configuracion: solo Wi-Fi y la pagina, Bluetooth apagado del todo.
// Pantalla: Bluetooth al ELM327 y, si se eligio, sin Wi-Fi. El Bluetooth se
// enciende recien al pulsar "Conectar" en la pagina.
std::atomic<bool> bluetoothActive{false};
std::atomic<bool> bluetoothRequested{false};
std::atomic<bool> wifiOffRequested{false};
std::atomic<bool> restartRequested{false};
// Actualizacion del firmware desde la pagina (segunda particion de programa).
bool updateAccepted = false;
// Caudal calculado: cilindrada (litros) y eficiencia volumetrica (0-1).
float calcLiters = 2.0f;
float calcEfficiency = 0.85f;
// Bloque VAG pedido desde la pagina (-1 = ninguno) y ultimo resultado (JSON).
std::atomic<int> vagRequested{-1};
char vagResult[2200] = "{\"estado\":\"sin lecturas\"}";
String updateMessage;
bool wifiOn = false;
String webToken;
std::atomic<bool> reconnectRequested{false};
portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
ScreenConfig screens[SCREEN_COUNT];
void screensSnapshot(ScreenConfig out[SCREEN_COUNT]) {
  portENTER_CRITICAL(&guard);
  for (uint8_t i = 0; i < SCREEN_COUNT; ++i) out[i] = screens[i];
  portEXIT_CRITICAL(&guard);
}
// Cuanto puede tener una lectura antes de mostrarse como OLD.
uint32_t staleLimit(FieldId id, bool onScreen, uint8_t count) {
  if (id == OIL) return OIL_STALE_MS;
  if (PollPlanner::minInterval(id)) return COOLANT_STALE_MS;
  return onScreen ? FAST_STALE_MS + 400u * count : EXTRA_STALE_MS;
}
bool displayReady = false;

Dashboard snapshot() {
  portENTER_CRITICAL(&guard);
  Dashboard copy = shared;
  portEXIT_CRITICAL(&guard);
  return copy;
}
void linkState(Link state, bool reset = false) {
  portENTER_CRITICAL(&guard);
  if (reset) {
    const uint8_t page = shared.page;
    const uint32_t mask = shared.extraMask;
    shared = Dashboard{};
    shared.page = page;
    shared.extraMask = mask;
  }
  shared.link = state;
  ++shared.revision;
  portEXIT_CRITICAL(&guard);
}
void setSupport(FieldId id, Support s) {
  portENTER_CRITICAL(&guard);
  shared.fields[id].support = s;
  ++shared.revision;
  portEXIT_CRITICAL(&guard);
}
void changePage() {
  portENTER_CRITICAL(&guard);
  ScreenConfig sc[SCREEN_COUNT];
  for (uint8_t i = 0; i < SCREEN_COUNT; ++i) sc[i] = screens[i];
  shared.page = nextScreen(sc, shared.page);
  ++shared.revision;
  portEXIT_CRITICAL(&guard);
}
AdapterSettings adapterSnapshot() {
  portENTER_CRITICAL(&guard);
  AdapterSettings copy = adapter;
  portEXIT_CRITICAL(&guard);
  return copy;
}
bool parseMac(const char* text, uint8_t* bytes) {
  if (strlen(text) != 17) return false;
  for (unsigned i = 0; i < 6; ++i) {
    int a = Obd::hex(text[i*3]), b = Obd::hex(text[i*3+1]);
    if (a < 0 || b < 0 || (i < 5 && text[i*3+2] != ':')) return false;
    bytes[i] = uint8_t((a<<4)|b);
  }
  return true;
}
// Relacion estequiometrica para el AFR calculado: la del combustible que informa
// la ECU (PID 51); si no lo informa, la de Config (gasolina por defecto).
float afrReference(const Dashboard& d) {
  const float fromEcu = Obd::stoichForFuel(d.fuelType);
  return fromEcu > 0 ? fromEcu : STOICHIOMETRIC_AFR;
}
String jsonText(const char* text) {
  String out = "\"";
  while (*text) {
    char c = *text++;
    if (c == '\\' || c == '"') out += '\\';
    if (uint8_t(c) < 32) out += '?'; else out += c;
  }
  return out + '"';
}
void sendLive(AsyncWebServerRequest* request) {
  Dashboard d = snapshot();
  uint32_t now = millis();
  const char* states[] = {"Conectando Bluetooth", "Detectando ECU", "OBD conectado", "Reconectando OBD"};
  String out; out.reserve(2400);
  out = "{\"state\":" + jsonText(states[static_cast<unsigned>(d.link)]);
  out += ",\"bt\":"; out += bluetoothActive.load() ? "true" : "false";
  out += ",\"ble\":"; out += useBle ? "true" : "false";
  char found[sizeof(foundNames)];
  portENTER_CRITICAL(&guard); memcpy(found, foundNames, sizeof(found)); portEXIT_CRITICAL(&guard);
  out += ",\"found\":" + jsonText(found);
  out += ",\"page\":"+String(d.page)+",\"mask\":"+String(d.extraMask);
  out += ",\"rpmHz\":"+String(d.rpmHz,2)+",\"speedHz\":"+String(d.speedHz,2);
  const float reference = afrReference(d);
  out += ",\"fuel\":" + jsonText(Obd::fuelName(d.fuelType));
  out += ",\"reference\":"+String(reference,2)+",\"afr\":";
  const Reading& lambda = d.fields[LAMBDA];
  ScreenConfig sc[SCREEN_COUNT];
  screensSnapshot(sc);
  uint8_t visible[5];
  const uint8_t visibleCount = screenFields(sc[d.page < SCREEN_COUNT ? d.page : 0], visible);
  auto isVisible = [&](unsigned id) { for (uint8_t i = 0; i < visibleCount; ++i) if (visible[i] == id) return true; return false; };
  const bool lambdaFast = isVisible(LAMBDA);
  const bool lambdaFresh = lambda.valid && d.link == Link::Ready &&
    uint32_t(now-lambda.at) <= (lambdaFast ? FAST_STALE_MS : EXTRA_STALE_MS);
  out += lambdaFresh ? String(lambda.value*reference,2) : "null";
  out += ",\"fields\":[";
  for (unsigned id = 0; id < FIELD_COUNT; ++id) {
    const Reading& r = d.fields[id];
    const uint32_t limit = staleLimit(FieldId(id), isVisible(id), visibleCount);
    bool stale = r.valid && (d.link != Link::Ready || uint32_t(now-r.at) > limit);
    if (id) out += ',';
    out += "{\"support\":"+String(r.support == Support::Yes ? 1 : r.support == Support::No ? 0 : -1);
    out += ",\"value\":";
    out += r.valid && d.link == Link::Ready ? String(r.value,3) : "null";
    out += ",\"age\":";
    out += r.valid ? String(uint32_t(now-r.at)) : "null";
    out += ",\"stale\":"; out += stale ? "true" : "false";
    out += ",\"digits\":"+String(id == LAMBDA || id == O2S1 || id == O2S2 ? 3 : id == MAF || id == MAP || id == VOLTAGE || id == MAF_CALC ? 2 :
                                  id == STFT || id == LTFT || id == ADVANCE || id == BATTERY ? 1 : 0)+"}";
  }
  out += "]}";
  AsyncWebServerResponse* response = request->beginResponse(200, "application/json", out);
  response->addHeader("Cache-Control", "no-store");
  request->send(response);
}
bool allowWebWrite(AsyncWebServerRequest* request) {
  const AsyncWebHeader* header = request->getHeader("X-Golf-Token");
  if (header && header->value() == webToken) return true;
  request->send(403,"text/plain; charset=utf-8","Recarga la página para obtener una sesión válida.");
  return false;
}
// ---- Diagnostico: por que se reinicio y cuanta memoria queda ----
const char* resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "encendido";
    case ESP_RST_SW: return "reinicio por software";
    case ESP_RST_PANIC: return "CUELGUE (excepcion)";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "CUELGUE (watchdog)";
    case ESP_RST_BROWNOUT: return "FALTA DE ENERGIA (brownout)";
    case ESP_RST_EXT: return "boton EN/RST";
    case ESP_RST_DEEPSLEEP: return "salida de reposo";
    default: return "otro";
  }
}
void logHeap(const char* where) {
  Serial.printf("[%s] memoria libre %u, bloque mayor %u, minimo historico %u, equipos Wi-Fi %d, enlace %u, %lu s\n",
                where, ESP.getFreeHeap(), ESP.getMaxAllocHeap(), ESP.getMinFreeHeap(),
                WiFi.softAPgetStationNum(), static_cast<unsigned>(snapshot().link), (unsigned long)(millis() / 1000));
}

// Si el ELM aun no esta conectado, corta la busqueda Bluetooth en curso y la
// pausa hasta 2 min (o hasta guardar ajustes): comparte radio con el Wi-Fi.
void freeRadioForWeb() {
  if (!bluetoothActive.load() || useBle || snapshot().link != Link::Connecting) return;
  searchHoldUntil.store(millis() + 120000);
  esp_bt_gap_cancel_discovery();
}
String screensText() {
  ScreenConfig sc[SCREEN_COUNT];
  screensSnapshot(sc);
  char text[96];
  formatScreens(sc, text, sizeof(text));
  return String(text);
}
String postArg(AsyncWebServerRequest* request, const char* name) {
  const AsyncWebParameter* p = request->getParam(name, true);
  return p ? p->value() : String();
}
void configureNetwork() {
  strlcpy(adapter.name, preferences.getString("name", ELM_NAME).c_str(), sizeof(adapter.name));
  strlcpy(adapter.pin, preferences.getString("pin", ELM_PIN).c_str(), sizeof(adapter.pin));
  if (USE_ELM_MAC) {
    snprintf(adapter.mac,sizeof(adapter.mac),"%02X:%02X:%02X:%02X:%02X:%02X",ELM_MAC[0],ELM_MAC[1],ELM_MAC[2],ELM_MAC[3],ELM_MAC[4],ELM_MAC[5]);
  }
  strlcpy(adapter.mac, preferences.getString("mac",adapter.mac).c_str(), sizeof(adapter.mac));
  if (preferences.getBytesLength("adapter") == sizeof(AdapterSettings)) {
    AdapterSettings stored;
    if (preferences.getBytes("adapter",&stored,sizeof(stored)) == sizeof(stored)) {
      stored.name[sizeof(stored.name)-1]=0; stored.pin[sizeof(stored.pin)-1]=0; stored.mac[sizeof(stored.mac)-1]=0;
      uint8_t parsed[6];
      if (stored.name[0] && stored.pin[0] && (!stored.mac[0] || parseMac(stored.mac,parsed))) adapter=stored;
    }
  }
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  if (!WiFi.softAP(WIFI_AP_NAME,WIFI_AP_PASSWORD,1,false,4)) Serial.println("No se pudo iniciar Wi-Fi AP.");
  // Menos potencia de transmision = picos de consumo menores. Con Wi-Fi y
  // Bluetooth juntos, una fuente USB floja puede reiniciar la placa (brownout).
  // Dentro del auto el alcance sobra.
  WiFi.setTxPower(WIFI_POWER_11dBm);
  char token[17]; snprintf(token,sizeof(token),"%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random());
  webToken = token;
  web.on("/",HTTP_GET,[](AsyncWebServerRequest* request) {
    // Abrir el panel libera la radio: si se esta buscando el ELM, la busqueda
    // Bluetooth (hasta 32 s) dejaba la pagina a medio llegar, en negro.
    freeRadioForWeb();
    logHeap("web GET /");
    // Comprimido y directo desde la flash: ~3 KB, sin copiarlo a la RAM.
    AsyncWebServerResponse* response = request->beginResponse(200,"text/html; charset=utf-8",WEB_UI_GZ,WEB_UI_GZ_LEN);
    response->addHeader("Content-Encoding","gzip");
    response->addHeader("Cache-Control","no-store"); request->send(response);
  });
  // Clave de sesion para las escrituras (la pagina la pide aparte). Un sitio
  // ajeno no puede leerla: el navegador bloquea leer respuestas de otro origen.
  // Diagnostico minimo: si esto carga y la pagina no, el problema es otro.
  web.on("/diag",HTTP_GET,[](AsyncWebServerRequest* request) {
    logHeap("web GET /diag");
    String out = "{\"reinicio\":" + jsonText(resetReasonText());
    out += ",\"segundos\":" + String(millis() / 1000);
    out += ",\"memoriaLibre\":" + String(ESP.getFreeHeap());
    out += ",\"bloqueMayor\":" + String(ESP.getMaxAllocHeap());
    out += ",\"minimoHistorico\":" + String(ESP.getMinFreeHeap());
    out += ",\"equiposWifi\":" + String(WiFi.softAPgetStationNum());
    const Dashboard d = snapshot();
    char bits[64];
    snprintf(bits, sizeof(bits), "%08lX\",\"pids20\":\"%08lX\",\"pids40\":\"%08lX",
             (unsigned long)d.pidBits[0], (unsigned long)d.pidBits[1], (unsigned long)d.pidBits[2]);
    out += ",\"enlace\":" + String(static_cast<unsigned>(d.link));
    out += ",\"protocolo\":" + String(d.protocol);
    out += ",\"pids00\":\"" + String(bits) + "\"}";
    AsyncWebServerResponse* response = request->beginResponse(200,"application/json",out);
    response->addHeader("Cache-Control","no-store"); request->send(response);
  });
  web.on("/api/token",HTTP_GET,[](AsyncWebServerRequest* request) {
    AsyncWebServerResponse* response = request->beginResponse(200,"text/plain",webToken);
    response->addHeader("Cache-Control","no-store"); request->send(response);
  });
  web.on("/api/live",HTTP_GET,[](AsyncWebServerRequest* request) {sendLive(request);});
  web.on("/api/config",HTTP_GET,[](AsyncWebServerRequest* request) {
    AdapterSettings a = adapterSnapshot();
    AsyncWebServerResponse* response = request->beginResponse(200,"application/json",
      "{\"name\":"+jsonText(a.name)+",\"mac\":"+jsonText(a.mac)+",\"ble\":"+(preferences.getBool("ble", true) ? "true" : "false")+
      ",\"screens\":"+jsonText(screensText().c_str())+
      ",\"cil\":"+String(calcLiters,1)+",\"ve\":"+String(int(lroundf(calcEfficiency*100)))+"}");
    response->addHeader("Cache-Control","no-store"); request->send(response);
  });
  web.on("/api/page",HTTP_POST,[](AsyncWebServerRequest* request) {
    if (!allowWebWrite(request)) return;
    String page = postArg(request,"page");
    if (page != "0" && page != "1" && page != "2") {request->send(400,"text/plain","Pantalla invalida"); return;}
    const uint8_t wanted = uint8_t(page.toInt());
    portENTER_CRITICAL(&guard);
    const bool enabled = screens[wanted].layout != LAYOUT_OFF;
    if (enabled) { shared.page = wanted; ++shared.revision; }
    portEXIT_CRITICAL(&guard);
    if (!enabled) {request->send(400,"text/plain; charset=utf-8","Esa pantalla esta apagada."); return;}
    request->send(200,"text/plain","OK");
  });
  web.on("/api/extras",HTTP_POST,[](AsyncWebServerRequest* request) {
    if (!allowWebWrite(request)) return;
    String mask = postArg(request,"mask"); bool valid = mask.length() > 0 && mask.length() <= 6;
    for (unsigned i=0; i<mask.length(); ++i) if (mask[i]<'0'||mask[i]>'9') valid=false;
    uint32_t number = mask.toInt();
    if (!valid || number >= (uint32_t(1)<<FIELD_COUNT)) {request->send(400,"text/plain","Seleccion invalida");return;}
    portENTER_CRITICAL(&guard); shared.extraMask=number; ++shared.revision; portEXIT_CRITICAL(&guard);
    request->send(200,"text/plain","OK");
  });
  web.on("/api/config",HTTP_POST,[](AsyncWebServerRequest* request) {
    if (!allowWebWrite(request)) return;
    AdapterSettings next = adapterSnapshot();
    String name=postArg(request,"name"), pin=postArg(request,"pin"), mac=postArg(request,"mac"); name.trim(); mac.trim();
    if (!name.length()) name = next.name;  // vacio: conservar el actual (BLE puede buscar sin nombre)
    bool valid=name.length()>0 && name.length()<sizeof(next.name) && pin.length()<sizeof(next.pin);
    for (unsigned i=0; i<name.length(); ++i) if (name[i]<32 || uint8_t(name[i])>126) valid=false;
    for (unsigned i=0; i<pin.length(); ++i) if (pin[i]<32 || uint8_t(pin[i])>126) valid=false;
    uint8_t parsed[6];
    if (mac.length() && !parseMac(mac.c_str(),parsed)) valid=false;
    if (!valid) {request->send(400,"text/plain; charset=utf-8","Revisa nombre, PIN (máximo 16 caracteres) y MAC.");return;}
    strlcpy(next.name,name.c_str(),sizeof(next.name)); strlcpy(next.mac,mac.c_str(),sizeof(next.mac));
    if (pin.length()) strlcpy(next.pin,pin.c_str(),sizeof(next.pin));
    if (preferences.putBytes("adapter",&next,sizeof(next)) != sizeof(next)) {
      request->send(500,"text/plain","No se pudo guardar en memoria. Revisa por USB."); return;
    }
    portENTER_CRITICAL(&guard); adapter=next; portEXIT_CRITICAL(&guard);
    const String type = postArg(request,"ble");
    if (type == "1" || type == "0") {
      const bool wantBle = type == "1";
      preferences.putBool("ble", wantBle);
      if (bluetoothActive.load() && wantBle != useBle) {
        restartRequested.store(true);
        request->send(200,"text/plain; charset=utf-8","Guardado. Reiniciando para cambiar el tipo de Bluetooth.");
        return;
      }
    }
    reconnectRequested.store(true);
    request->send(200,"text/plain; charset=utf-8","Guardado. Reconectando Bluetooth; puede tardar varias decenas de segundos.");
  });
  // Actualizar el firmware desde la pagina: se escribe en la otra particion y
  // solo se arranca de ella si llego completa y verificada; si no, sigue la actual.
  web.on("/api/update",HTTP_POST,
    [](AsyncWebServerRequest* request) {
      const bool ok = updateAccepted && Update.isFinished() && !Update.hasError();
      request->send(ok ? 200 : 400, "text/plain; charset=utf-8",
        ok ? "Firmware actualizado. Reiniciando; volve a abrir la pagina en unos 20 s." : updateMessage);
      if (ok) restartRequested.store(true);
    },
    [](AsyncWebServerRequest* request, const String& filename, size_t index, uint8_t* data, size_t len, bool final) {
      if (index == 0) {
        updateAccepted = false;
        updateMessage = "No se recibio el archivo.";
        const AsyncWebHeader* header = request->getHeader("X-Golf-Token");
        if (!header || header->value() != webToken) { updateMessage = "Sesion invalida: recarga la pagina."; return; }
        if (len == 0 || data[0] != 0xE9) {
          updateMessage = "Ese archivo no es una actualizacion. Usar GolfDashboard-actualizacion.bin (no la imagen completa de 4 MB).";
          return;
        }
        if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) { updateMessage = String("No se pudo iniciar: ") + Update.errorString(); return; }
        updateAccepted = true;
        Serial.printf("Actualizacion: recibiendo %s\n", filename.c_str());
      }
      if (!updateAccepted) return;
      if (Update.write(data, len) != len) {
        updateMessage = String("Fallo al escribir: ") + Update.errorString();
        updateAccepted = false;
        Update.abort();
        return;
      }
      if (final) {
        if (Update.end(true)) Serial.printf("Actualizacion completa: %u bytes.\n", unsigned(index + len));
        else { updateMessage = String("Archivo incompleto o danado: ") + Update.errorString(); updateAccepted = false; }
      }
    });
  // Bloques de medicion VAG (experimental): pedir uno y consultar el resultado.
  web.on("/api/vag",HTTP_POST,[](AsyncWebServerRequest* request) {
    if (!allowWebWrite(request)) return;
    const String text = postArg(request,"block");
    const long block = text.toInt();
    if (!text.length() || block < 0 || block > 255 || (block == 0 && text != "0")) {
      request->send(400,"text/plain; charset=utf-8","Numero de bloque invalido (0 a 255)."); return;
    }
    if (snapshot().link != Link::Ready) {
      request->send(409,"text/plain; charset=utf-8", snapshot().link == Link::Initializing
        ? "El ELM327 se esta reconectando (por ejemplo, despues de leer un bloque). Espera unos segundos."
        : "Primero conecta el ELM327 al auto."); return;
    }
    char pending[48];
    snprintf(pending, sizeof(pending), "{\"bloque\":%ld,\"estado\":\"leyendo\"}", block);
    portENTER_CRITICAL(&guard);
    strlcpy(vagResult, pending, sizeof(vagResult));
    portEXIT_CRITICAL(&guard);
    vagRequested.store(int(block));
    request->send(200,"text/plain; charset=utf-8","Leyendo bloque... puede tardar unos 10 s.");
  });
  web.on("/api/vag",HTTP_GET,[](AsyncWebServerRequest* request) {
    char copy[sizeof(vagResult)];
    portENTER_CRITICAL(&guard);
    memcpy(copy, vagResult, sizeof(copy));
    portEXIT_CRITICAL(&guard);
    AsyncWebServerResponse* response = request->beginResponse(200,"application/json",copy);
    response->addHeader("Cache-Control","no-store"); request->send(response);
  });
  // Parametros del caudal de aire calculado.
  web.on("/api/calc",HTTP_POST,[](AsyncWebServerRequest* request) {
    if (!allowWebWrite(request)) return;
    const float liters = postArg(request,"cil").toFloat();
    const float percent = postArg(request,"ve").toFloat();
    if (liters < 0.5f || liters > 8.0f || percent < 50 || percent > 110) {
      request->send(400,"text/plain; charset=utf-8","Cilindrada entre 0,5 y 8 L y eficiencia entre 50 y 110 %."); return;
    }
    preferences.putFloat("cil", liters);
    preferences.putFloat("ve", percent / 100.0f);
    calcLiters = liters;
    calcEfficiency = percent / 100.0f;
    request->send(200,"text/plain; charset=utf-8","Calculo guardado.");
  });
  // Configuracion de las 3 pantallas de la OLED.
  web.on("/api/screens",HTTP_POST,[](AsyncWebServerRequest* request) {
    if (!allowWebWrite(request)) return;
    ScreenConfig next[SCREEN_COUNT];
    const String text = postArg(request,"screens");
    if (!parseScreens(text.c_str(), next)) {request->send(400,"text/plain; charset=utf-8","Configuracion de pantallas invalida."); return;}
    if (preferences.putBytes("screens", next, sizeof(next)) != sizeof(next)) {
      request->send(500,"text/plain","No se pudo guardar en memoria."); return;
    }
    portENTER_CRITICAL(&guard);
    for (uint8_t i = 0; i < SCREEN_COUNT; ++i) screens[i] = next[i];
    if (screens[shared.page].layout == LAYOUT_OFF) shared.page = nextScreen(screens, shared.page);
    ++shared.revision;
    portEXIT_CRITICAL(&guard);
    request->send(200,"text/plain; charset=utf-8","Pantallas guardadas.");
  });
  web.on("/api/connect",HTTP_POST,[](AsyncWebServerRequest* request) {
    if (!allowWebWrite(request)) return;
    const bool soloPantalla = postArg(request,"soloPantalla") == "1";
    wifiOffRequested.store(soloPantalla);
    bluetoothRequested.store(true);
    request->send(200,"text/plain; charset=utf-8", soloPantalla
      ? "Conectando al ELM327. El Wi-Fi se apaga en 2 s: desde ahora mira la pantalla. Para volver a configurar, mantener BOOT 3 s."
      : "Bluetooth encendido: buscando el ELM327. La pagina sigue disponible.");
  });
  web.onNotFound([](AsyncWebServerRequest* request) {request->send(404,"text/plain","Abre http://192.168.4.1/");});
  web.begin();
  // Nombre facil para el telefono: http://golfdash.local/ (la IP sigue valiendo).
  if (MDNS.begin("golfdash")) MDNS.addService("http", "tcp", 80);
  else Serial.println("mDNS no disponible; usar http://192.168.4.1/");
  // Al unirse un telefono, si el ELM no esta conectado se corta la busqueda
  // Bluetooth en curso: comparte radio con el Wi-Fi y no deja cargar el panel.
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t) { freeRadioForWeb(); },
               ARDUINO_EVENT_WIFI_AP_STACONNECTED);
  Serial.printf("Wi-Fi %s, abrir http://192.168.4.1/\n",WIFI_AP_NAME);
}

char response[768];

// Una sola consulta en vuelo. Si falta '>', se reinicia la conexion para no
// atribuir una respuesta tardia al comando siguiente. Solo bloquea la tarea OBD.
int linkAvailable() { return useBle ? ble.available() : elm.available(); }
int linkRead() { return useBle ? ble.read() : elm.read(); }
size_t linkWrite(const uint8_t* data, size_t length) { return useBle ? ble.write(data, length) : elm.write(data, length); }
bool linkConnected() { return useBle ? ble.connected() : elm.connected(0); }
void linkDisconnect() { if (useBle) ble.disconnect(); else elm.disconnect(); }
Reply command(const char* text, uint32_t timeout) {
  if (reconnectRequested.load()) return Reply::Disconnected;
  while (linkAvailable()) linkRead();
  response[0] = 0;
  char outbound[32];
  const int length = snprintf(outbound, sizeof(outbound), "%s\r", text);
  if (length < 0 || size_t(length) >= sizeof(outbound)) return Reply::Overflow;
  // Comando y terminador en una escritura para evitar dos envios SPP separados.
  if (linkWrite(reinterpret_cast<const uint8_t*>(outbound), length) != size_t(length))
    return Reply::Disconnected;
  const uint32_t start = millis();
  size_t used = 0;
  bool overflow = false;
  while (uint32_t(millis() - start) < timeout) {
    while (linkAvailable()) {
      int ch = linkRead();
      if (ch < 0) break;
      if (ch == '>') {
        response[used] = 0;
        return overflow ? Reply::Overflow : Reply::Complete;
      }
      if (used + 1 < sizeof(response)) response[used++] = static_cast<char>(ch);
      else overflow = true;
    }
    if (!linkConnected() || reconnectRequested.load()) return Reply::Disconnected;
    vTaskDelay(1); // Cede CPU al stack BT; no hay espera fija tras una respuesta.
  }
  response[used] = 0;
  return Reply::Timeout;
}
bool at(const char* text, bool requireOK = true, uint32_t timeout = 2200) {
  if (command(text, timeout) != Reply::Complete) return false;
  return !requireOK || strstr(response, "OK") != nullptr;
}
bool query(uint8_t pid, uint32_t timeout = PID_RESPONSE_MS) {
  char cmd[5];
  snprintf(cmd, sizeof(cmd), "01%02X", pid);
  return command(cmd, timeout) == Reply::Complete;
}
bool initializeElm() {
  // ATZ se usa solo al conectar, nunca en el ciclo de adquisicion.
  if (!at("ATZ", false, 4000)) return false;
  if (!at("ATE0") || !at("ATL0") || !at("ATS0") || !at("ATH0")) return false;
  // Algunos clones no implementan ATAT2; conservar un modo adaptativo basico.
  if (command(ELM_ADAPTIVE_COMMAND, 2200) != Reply::Complete) return false;
  if (!strstr(response, "OK")) {
    if (!at("ATAT1", false)) return false;
    Serial.println("ELM no confirmo el modo adaptativo solicitado; alternativa ATAT1.");
  }
  if (!at(ELM_TIMEOUT_COMMAND) || !at("ATSP0")) return false;

  uint32_t bits0 = 0, bits20 = 0, bits40 = 0;
  if (!query(0x00, AUTO_PROTOCOL_MS)) return false;
  if (!Obd::bitmap(response, 0x00, bits0)) {
    // Segundo intento tras el descubrimiento automatico del protocolo.
    if (!query(0x00, AUTO_PROTOCOL_MS) || !Obd::bitmap(response, 0x00, bits0)) return false;
  }
  // En CAN se pregunta solo a la computadora del motor (7E0 / 18DA10F1): asi la
  // caja u otras computadoras no responden encima. Si el motor no contesta con
  // esa direccion, se vuelve a la consulta general de OBD-II.
  if (at("ATDPN", false)) {
    const uint8_t protocol = Obd::protocolNumber(response);
    portENTER_CRITICAL(&guard); shared.protocol = protocol; portEXIT_CRITICAL(&guard);
    const char* engine = Obd::isCan11(protocol) ? "ATSH7E0" : Obd::isCan29(protocol) ? "ATSH18DA10F1" : nullptr;
    const char* general = Obd::isCan11(protocol) ? "ATSH7DF" : "ATSH18DB33F1";
    uint32_t engineBits = 0;
    if (engine && at(engine) && query(0x00) && Obd::bitmap(response, 0x00, engineBits)) {
      bits0 = engineBits;
      Serial.printf("Protocolo %u (CAN): consultas dirigidas a la computadora del motor.\n", protocol);
    } else if (engine) {
      at(general);
      Serial.printf("Protocolo %u (CAN): el motor no respondio por direccion; consulta general.\n", protocol);
    } else {
      Serial.printf("Protocolo %u: consulta general OBD-II.\n", protocol);
    }
  }
  for (FieldId id : {RPM, SPEED, COOLANT, MAF, IAT, MAP, LOAD, THROTTLE, STFT, LTFT, ADVANCE, O2S1, O2S2})
    setSupport(id, Obd::supported(bits0, 0x00, PIDS[id]) ? Support::Yes : Support::No);
  setSupport(BATTERY, Support::Yes);  // la mide el ELM327, no depende de la ECU
  // Caudal calculado: posible si el auto informa MAP, RPM y temperatura de admision.
  setSupport(MAF_CALC, Obd::supported(bits0, 0x00, 0x0B) && Obd::supported(bits0, 0x00, 0x0C) &&
                       Obd::supported(bits0, 0x00, 0x0F) ? Support::Yes : Support::No);

  // No consultar 015C a ciegas de forma continua: comprobar primero el soporte.
  Support oil = Support::Unknown;
  Support voltage = Support::Unknown;
  Support lambda = Support::Unknown;
  uint8_t lambdaPid = 0;
  uint8_t fuelType = 0;
  if (!Obd::supported(bits0, 0x00, 0x20)) oil = lambda = voltage = Support::No;
  else {
    if (!query(0x20)) return false;
    if (Obd::bitmap(response, 0x20, bits20)) {
      // No buscar el sensor posterior al catalizador como sustituto del S1.
      if (Obd::supported(bits20, 0x20, 0x24)) lambdaPid = 0x24;
      else if (Obd::supported(bits20, 0x20, 0x34)) lambdaPid = 0x34;
      lambda = lambdaPid ? Support::Yes : Support::No;
      if (!Obd::supported(bits20, 0x20, 0x40)) oil = voltage = Support::No;
      else {
        if (!query(0x40)) return false;
        if (Obd::bitmap(response, 0x40, bits40)) {
          oil = Obd::supported(bits40, 0x40, 0x5C) ? Support::Yes : Support::No;
          voltage = Obd::supported(bits40, 0x40, 0x42) ? Support::Yes : Support::No;
          if (Obd::supported(bits40, 0x40, 0x51) && query(0x51)) {
            uint8_t fuel = 0;
            if (Obd::payload(response, 0x51, &fuel, 1)) fuelType = fuel;
          }
        }
      }
    }
  }
  setSupport(OIL, oil);
  setSupport(VOLTAGE, voltage);
  setSupport(LAMBDA, lambda);
  portENTER_CRITICAL(&guard);
  shared.lambdaPid = lambdaPid;
  shared.pidBits[0] = bits0; shared.pidBits[1] = bits20; shared.pidBits[2] = bits40;
  shared.fuelType = fuelType;
  ++shared.revision;
  portEXIT_CRITICAL(&guard);
  Serial.printf("MAF PID10, lambda medida S1 PID%02X (00=no disponible).\n", lambdaPid);
  if (fuelType) Serial.printf("Combustible informado por la ECU: %s (%u).\n", Obd::fuelName(fuelType), fuelType);
  if (!at("ATDPN", false)) return false;
  Serial.printf("Protocolo ELM (A=automatico): %s\n", response);
  return true;
}

// La busqueda Bluetooth clasica ocupa la misma radio que el Wi-Fi. Repetida
// sin pausa, el telefono no logra unirse a GolfDashboard y no se puede corregir
// el nombre o PIN del ELM desde el panel. Cada busqueda por nombre dura hasta
// 32 s en este core, y mientras dura el telefono puede no completar la
// verificacion de la clave Wi-Fi (el iPhone lo informa como "contrasena
// incorrecta"). Si el ELM no aparece en dos busquedas, lo normal es que falte
// configurar su nombre: se deja de buscar 5 min para poder unirse y
// corregirlo. Guardar ajustes en el panel corta la espera y busca de inmediato.
// Con el ELM bien configurado se encuentra en la primera busqueda.
uint32_t bluetoothRetryDelay(unsigned failures) {
  if (failures < 2) return 3000;
  return 300000;
}

// Tras conectar por nombre (que escanea), guarda la MAC del adaptador: las
// conexiones siguientes van directo por direccion, sin escanear, y la radio
// queda libre para el Wi-Fi. Se puede borrar o cambiar desde el panel.
void saveLearnedMac(const AdapterSettings& wanted, const String& mac) {
  uint8_t parsed[6];
  if (mac.length() != 17 || !parseMac(mac.c_str(), parsed)) return;
  AdapterSettings next = adapterSnapshot();
  if (strcmp(next.name, wanted.name) != 0 || next.mac[0]) return;  // cambiaron los ajustes
  strlcpy(next.mac, mac.c_str(), sizeof(next.mac));
  if (preferences.putBytes("adapter", &next, sizeof(next)) != sizeof(next)) return;
  portENTER_CRITICAL(&guard); adapter = next; portEXIT_CRITICAL(&guard);
  Serial.printf("ELM encontrado: MAC %s guardada; las proximas conexiones van directo.\n", mac.c_str());
}
void learnAdapterAddress(const AdapterSettings& wanted) {
  BTScanResults* results = elm.getScanResults();
  if (!results) return;
  for (int i = 0; i < results->getCount(); ++i) {
    BTAdvertisedDevice* device = results->getDevice(i);
    if (!device || !device->haveName() || device->getName() != std::string(wanted.name)) continue;
    saveLearnedMac(wanted, device->getAddress().toString(true));
    return;
  }
  Serial.println("ELM conectado por nombre; su MAC no aparecio en la busqueda (se seguira usando el nombre).");
}

// Espera, pero corta en cuanto se guarda una configuracion nueva desde el panel.
void waitOrReconfigure(uint32_t ms) {
  const uint32_t start = millis();
  while (uint32_t(millis() - start) < ms && !reconnectRequested.load()) vTaskDelay(pdMS_TO_TICKS(100));
}

// ---- Bloques de medicion VAG (experimental, solo lectura) ----
// La computadora del motor VAG atiende en la direccion 01; la sesion OBD-II
// usa la 33. Se cierra la sesion OBD, se dirigen los pedidos a la 01, se abre
// la sesion de diagnostico VAG (10 89) y se lee el bloque (21 XX). Despues se
// inicia OBD-II desde cero. Solo para K-Line con KWP2000 (protocolos 4 y 5).
void runVagRead(uint8_t block) {
  String log;
  log.reserve(1400);
  auto step = [&](const char* cmd, uint32_t timeout) {
    const Reply r = command(cmd, timeout);
    if (log.length()) log += " ; ";
    log += cmd; log += " -> ";
    if (r == Reply::Complete) {
      String t = response;
      t.replace("\r", " "); t.replace("\n", " "); t.trim();
      log += t.length() ? t : String("(vacio)");
    } else log += r == Reply::Timeout ? "(sin respuesta)" : "(desconectado)";
    return r;
  };
  const uint8_t protocol = snapshot().protocol;
  String estado = "sin datos";
  String valores;
  if (protocol != 4 && protocol != 5) {
    estado = "no disponible";
    log = "Bloques VAG solo por K-Line KWP2000 (protocolo 4 o 5); este auto usa el " + String(protocol) + ".";
  } else {
    // Se prueban tres formas, en orden, y se usa la primera que responda:
    //  A) la misma sesion OBD-II, con pedidos dirigidos al motor (10): sin
    //     reiniciar el bus; algunas ECU atienden ahi los servicios VAG.
    //  B) inicio lento (5 baudios) a la direccion VAG 01, sin exigir las
    //     palabras clave estandar (ATKW0).
    //  C) inicio rapido a la direccion 01 (protocolo 5).
    // Si ninguna responde, lo mas probable es que la ECU use KW1281 en la
    // direccion 01, que el ELM327 no maneja (hace falta el cable KKL).
    char cmd[8];
    snprintf(cmd, sizeof(cmd), "21%02X", block);
    VagValue v[4];
    uint8_t nrc = 0;
    int count = 0;
    auto tryRead = [&](const char* label) {
      log += String(log.length() ? " ; " : "") + "[" + label + "]";
      Reply r = step(cmd, 4000);
      count = r == Reply::Complete ? vagParseBlock(response, block, v, &nrc) : 0;
      if (count == 0 && r == Reply::Complete) {  // quiza requiere abrir la sesion VAG
        step("1089", 4000);
        r = step(cmd, 4000);
        count = r == Reply::Complete ? vagParseBlock(response, block, v, &nrc) : 0;
      }
      return count != 0;
    };
    step("ATSH8110F1", 2000);
    bool done = tryRead("A: sesion OBD, motor 10");
    if (!done) {
      step("ATPC", 2000);
      step("ATSH8101F1", 2000);
      step("ATIIA01", 2000);
      step("ATKW0", 2000);
      step("ATSP4", 2000);
      step("1089", 8000);  // incluye el inicio a 5 baudios (~3 s)
      done = tryRead("B: inicio lento, direccion 01");
    }
    if (!done) {
      step("ATPC", 2000);
      step("ATSH8101F1", 2000);
      step("ATSP5", 2000);
      step("1089", 6000);
      done = tryRead("C: inicio rapido, direccion 01");
    }
    step("ATKW1", 2000);
    if (count > 0) {
      estado = "ok";
      for (int i = 0; i < count; ++i) {
        if (i) valores += ",";
        valores += "{\"texto\":" + jsonText(v[i].text) + ",\"formula\":" + String(v[i].code) +
                   ",\"a\":" + String(v[i].a) + ",\"b\":" + String(v[i].b) + "}";
      }
    } else if (count < 0) {
      char t[40];
      snprintf(t, sizeof(t), "rechazado por la ECU (7F 21 %02X)", nrc);
      estado = t;
    } else {
      estado = "sin respuesta en las 3 formas (posible KW1281: requiere cable KKL)";
    }
  }
  const String out = "{\"bloque\":" + String(block) + ",\"estado\":" + jsonText(estado.c_str()) +
                     ",\"valores\":[" + valores + "],\"registro\":" + jsonText(log.c_str()) + "}";
  Serial.printf("Bloque VAG %u: %s\n", block, log.c_str());
  portENTER_CRITICAL(&guard);
  strlcpy(vagResult, out.c_str(), sizeof(vagResult));
  portEXIT_CRITICAL(&guard);
}
void obdTask(void*) {
  unsigned btFailures = 0;
  for (;;) {
    reconnectRequested.exchange(false);
    linkState(Link::Connecting, true);
    const uint32_t hold = searchHoldUntil.exchange(0);
    if (hold && int32_t(hold - millis()) > 0 && WiFi.softAPgetStationNum() > 0) {
      Serial.println("Telefono conectado: busqueda del ELM en pausa hasta 2 min; guardar ajustes la reanuda.");
      waitOrReconfigure(hold - millis());
      reconnectRequested.store(false);
    }
    AdapterSettings wanted = adapterSnapshot();
    Serial.printf("Conectando a %s por Bluetooth %s; contacto encendido.\n", wanted.name, useBle ? "LE" : "clasico");
    bool connected;
    if (useBle) {
      connected = ble.connect(wanted.name, wanted.mac);
      portENTER_CRITICAL(&guard); strlcpy(foundNames, ble.found(), sizeof(foundNames)); ++shared.revision; portEXIT_CRITICAL(&guard);
      Serial.printf("BLE cerca: %s\n", ble.found()[0] ? ble.found() : "(ninguno con nombre)");
      if (connected) Serial.printf("ELM BLE conectado: %s (%s).\n", ble.connectedName().c_str(), ble.address().c_str());
    } else {
      elm.setPin(wanted.pin, strlen(wanted.pin));
      uint8_t address[6];
      if (wanted.mac[0] && parseMac(wanted.mac,address)) connected = elm.connect(address);
      else connected = elm.connect(String(wanted.name));
    }
    if (!connected) {
      ++btFailures;
      const uint32_t wait = bluetoothRetryDelay(btFailures);
      Serial.printf("ELM no encontrado; nueva busqueda en %lu s (guardar el nombre en el panel busca ya).\n", (unsigned long)(wait / 1000));
      waitOrReconfigure(wait);
      if (reconnectRequested.load()) btFailures = 0;
      continue;
    }
    btFailures = 0;
    if (!wanted.mac[0]) { if (useBle) saveLearnedMac(wanted, ble.address()); else learnAdapterAddress(wanted); }
    linkState(Link::Initializing);
    if (!initializeElm()) {
      Serial.printf("No se pudo iniciar OBD. Ultima respuesta: %s\n", response);
      linkState(Link::Recovering);
      linkDisconnect();
      vTaskDelay(pdMS_TO_TICKS(2000));
      continue;
    }
    linkState(Link::Ready);
    // Alternancia de parametros rapidos. Como maximo una consulta lenta entre
    // dos rapidas. La cadencia real depende de ECU/protocolo/ELM.
    PollPlanner planner;
    uint32_t statsAt = millis();
    uint32_t counts[FIELD_COUNT] = {};
    unsigned failures = 0;
    while (linkConnected() && !reconnectRequested.load()) {
      const uint32_t now = millis();
      Dashboard d = snapshot();
      const int vagBlock = vagRequested.exchange(-1);
      if (vagBlock >= 0) {
        runVagRead(uint8_t(vagBlock));
        linkState(Link::Initializing);
        if (!initializeElm()) break;  // vuelve a OBD-II desde cero
        linkState(Link::Ready);
        continue;
      }
      ScreenConfig sc[SCREEN_COUNT];
      screensSnapshot(sc);
      uint8_t onScreen[5];
      const uint8_t onScreenCount = screenFields(sc[d.page < SCREEN_COUNT ? d.page : 0], onScreen);
      const FieldId id = planner.next(d, onScreen, onScreenCount, now);
      if (id == FIELD_COUNT) {
        vTaskDelay(pdMS_TO_TICKS(20)); // Ningun PID disponible; no ciclo ocupado.
        continue;
      }
      const uint8_t pid = id == LAMBDA ? d.lambdaPid : PIDS[id];
      const uint32_t sentAt = millis();
      float value = 0;
      bool ok;
      bool inputsMissing = false;
      if (id == MAF_CALC) {
        // MAP real + RPM y temperatura recientes -> caudal calculado.
        if (!query(0x0B)) break;
        float mapBar;
        ok = Obd::value(response, 0x0B, mapBar);
        if (ok) {
          const Reading& rpm = d.fields[RPM];
          const Reading& iat = d.fields[IAT];
          const uint32_t t = millis();
          const bool fresh = rpm.valid && uint32_t(t - rpm.at) <= 3000 && iat.valid && uint32_t(t - iat.at) <= 60000;
          value = fresh ? Obd::calcMaf(mapBar * 100.0f, rpm.value, iat.value, calcLiters, calcEfficiency) : -1;
          if (value < 0) { ok = false; inputsMissing = true; }
        }
      } else if (id == BATTERY) {
        // Tension en el pin 16 del OBD, medida por el propio ELM327.
        if (command("ATRV", PID_RESPONSE_MS) != Reply::Complete) break;
        ok = Obd::voltage(response, value);
      } else {
        if (!query(pid)) break;
        ok = Obd::value(response, pid, value);
      }
      const uint32_t receivedAt = millis();
      if (ok) {
        portENTER_CRITICAL(&guard);
        Reading& r = shared.fields[id];
        r.value = value; r.at = receivedAt; r.valid = true;
        r.latencyMs = receivedAt - sentAt; ++r.count; ++shared.revision;
        portEXIT_CRITICAL(&guard);
        failures = 0;
        ++counts[id];
      } else if (!inputsMissing) {
        ++failures;
        Serial.printf("Sin lectura PID %02X: %s\n", pid, response);
        if (failures >= 8) break;
      }
      if (uint32_t(receivedAt - statsAt) >= 3000) {
        const float seconds = (receivedAt - statsAt) / 1000.0f;
        portENTER_CRITICAL(&guard);
        shared.rpmHz = counts[RPM] / seconds;
        shared.speedHz = counts[SPEED] / seconds;
        shared.mafHz = counts[MAF] / seconds;
        shared.lambdaHz = counts[LAMBDA] / seconds;
        ++shared.revision;
        portEXIT_CRITICAL(&guard);
        d = snapshot();
        Serial.printf("RPM %.1f Hz (%lu ms), velocidad %.1f Hz (%lu ms)\n",
                      d.rpmHz, (unsigned long)d.fields[RPM].latencyMs,
                      d.speedHz, (unsigned long)d.fields[SPEED].latencyMs);
        Serial.printf("MAF %.1f Hz (%lu ms), lambda %.1f Hz (%lu ms)\n",
                      d.mafHz, (unsigned long)d.fields[MAF].latencyMs,
                      d.lambdaHz, (unsigned long)d.fields[LAMBDA].latencyMs);
        statsAt = receivedAt;
        memset(counts, 0, sizeof(counts));
      }
    }
    linkState(Link::Recovering);
    linkDisconnect();
    vTaskDelay(pdMS_TO_TICKS(1500));
  }
}

void printValue(const Reading& r, uint32_t now, uint32_t staleMs, uint8_t decimals = 0) {
  if (r.support == Support::No) oled.print("N/D");
  else if (!r.valid) oled.print("--");
  else if (uint32_t(now - r.at) > staleMs) oled.print("OLD");
  else if (decimals) oled.print(r.value, decimals);
  else oled.print(static_cast<int>(lroundf(r.value)));
}
// ---- Pantallas OLED configurables ----
// Etiquetas cortas (caben en un cuarto de pantalla) y decimales por dato.
const char* const FIELD_LABEL[FIELD_COUNT] = {"RPM", "KM/H", "AGUA C", "ACEITE C", "MAF G/S", "LAMBDA",
  "AIRE C", "MAP BAR", "CARGA %", "ACEL %", "ECU V", "CORTA %", "LARGA %", "AVANCE", "O2 ANT V", "O2 POST V", "BAT V", "MAF CALC"};
const uint8_t FIELD_DIGITS[FIELD_COUNT] = {0, 0, 0, 0, 2, 3, 0, 2, 0, 0, 1, 1, 1, 1, 3, 3, 1, 2};
// Escala del tacometro (rpm) y comienzo de la zona roja.
static constexpr float GAUGE_MAX_RPM = 7000.0f;
static constexpr float GAUGE_RED_RPM = 6000.0f;
float needleRpm = 0;        // aguja del tacometro: solo animacion visual
bool needleMoving = false;  // repintar mientras la aguja se acerca a la lectura

// Texto de un dato tal como se ve en la OLED.
void fieldText(const Dashboard& d, uint8_t id, uint32_t now, uint8_t count, char* out, size_t size) {
  if (id >= FIELD_COUNT) { snprintf(out, size, "-"); return; }
  const Reading& r = d.fields[id];
  if (r.support == Support::No) snprintf(out, size, "N/D");
  else if (!r.valid) snprintf(out, size, "--");
  else if (uint32_t(now - r.at) > staleLimit(FieldId(id), true, count)) snprintf(out, size, "OLD");
  else if (FIELD_DIGITS[id]) snprintf(out, size, "%.*f", FIELD_DIGITS[id], r.value);
  else snprintf(out, size, "%ld", lroundf(r.value));
}
// Texto lo mas grande que entre en el ancho dado.
void printFit(const char* text, int16_t x, int16_t y, int16_t width, uint8_t maxSize) {
  uint8_t size = maxSize;
  while (size > 1 && int16_t(strlen(text) * 6 * size) > width) --size;
  oled.setTextSize(size);
  oled.setCursor(x, y);
  oled.print(text);
}
void drawGauge(const Dashboard& d, const ScreenConfig& s, uint8_t index, uint32_t now, uint8_t count) {
  const int16_t cx = 64, cy = 63, r = 60;
  // Arco, marcas cada 1000 rpm y zona roja.
  for (int deg = 0; deg <= 180; deg += 3) {
    const float a = deg * 3.14159265f / 180.0f;
    oled.drawPixel(cx + int16_t(r * cosf(a)), cy - int16_t(r * sinf(a)), SSD1306_WHITE);
  }
  for (int k = 0; k <= 7; ++k) {
    const float a = 3.14159265f * (1.0f - k * 1000.0f / GAUGE_MAX_RPM);
    const int16_t len = k % 2 ? 5 : 8;
    oled.drawLine(cx + int16_t(r * cosf(a)), cy - int16_t(r * sinf(a)),
                  cx + int16_t((r - len) * cosf(a)), cy - int16_t((r - len) * sinf(a)), SSD1306_WHITE);
    if (k && k < 7) {
      oled.setTextSize(1);
      oled.setCursor(cx + int16_t((r - 15) * cosf(a)) - 2, cy - int16_t((r - 15) * sinf(a)) - 3);
      oled.print(k);
    }
  }
  for (float rpm = GAUGE_RED_RPM; rpm <= GAUGE_MAX_RPM; rpm += 50) {
    const float a = 3.14159265f * (1.0f - rpm / GAUGE_MAX_RPM);
    oled.drawLine(cx + int16_t((r - 3) * cosf(a)), cy - int16_t((r - 3) * sinf(a)),
                  cx + int16_t(r * cosf(a)), cy - int16_t(r * sinf(a)), SSD1306_WHITE);
  }
  // Aguja: se acerca a la ultima lectura real en ~0,3 s (animacion visual).
  const Reading& rpm = d.fields[RPM];
  const bool fresh = rpm.valid && uint32_t(now - rpm.at) <= staleLimit(RPM, true, count);
  float target = fresh ? rpm.value : 0;
  if (target < 0) target = 0;
  if (target > GAUGE_MAX_RPM) target = GAUGE_MAX_RPM;
  needleRpm += (target - needleRpm) * 0.35f;
  needleMoving = fabsf(target - needleRpm) >= 15.0f;
  if (!needleMoving) needleRpm = target;
  const float a = 3.14159265f * (1.0f - needleRpm / GAUGE_MAX_RPM);
  const int16_t nx = cx + int16_t((r - 10) * cosf(a)), ny = cy - int16_t((r - 10) * sinf(a));
  oled.drawLine(cx, cy, nx, ny, SSD1306_WHITE);
  oled.drawLine(cx + 1, cy, nx + 1, ny, SSD1306_WHITE);
  oled.fillCircle(cx, cy, 4, SSD1306_WHITE);
  // Lectura real en numeros (no la aguja), con fondo negro: la aguja pasa por detras.
  char text[12];
  fieldText(d, RPM, now, count, text, sizeof(text));
  const int16_t w = int16_t(strlen(text) * 12);
  oled.fillRect(cx - w / 2 - 2, 27, w + 3, 19, SSD1306_BLACK);
  oled.setTextSize(2);
  oled.setCursor(cx - w / 2, 29);
  oled.print(text);
  oled.fillRect(cx - 11, 46, 21, 9, SSD1306_BLACK);
  oled.setTextSize(1);
  oled.setCursor(cx - 9, 47); oled.print("RPM");
  // Dato adicional arriba a la izquierda y numero de pantalla a la derecha.
  if (s.slot[0] < FIELD_COUNT) {
    fieldText(d, s.slot[0], now, count, text, sizeof(text));
    oled.setCursor(0, 0); oled.print(text);
    oled.setCursor(0, 9); oled.print(FIELD_LABEL[s.slot[0]]);
  }
  oled.setCursor(110, 0); oled.printf("%u/3", index + 1);
}
void renderScreen(const Dashboard& d, uint8_t index, const ScreenConfig& s, uint32_t now) {
  uint8_t f[5];
  const uint8_t count = screenFields(s, f);
  char text[12];
  needleMoving = false;
  if (s.layout == LAYOUT_GAUGE) { drawGauge(d, s, index, now, count); return; }
  oled.setTextSize(1);
  if (s.layout == LAYOUT_ONE) {
    oled.setCursor(0, 0); oled.print(s.slot[0] < FIELD_COUNT ? FIELD_LABEL[s.slot[0]] : "-");
    oled.setCursor(110, 0); oled.printf("%u/3", index + 1);
    fieldText(d, s.slot[0], now, count, text, sizeof(text));
    printFit(text, 0, 22, 128, 4);
  } else if (s.layout == LAYOUT_TWO) {
    oled.setCursor(0, 0); oled.print(s.slot[0] < FIELD_COUNT ? FIELD_LABEL[s.slot[0]] : "-");
    oled.setCursor(110, 0); oled.printf("%u/3", index + 1);
    fieldText(d, s.slot[0], now, count, text, sizeof(text));
    printFit(text, 0, 10, 128, 3);
    oled.drawFastHLine(0, 36, 128, SSD1306_WHITE);
    oled.setTextSize(1);
    oled.setCursor(0, 40); oled.print(s.slot[1] < FIELD_COUNT ? FIELD_LABEL[s.slot[1]] : "-");
    fieldText(d, s.slot[1], now, count, text, sizeof(text));
    printFit(text, 0, 49, 128, 2);
  } else {
    oled.drawFastVLine(63, 0, 64, SSD1306_WHITE);
    oled.drawFastHLine(0, 32, 128, SSD1306_WHITE);
    for (uint8_t q = 0; q < 4; ++q) {
      const int16_t x = q % 2 ? 66 : 0, y = q < 2 ? 0 : 35;
      oled.setTextSize(1);
      oled.setCursor(x, y); oled.print(s.slot[q] < FIELD_COUNT ? FIELD_LABEL[s.slot[q]] : "-");
      fieldText(d, s.slot[q], now, count, text, sizeof(text));
      printFit(text, x, y + 11, 61, 2);
    }
  }
}
void render(const Dashboard& d) {
  const uint32_t now = millis();
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1); oled.setCursor(0, 0);
  if (!bluetoothActive.load()) {
    oled.println("MODO CONFIGURACION");
    oled.setCursor(0, 14); oled.print("WiFi "); oled.println(WIFI_AP_NAME);
    oled.setCursor(0, 26); oled.print("Clave "); oled.println(WIFI_AP_PASSWORD);
    oled.setCursor(0, 38); oled.println("http://192.168.4.1");
    oled.setCursor(0, 54); oled.println("Pagina: Conectar");
  } else if (d.link != Link::Ready) {
    oled.println("GOLF MK4 / OBD");
    oled.setCursor(0, 20);
    if (d.link == Link::Connecting) oled.println("Conectando Bluetooth");
    else if (d.link == Link::Initializing) oled.println("Detectando ECU...");
    else oled.println("Sin conexion OBD");
    oled.setCursor(0, 40); oled.println("ELM 327 + contacto ON");
    oled.setCursor(0, 56); oled.print(wifiOn ? "WiFi: 192.168.4.1" : "BOOT 3s: configurar");
  } else {
    ScreenConfig sc[SCREEN_COUNT];
    screensSnapshot(sc);
    renderScreen(d, d.page, sc[d.page < SCREEN_COUNT ? d.page : 0], now);
  }
  oled.display();
}

void startBluetooth() {
  if (bluetoothActive.load()) return;
  useBle = preferences.getBool("ble", true);
  const AdapterSettings a = adapterSnapshot();
  if (useBle) {
    ble.begin("GolfDashboard");
  } else {
    if (!elm.begin("GolfDashboard", true)) {
      Serial.println("No se pudo iniciar Bluetooth SPP.");
      return;
    }
    elm.setPin(a.pin, strlen(a.pin));
  }
  bluetoothActive.store(true);
  portENTER_CRITICAL(&guard); ++shared.revision; portEXIT_CRITICAL(&guard);
  if (xTaskCreatePinnedToCore(obdTask, "OBD", 8192, nullptr, 2, nullptr, 0) != pdPASS) {
    Serial.println("No se pudo crear tarea OBD.");
  }
  Serial.printf("Bluetooth %s encendido: buscando el ELM327 %s.\n", useBle ? "LE" : "clasico", a.name);
}
void stopWifi() {
  web.end();
  MDNS.end();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiOn = false;
  Serial.println("Wi-Fi apagado: modo solo pantalla (mantener BOOT 3 s para volver a configurar).");
}
void enterSetupMode() {
  preferences.putBool("soloPantalla", false);
  Serial.println("BOOT 3 s: volviendo al modo configuracion.");
  delay(200);
  ESP.restart();
}
void setup() {
  Serial.begin(115200);
  Serial.printf("\nGolf Dashboard: arranque por %s.\n", resetReasonText());
  preferences.begin("golfdash",false);
  calcLiters = preferences.getFloat("cil", 2.0f);
  calcEfficiency = preferences.getFloat("ve", 0.85f);
  defaultScreens(screens);
  if (preferences.getBytesLength("screens") == sizeof(screens)) {
    ScreenConfig stored[SCREEN_COUNT];
    preferences.getBytes("screens", stored, sizeof(stored));
    char text[96];
    formatScreens(stored, text, sizeof(text));
    if (parseScreens(text, stored)) for (uint8_t i = 0; i < SCREEN_COUNT; ++i) screens[i] = stored[i];
  }
  pinMode(PAGE_BUTTON_PIN, INPUT_PULLUP);
  Wire.begin(OLED_SDA, OLED_SCL, OLED_I2C_HZ);
  displayReady = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (!displayReady) Serial.println("OLED no iniciada: revisar 3V3, GND, SDA21, SCL22 y 0x3C/0x3D.");
  else render(snapshot());
  if (preferences.getBool("soloPantalla", false)) {
    Serial.println("Modo solo pantalla: directo al ELM327, sin Wi-Fi (mantener BOOT 3 s para configurar).");
    startBluetooth();
  } else {
    configureNetwork();
    wifiOn = true;
    Serial.println("Modo configuracion: Bluetooth apagado. Wi-Fi GolfDashboard, abrir http://192.168.4.1/ y pulsar Conectar.");
  }
}
void loop() {
  static uint32_t revision = UINT32_MAX, lastPaint = 0;
  static TickType_t lastWake = xTaskGetTickCount();
  static bool lastRaw = HIGH, stable = HIGH;
  static uint32_t buttonChangedAt = 0;
  uint32_t now = millis();
  static uint32_t lastHeapLog = 0;
  if (uint32_t(now - lastHeapLog) >= 10000) { lastHeapLog = now; logHeap("estado"); }
  bool raw = digitalRead(PAGE_BUTTON_PIN);
  if (raw != lastRaw) { lastRaw = raw; buttonChangedAt = now; }
  static uint32_t pressedAt = 0;
  if (raw != stable && uint32_t(now - buttonChangedAt) >= BUTTON_DEBOUNCE_MS) {
    stable = raw;
    if (stable == LOW) pressedAt = now;
    else if (pressedAt && uint32_t(now - pressedAt) < 1500) changePage();  // pulsacion corta
  }
  // Mantener BOOT 3 s con el programa funcionando: volver al modo configuracion.
  if (stable == LOW && pressedAt && uint32_t(now - pressedAt) >= 3000) { pressedAt = 0; enterSetupMode(); }
  // "Conectar" desde la pagina: se atiende aqui, fuera del servidor web.
  if (restartRequested.load()) { delay(1500); ESP.restart(); }
  if (bluetoothRequested.exchange(false)) {
    if (wifiOffRequested.load()) {
      preferences.putBool("soloPantalla", true);
      delay(1500);  // deja salir la respuesta de la pagina antes de apagar el Wi-Fi
      stopWifi();
    }
    startBluetooth();
  }
  // Alternativa sin boton, desde Monitor serie: enviar p.
  while (Serial.available()) {
    const int c = Serial.read();
    if (c == 'p' || c == 'P') changePage();
  }
  Dashboard d = snapshot();
  // Repinta solo por datos nuevos o para comprobar caducidad/estado.
  if (displayReady && (d.revision != revision || uint32_t(now - lastPaint) >= 250 || needleMoving)) {
    render(d); revision = d.revision; lastPaint = now;
  }
  vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(OLED_FRAME_MS));
}
