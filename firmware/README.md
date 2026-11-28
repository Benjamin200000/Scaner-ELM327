# Tablero Golf MK4/A4 con ESP32 y ELM327

Firmware de lectura para ESP32-WROOM-32 de 38 pines, OLED SSD1306 128×64 I2C y ELM327 Bluetooth LE o clasico (SPP). Incluye dos paginas en la misma OLED. Crea una red Wi-Fi local para el movil, no modifica mapas y no borra averias.

La compatibilidad fisica con el Golf, el adaptador y la disponibilidad de aceite requieren una prueba real. No hay hardware conectado en el entorno de compilacion. Un ELM327 BLE o Wi-Fi no sirve para este firmware.

## Wi-Fi local y configuracion desde el telefono (v3)

El ESP32 usa Bluetooth clasico para el ELM y Wi-Fi en modo punto de acceso para el telefono. No necesita router ni conexion a internet. No convierte un ELM BLE o Wi-Fi en uno Bluetooth SPP.

- Red: **GolfDashboard**.
- Clave inicial: **GolfOBD2026**. Se puede cambiar en Config.h antes de subir el programa.
- Direccion: **http://192.168.4.1/** (HTTP, no HTTPS). En iPhone, Mac y la mayoria de los equipos tambien funciona **http://golfdash.local/**.
- En Android/iPhone, mantener la conexion aunque aparezca el aviso de red sin internet. Si el navegador no abre, verificar que no haya cambiado a otra red o que una VPN impida acceder a la IP local.
- El panel se actualiza aproximadamente cada 500 ms; esa frecuencia no equivale a la frecuencia de las respuestas OBD.
- Permite elegir la pagina OLED y cambiar nombre Bluetooth, PIN o MAC del adaptador. La MAC opcional tiene prioridad sobre el nombre. Se requiere un ELM Bluetooth clasico SPP. Si el PIN se deja vacio, se conserva el actual.
- Los ajustes del adaptador se guardan como un bloque en Preferences/NVS y se conservan al apagar. Tras guardarlos se descarta la lectura anterior y se reconecta. Una busqueda Bluetooth ya en curso puede tardar varias decenas de segundos antes de aplicar el cambio.
- Si el ELM no aparece, tras dos busquedas fallidas (alrededor de 1 minuto) el ESP32 deja de buscar durante 5 minutos, para que el telefono pueda unirse a la red y corregir el nombre. Cada busqueda por nombre ocupa la radio hasta 32 s y comparte radio con el Wi-Fi: sin estas pausas el telefono podia no lograr unirse a GolfDashboard o el panel no cargaba. Guardar ajustes nuevos en el panel corta la espera y busca de inmediato.
- El PIN guardado no se devuelve al navegador. Las escrituras exigen un token de la pagina actual para impedir formularios de otros sitios. Cualquier persona con acceso a esta red local puede ver datos y configurar el adaptador; usar una clave Wi-Fi propia.

Datos adicionales implementados: temperatura de admision (010F), presion de admision en **bar absolutos** (010B), carga calculada (0104), posicion de acelerador (0111) y tension de la ECU (0142). No es tension medida directamente en los bornes de la bateria. Se comprueba el soporte antes de consultar y se muestra N/D cuando no esta disponible.

La seleccion de consultas extra empieza vacia. En el movil, marcar los datos deseados y pulsar **Aplicar seleccion**. El plan intercala como maximo una consulta lenta entre dos rapidas; entre consultas adicionales deja al menos un segundo y recorre los campos elegidos. Elegir muchos campos hace que cada uno se actualice con menor frecuencia. El boton **Priorizar latencia** quita estas consultas adicionales. Los datos extra aparecen con su edad y se marcan antiguos al caducar; no son lecturas nuevas si la casilla no esta seleccionada. Las temperaturas base de la pagina 1 conservan sus intervalos.

El Wi-Fi y Bluetooth del ESP32 comparten radio de 2,4 GHz. La implementacion separa las tareas y limita las consultas, pero la latencia real y el consumo con ambos activos requieren medicion fisica. Preferir un solo movil conectado. La red Wi-Fi no convierte en datos disponibles los que la ECU no expone.

### Si ChatGPT no descarga el ZIP

Se entrega tambien **GolfDashboardWiFi.ino**, un archivo unico que contiene los mismos componentes y la pagina web. Abrirlo como texto y copiar TODO en un sketch nuevo de Arduino IDE, guardar con nombre GolfDashboardWiFi y compilar con los mismos ajustes. No necesita las cabeceras separadas del paquete. La version `.txt` contiene exactamente el mismo codigo para copiarlo desde el visor del chat.

### iPhone y navegadores

- El panel usa un servidor web asincrono (ESPAsyncWebServer). El WebServer del core atendia una conexion a la vez y esperaba hasta 5 s a una conexion abierta sin pedido; Safari y Chrome abren conexiones asi por adelantado y el panel podia no cargar nunca. `tests/server-sim.cjs` reproduce ese caso.
- En el iPhone: Ajustes > Wi-Fi > GolfDashboard, clave GolfOBD2026. Aparece "Sin conexion a Internet": es normal, mantenerse conectado. Abrir Safari y escribir la direccion completa con `http://`.
- Si el telefono no logra unirse o el iPhone dice "contrasena incorrecta" con la clave correcta: es la busqueda Bluetooth ocupando la radio durante la verificacion de la clave. Esperar 2 minutos tras encender el ESP32 y reintentar. Al unirse un telefono, si el ELM aun no esta conectado, el ESP32 corta la busqueda Bluetooth en curso y la pausa hasta 2 minutos (o hasta guardar ajustes), porque comparte radio con el Wi-Fi.
- Si el iPhone tenia guardada la red con otra clave: Ajustes > Wi-Fi > (i) > Omitir esta red, y volver a unirse.
- La red acepta hasta 4 equipos a la vez.

### Editar el panel web

El panel esta en `web/panel.html`. Despues de editarlo, correr `python3 -I tools/generar-panel.py`: lo comprime (gzip) y lo incrusta en `GolfDashboard/WebUi.h` y en `GolfDashboardWiFi.ino`. Se sirve comprimido directo desde la flash (unos 3 KB en vez de 6,7 KB, sin copiarlo a la RAM). El workflow comprueba que lo incrustado coincida con `panel.html`. Abrir el panel corta una busqueda Bluetooth en curso si el ELM no esta conectado, para que la pagina llegue completa.

### Bluetooth LE (adaptadores compatibles con iPhone)

- El firmware habla con ELM327 **Bluetooth LE** (biblioteca NimBLE-Arduino; con la BLE del core el adaptador del usuario no conectaba) (los que funcionan con apps de iPhone: Vgate, Veepeak, LELink, clones "OBDII") y con los de **Bluetooth clasico** (SPP, solo Android). Se elige en la pagina; por defecto LE.
- El nombre por defecto es **OBDII**. En LE se busca por MAC, por nombre (sin distinguir mayusculas) o, si ninguno coincide, el adaptador mas cercano que anuncie un servicio ELM327 conocido (FFF0, FFE0, LELink, Nordic UART, 18F0). La pagina muestra los nombres BLE encontrados cerca.
- El identificador largo que muestra el iPhone para un dispositivo BLE no es su MAC; no copiarlo en el campo MAC. Tras la primera conexion, la MAC real se guarda sola.

### Modo configuracion y modo pantalla

- Al encender por primera vez (o tras mantener BOOT 3 s) arranca en **modo configuracion**: solo Wi-Fi GolfDashboard y la pagina, con el Bluetooth apagado del todo. La OLED muestra la red, la clave y la direccion.
- En la pagina: escribir el nombre (y PIN o MAC) del ELM327 y pulsar **Conectar al ELM327**. Recien ahi se enciende el Bluetooth.
- Con **Apagar el Wi-Fi al conectar** marcado, el Wi-Fi se apaga y queda solo la pantalla; ese modo se recuerda y en los proximos encendidos va directo al ELM sin Wi-Fi.
- Para volver a configurar: con el programa funcionando, **mantener BOOT 3 segundos**. Una pulsacion corta sigue cambiando la pagina de la OLED.

### Actualizar el firmware desde la pagina

- En la pagina, seccion **Actualizar firmware**: elegir `GolfDashboard-actualizacion.bin` (de `firmware/downloads/`) y pulsar el boton. La placa lo escribe en la otra particion de programa, verifica que llego completo y se reinicia con la version nueva; si algo falla, sigue con la actual.
- No usar la imagen completa de 4 MB: esa es para el cargador por USB (la pagina la rechaza).
- Requiere la tabla de particiones Minimal SPIFFS (dos programas de 1,9 MB). La primera vez con esta tabla hay que cargar por USB.

### Diagnostico

- Al arrancar, el Monitor serie (o "Ver mensajes de la placa" en el cargador web) indica el motivo: encendido, boton EN, CUELGUE o FALTA DE ENERGIA (brownout).
- Cada 10 s informa memoria libre, bloque mayor disponible, minimo historico, equipos conectados al Wi-Fi y estado del enlace; y cada vez que se pide la pagina.
- `http://192.168.4.1/diag` devuelve esos datos en una respuesta minima: si `/diag` carga y la pagina no, el problema no es la red.
- Tras conectar al ELM por nombre se guarda su MAC y las conexiones siguientes no escanean. Se puede borrar desde el panel.
- La potencia Wi-Fi se fija en 11 dBm para reducir picos de consumo con Wi-Fi y Bluetooth juntos.

### Datos disponibles

Ademas de RPM, velocidad, temperaturas, MAP, carga y acelerador: correccion corta y larga de combustible (PID 06/07), avance de encendido (0E), voltaje de las sondas O2 antes y despues del catalizador (14/15) y tension de bateria medida por el propio ELM327 (ATRV, no depende de la ECU). Se eligen en "Consultas adicionales".

Cada auto informa un subconjunto; `/diag` muestra el protocolo y los mapas de PIDs (`pids00`, `pids20`, `pids40`). Ejemplo, Golf 2.0 8V ME7.5 por K-Line (protocolo 4): informa MAP pero no MAF, sonda O2 de salto pero no banda ancha, y no informa temperatura de aceite ni tension de ECU. En autos sin MAF ni banda ancha, la pagina 2 de la OLED muestra correccion corta, sonda O2 y correccion larga en lugar de MAF/lambda/AFR.

**Caudal de aire (calculado)**: en autos sin sensor MAF por OBD-II se estima con la formula de densidad del aire: MAP (PID 0B), RPM (0C), temperatura de admision (0F), cilindrada y eficiencia volumetrica. Cilindrada (2,0 L por defecto) y eficiencia (85 % por defecto) se ajustan en la pagina, bajo "Consultas adicionales". Es una estimacion, no la lectura de un sensor; en la OLED aparece como "MAF CALC". Car Scanner muestra un valor equivalente cuando el auto no informa MAF.

Datos que algunos programas muestran del motor VAG (por ejemplo bloques de medicion: temperatura de aceite, tension de bateria vista por la ECU) no son OBD-II estandar y este firmware no los lee.

### Bloques de medicion VAG (experimental)

- En la pagina, seccion **Bloques de medicion VAG**: numero de bloque y **Leer bloque**. Muestra hasta 4 valores con su formula y, en "Ver comunicacion con la ECU", cada comando y respuesta.
- Por el ELM327 (solo K-Line KWP2000, protocolos 4 y 5) se prueban tres formas y se usa la primera que responda: A) la misma sesion OBD-II con pedidos al motor (`ATSH8110F1`, `21 XX`, y si hace falta `10 89`); B) inicio lento a la direccion VAG 01 sin exigir palabras clave estandar (`ATSH8101F1`, `ATIIA01`, `ATKW0`, `ATSP4`, `10 89`, `21 XX`); C) inicio rapido a la 01 (`ATSP5`). Despues vuelve a iniciar OBD-II desde cero. Solo servicios de lectura.
- Primera prueba en el Golf del usuario (solo la forma B, sin ATKW0): el ELM327 acepto la preparacion pero la ECU no respondio (`NO DATA`) a `10 89` ni a `21 04`. Si las tres formas fallan, lo mas probable es que esa ECU use KW1281 en la direccion 01, que el ELM327 no maneja (hace falta el cable KKL).
- Formulas de los valores: gmenounos/kw1281test (MIT), en `GolfDashboard/VagBlocks.h`, con pruebas en `tests/vag_blocks_test.cpp`.
- No probado con el auto: si la ECU no acepta la secuencia, el registro muestra en que paso fallo para ajustarla (por ejemplo con el registro de comunicacion de Car Scanner).

### Otros vehiculos (no solo VAG)

El firmware no depende de la marca: usa deteccion automatica de protocolo (`ATSP0`: CAN 11/29 bit, ISO 9141, KWP2000 y J1850) y solo datos OBD-II estandar (modo 01).

- En CAN, tras detectar el protocolo, pregunta solo a la computadora del motor (7E0, o 18DA10F1 en 29 bit). Asi la caja automatica u otras computadoras no responden encima, algo comun en camionetas Toyota, Ford, Mitsubishi o Nissan. Si el motor no contesta por esa direccion, vuelve a la consulta general.
- En los otros protocolos, si responden varias computadoras, se suman sus mapas de datos disponibles.
- El AFR calculado usa la relacion estequiometrica del combustible que informa la ECU (PID 51: gasolina 14,7; diesel 14,5; GLP 15,5; GNC 17,2; etanol 9,0). Si no lo informa, usa `STOICHIOMETRIC_AFR` de Config.h.
- Lo que la ECU no ofrece aparece como N/D. Muchos diesel no informan lambda de banda ancha ni temperatura de aceite por OBD-II estandar.
- Requiere un vehiculo con OBD-II/EOBD (en general gasolina desde 2001 y diesel desde 2004 en Europa; en Chile depende del mercado de origen del modelo).

## Pantallas de la OLED (3, configurables desde la pagina)

- En la pagina, seccion **Pantallas de la OLED**: para cada una de las 3 pantallas se elige el diseno y los datos en orden de prioridad. Disenos: apagada, 1 dato grande, 2 datos (el primero mas grande), 4 datos y **tacometro**.
- El **tacometro** muestra las RPM con aguja (escala 0-7000, zona roja desde 6000), el valor real en numeros y un dato chico arriba a la izquierda. La aguja se anima hacia la ultima lectura real en unos 0,3 s; es solo visual, el numero es la lectura.
- Se consultan primero los datos de la pantalla visible, en el orden elegido; los lentos (temperaturas, bateria, correccion larga) respetan un intervalo minimo. Los marcados en "Consultas adicionales" se intercalan de a uno.
- Una pulsacion corta de **BOOT** pasa a la siguiente pantalla encendida; tambien los botones Pantalla 1/2/3 de la pagina. Mantener BOOT 3 s vuelve al modo configuracion.
- Por defecto: pantalla 1 con RPM, velocidad, refrigerante y bateria; pantalla 2 con correccion corta, correccion larga, sonda O2 y avance; pantalla 3 con el tacometro.
- `tests/obd_codec_test.cpp` prueba el planificador y la configuracion. El dibujo se reviso con un simulador de la OLED en el computador (mismo codigo y fuente de Adafruit GFX); falta verlo en la pantalla real.

## Cableado

| OLED | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

Alimentar el ESP32 por USB desde el PC o desde un cargador USB de automovil regulado a 5 V. La toma del encendedor sin cargador entrega tension de bateria, no 5 V. No alimentar esta OLED a 5 V ni conectar los GPIO directamente a OBD. El ELM327 se conecta al OBD y se comunica por Bluetooth con el ESP32; no hay cables de senal entre ambos.

## Subir con Arduino IDE 2

1. Descargar Arduino IDE desde https://www.arduino.cc/en/software e instalarlo.
2. En Archivo > Preferencias > Gestor de URLs adicionales de tarjetas, agregar:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. En Gestor de placas, instalar **esp32 by Espressif Systems, version 3.3.4**. El codigo usa la API `BluetoothSerial.setPin(pin, longitud)` de esa version; no se ha comprobado con el core 2.x.
4. En el Gestor de bibliotecas, instalar **Adafruit SSD1306 2.5.15**, **Adafruit GFX Library 1.12.4** y su dependencia **Adafruit BusIO 1.17.4**, y ademas **ESP Async WebServer 3.12.1** y **Async TCP 3.5.0** (ambas de ESP32Async) y **NimBLE-Arduino 2.5.2** (de h2zero), para los ELM327 Bluetooth LE. Aceptar la instalacion de dependencias.
5. Descomprimir el paquete y abrir **GolfDashboard/GolfDashboard.ino**. Mantener juntos los archivos `.ino` y `.h` de esa carpeta.
6. En Herramientas, seleccionar **ESP32 Dev Module**, CPU **240 MHz**, Flash **4 MB**, Partition Scheme **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)** y Upload Speed **460800**. Seleccionar el puerto COM de la placa.
7. Conectar un cable USB de datos y pulsar **Verificar** y despues **Subir**. Si queda en `Connecting...`, mantener BOOT pulsado hasta que empiece la escritura y soltarlo. Si falla la carga, bajar Upload Speed a **115200**. La velocidad de carga USB no determina la velocidad OBD.
8. Abrir Monitor serie a **115200 baudios**. Si no aparece puerto COM, revisar cable y controlador CP2102 oficial: https://www.silabs.com/developer-tools/usb-to-uart-bridge-vcp-drivers
9. Conectar el ELM al Golf, poner contacto y dejarlo encendido. Desconectar el telefono del ELM para que no ocupe su unica conexion. El ESP32 intentara conectarse y detectar automaticamente el protocolo de la ECU. La primera deteccion puede tardar decenas de segundos.
10. Con el vehiculo detenido, comprobar RPM y refrigerante. La velocidad se verifica posteriormente con registro o un acompanante; el conductor no manipula el equipo en marcha.

## Nombre y PIN Bluetooth

En `GolfDashboard/Config.h`, el nombre inicial es `ELM 327`, incluidos el espacio y las mayusculas. Si el adaptador anuncia `OBDII`, `OBD2`, `ELM327` u otro nombre, cambiarlo por el nombre real y volver a subir.

El firmware proporciona PIN `1234` si el ELM lo solicita. No es una confirmacion del PIN de tu adaptador. Si no conecta, probar `0000` o el PIN del fabricante en `ELM_PIN`. Tener Bluetooth en el telefono sin haber escrito un PIN no identifica el tipo de radio ni su codigo.

Para evitar la busqueda por nombre se puede configurar su direccion MAC en los seis bytes `ELM_MAC` y poner `USE_ELM_MAC = true`. No habilitar esta opcion con la direccion de ejemplo en ceros. Solo usar la MAC del adaptador propio.
## Rapidez y significado de la pantalla

- En la pagina 1, RPM y velocidad se consultan alternadamente, con una unica solicitud en vuelo y sin pausa fija tras cada respuesta.
- En la pagina 1, refrigerante se consulta aproximadamente cada 1,5 s; aceite cada 4 s, solo si el mapa de PIDs lo admite. Como maximo se intercala una consulta lenta entre dos rapidas. En la pagina 2 las consultas principales son MAF/lambda disponibles. La seleccion movil puede intercalar otras consultas en cualquiera de las paginas.
- Se configura `ATAT2` (temporizacion adaptativa agresiva) con alternativa `ATAT1` si el adaptador no confirma el comando; `ATST20` fija 128 ms de espera ELM antes del ajuste adaptativo. No equivale a un retraso impuesto entre solicitudes ni garantiza 128 ms de extremo a extremo.
- La tarea OBD esta separada del renderizado OLED. I2C a 400 kHz y oportunidades de refresco cada 50 ms, hasta 20/s. Solo se repinta al recibir datos o para actualizar el estado de caducidad.
- No hay interpolacion ni suavizado que inventen lecturas o anadan retardo. La pantalla se actualiza con las respuestas reales de la ECU.
- `R:... V:... Hz` indica respuestas validas por segundo de RPM y velocidad, medidas en ventanas de unos 3 s. El monitor serie incluye tambien los milisegundos de la ultima consulta de cada una, no el retardo interno completo de la ECU.
- Ejemplo matematico, no medicion de este Golf: si el conjunto responde 8 consultas/s, no puede entregar 8 lecturas/s de cada parametro; las consultas se reparten y las temperaturas consumen parte del tiempo.
- `N/D`: el mapa de soporte declara el parametro no disponible. `--`: aun no hay una lectura o no se pudo determinar el soporte. `OLD`: lectura caducada, mas de 1,8 s en RPM/velocidad; 10 s en refrigerante; 15 s en aceite. Al perder la conexion se muestran mensajes de reconexion, no valores antiguos.

La temperatura de aceite usa **modo 01 PID 5C** (A−40 °C). No se deduce del refrigerante. Si solo esta disponible mediante funciones especificas VAG/cuadro, esta version no las implementa: se muestra N/D o -- segun la respuesta de soporte.

RPM usa PID 0C ((256A+B)/4), velocidad 0D (A km/h), refrigerante 05 (A−40 °C). El formato de velocidad tiene resolucion de 1 km/h porque asi lo define el PID estandar.

## Si hay fallos o lecturas lentas

- No conecta: verificar nombre exacto, Bluetooth clasico SPP, PIN, adaptador encendido y ausencia de otra conexion activa. Probar MAC si la busqueda por nombre es inestable.
- Pantalla negra: revisar 3,3 V, GND, SDA/SCL y probar direccion `0x3D` en Config.h. Confirmar que el controlador sea SSD1306 y no SH1106. Si el modulo no admite el bus rapido, bajar `OLED_I2C_HZ` a 100000; esto afecta al refresco de pantalla.
- `NO DATA` o reconexiones al consultar: en Config.h cambiar modo adaptativo a `ATAT1` y tiempo a `ATST32` (200 ms). Aumentar `FAST_STALE_MS` si la conexion es valida pero naturalmente lenta. Volver a compilar/subir y comparar Hz y estabilidad.
- La deteccion inicial usa ATSP0. No se fuerza CAN: un Golf que utilice ISO 9141 o KWP por K-Line tiene otros tiempos. Bluetooth mas rapido o mas consumo no elimina esa limitacion.
- Si se pierde el prompt `>`, hay desbordamiento de respuesta o caen consultas sucesivas, se reconecta para evitar mezclar respuestas tardias con la siguiente consulta.

No hay una frecuencia minima garantizada. La mejora debe medirse con este ELM y la ECU real. Un adaptador mas rapido puede ayudar, pero no cambia la frecuencia a la que la ECU ofrece cada dato.

## Validacion del codigo

El analizador tiene pruebas de conversiones, deteccion de PIDs, eco, respuestas incompletas, mensajes de error, MAF, lambda y rechazo de lambda solicitada. El planificador tiene pruebas de alternancia, prioridades de temperaturas, pagina oculta, parametros no disponibles y desbordamiento del reloj. Ejecutar desde la raiz del repositorio:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined firmware/tests/obd_codec_test.cpp -o /tmp/golf-obd-test
/tmp/golf-obd-test
```

Compilacion Arduino CLI equivalente al IDE:

```sh
arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs,FlashSize=4M,CPUFreq=240,FlashMode=dio,FlashFreq=40 firmware/GolfDashboard
```

La compilacion y las pruebas de analisis no demuestran funcionamiento fisico de Bluetooth, pantalla o parametros del Golf. No se ha probado contra la ECU real. No se ha publicado ni enviado el codigo a servicios externos.
