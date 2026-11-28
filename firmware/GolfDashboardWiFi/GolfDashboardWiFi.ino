// GOLF DASHBOARD Wi-Fi v3 - archivo unico para copiar en Arduino IDE.
// ESP32-WROOM-32, core Espressif 3.3.4, particion Minimal SPIFFS (1.9MB APP with OTA).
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
#if !defined(CONFIG_BT_SPP_ENABLED)
#error "Usar ESP32 Dev Module (WROOM-32), no S3/C3"
#endif
// --- panel web: generado por tools/generar-panel.py desde web/panel.html; no editar a mano ---
static const uint8_t WEB_UI_GZ[] PROGMEM = {
  0x1f,0x8b,0x08,0x00,0x00,0x00,0x00,0x00,0x02,0xff,0xb5,0x5b,0x4b,0x6f,0x1b,0xc7,0x96,0xde,0xfb,0x57,
  0x74,0x18,0xdc,0x34,0x7b,0x44,0xb5,0x48,0x3d,0x1c,0x87,0x54,0xcb,0x90,0x64,0x39,0x0e,0x20,0xdb,0x1a,
  0xcb,0xf1,0x5c,0xc0,0x10,0x06,0xc5,0xee,0x22,0x59,0x51,0xb3,0xbb,0x6f,0x3f,0x28,0x29,0x34,0x81,0xfb,
  0x23,0x06,0x98,0xb5,0x37,0x03,0x64,0x11,0xe0,0x0e,0xb2,0x18,0x60,0x66,0x17,0xed,0xe7,0x47,0xdc,0x5f,
  0x32,0xdf,0x39,0x55,0xfd,0x20,0x25,0x4a,0xce,0x05,0x66,0x61,0xb1,0x1f,0x55,0xa7,0xea,0xbc,0xbe,0xf3,
  0xa8,0xf6,0xfe,0x57,0x41,0xec,0xe7,0x37,0x89,0xb4,0x26,0xf9,0x34,0x3c,0x78,0xb2,0x4f,0x3f,0x56,0x28,
  0xa2,0xb1,0xd7,0x92,0x59,0xeb,0x60,0x7f,0x2a,0x73,0x61,0xf9,0x13,0x91,0x66,0x32,0xf7,0x5a,0x45,0x3e,
  0xda,0x7c,0x56,0x3e,0x8d,0xc4,0x54,0x7a,0xad,0x99,0x92,0x57,0x49,0x9c,0xe6,0x2d,0xcb,0x8f,0xa3,0x5c,
  0x46,0x18,0x75,0xa5,0x82,0x7c,0xe2,0x05,0x72,0xa6,0x7c,0xb9,0xc9,0x37,0x1d,0x15,0xa9,0x5c,0x89,0x70,
  0x33,0xf3,0x45,0x28,0xbd,0x5e,0x0b,0x2b,0xe5,0x2a,0x0f,0xe5,0xc1,0xf7,0x71,0x38,0xb2,0x5e,0x88,0x6c,
  0x32,0x8c,0x45,0x1a,0xec,0x6f,0xe9,0xa7,0xfb,0x59,0x7e,0x83,0x9f,0x27,0xfd,0x34,0x8e,0xf3,0xb9,0x1f,
  0x87,0x71,0x8a,0xa9,0x13,0x39,0x95,0xfd,0x40,0xa4,0x97,0x8b,0x61,0x1c,0xdc,0xcc,0x47,0x58,0xaf,0xdf,
  0x7b,0x9a,0x5c,0x5b,0xd9,0x4d,0x96,0xcb,0xe9,0x66,0xa1,0x06,0x43,0xe1,0x5f,0x8e,0xd3,0xb8,0x88,0x82,
  0xfe,0xd7,0xbd,0x6e,0x6f,0xaf,0x17,0x0c,0x78,0x76,0xff,0x6b,0x29,0x47,0x3b,0xa3,0xe1,0x60,0x2a,0xae,
  0xf5,0x96,0xfa,0xdf,0x3e,0xed,0x26,0xd7,0xb8,0x4f,0xc7,0x2a,0xea,0x8b,0x22,0x8f,0x07,0x89,0x08,0x02,
  0x15,0x8d,0x99,0xe6,0x62,0xd2,0xe3,0x05,0x36,0x33,0xf5,0xb3,0xec,0x6f,0xef,0xe2,0xc9,0xb0,0xc8,0xf3,
  0x38,0x02,0x2b,0x49,0x91,0xeb,0xc5,0x55,0x34,0x91,0xa9,0xca,0x07,0xc3,0x38,0x0d,0x64,0xba,0x99,0x8a,
  0x40,0x15,0x59,0xff,0x19,0xc8,0x56,0xa4,0x68,0x0d,0xfd,0xba,0xdf,0xa3,0x9d,0xc6,0xa1,0x0a,0xac,0xaf,
  0xf7,0xba,0x4f,0xbb,0xdf,0x3e,0x33,0x14,0xe7,0xcd,0x4d,0x6f,0xef,0xec,0xfa,0xcf,0x7a,0x66,0xd3,0x57,
  0x13,0x95,0xcb,0x81,0x5f,0xa4,0x19,0x6e,0x92,0x58,0x41,0xbe,0xe9,0x22,0x93,0xa1,0xf4,0xbf,0x78,0x03,
  0x74,0xbd,0x24,0x94,0xef,0xb6,0x77,0x76,0xba,0x4b,0xf4,0xd7,0x6d,0xaf,0x94,0x0d,0x78,0xb7,0xca,0x7f,
  0xdd,0x86,0x00,0x7b,0xdd,0xee,0x9f,0x16,0x6e,0xe6,0xa7,0x52,0x46,0x73,0x33,0x96,0xf8,0xb5,0xba,0x0b,
  0x2d,0xa3,0x47,0xd6,0xad,0x29,0x7d,0xb7,0x07,0x42,0xe3,0x54,0x05,0xf3,0x40,0x65,0x49,0x28,0x6e,0xfa,
  0x74,0x33,0xa0,0x3f,0x9b,0x50,0x2c,0x9e,0xe4,0x72,0x13,0x53,0x8b,0x69,0x94,0xf5,0x53,0x99,0x48,0x91,
  0xb7,0xb7,0x3b,0x53,0x15,0x81,0x44,0xbb,0xdb,0xe9,0x8d,0x52,0xc7,0x19,0x8c,0x45,0xc2,0xcb,0x2f,0x5c,
  0x1f,0x96,0xd4,0xc9,0x20,0x24,0xb5,0x22,0xdc,0x9e,0xd8,0xde,0xdd,0xd9,0x5e,0x91,0x56,0x6f,0xbb,0xa9,
  0xaf,0xdd,0xda,0x26,0x0c,0x2f,0xee,0x4c,0x84,0x85,0x6c,0x18,0xc3,0x0e,0x4d,0xe0,0xdb,0x2b,0xa9,0xc6,
  0x93,0xbc,0x3f,0x8c,0xc3,0x60,0x10,0xcf,0x64,0x3a,0x0a,0xe3,0xab,0xcd,0xab,0x14,0x1b,0x11,0xd1,0xcd,
  0x15,0x54,0x23,0x17,0x6e,0x01,0xcb,0xef,0xb8,0x62,0x2c,0x3b,0xd9,0x54,0x84,0xe1,0xdc,0x98,0xe3,0x70,
  0xcf,0xdf,0x09,0xf6,0x06,0x35,0xd5,0xde,0x0e,0x6d,0x7d,0x28,0x82,0x72,0xc4,0x68,0xe4,0xfb,0xcf,0x76,
  0x16,0x6e,0x1a,0x5f,0x55,0x62,0x19,0x85,0xf2,0x9a,0x19,0x25,0xb5,0xd2,0x8d,0x5e,0x8d,0xfe,0x2c,0x42,
  0x31,0x94,0x61,0x35,0x72,0x18,0xc6,0xfe,0xe5,0xe0,0x1e,0xad,0x7c,0x24,0x6f,0xf7,0xe0,0x4b,0xfe,0xe5,
  0x30,0xbe,0xbe,0x98,0x6b,0x0d,0x6c,0x93,0x9d,0x4e,0x34,0x3b,0x7c,0x0d,0x6e,0x72,0x05,0x67,0xdd,0x14,
  0xa1,0x1a,0x47,0xfd,0xa9,0x0a,0x82,0x50,0x2e,0xbe,0x9e,0x66,0xe3,0x39,0x6b,0x6f,0x33,0x4b,0x84,0x2f,
  0xfb,0x49,0x2a,0x79,0x0b,0x0b,0x51,0x6e,0x5b,0x3c,0x0b,0xba,0xa3,0xd1,0xe2,0xc9,0xfe,0x96,0xf6,0xe1,
  0xfd,0x49,0xef,0x8e,0x93,0xe3,0xd1,0x7e,0x62,0xa9,0xc0,0x6b,0x65,0xb9,0xc8,0x0b,0xe0,0xcc,0x71,0x1c,
  0x41,0x5f,0x22,0x0a,0x62,0x4b,0x84,0xd6,0xc9,0xf9,0xd9,0xce,0xb6,0xeb,0xba,0xfb,0x5b,0x09,0x80,0x22,
  0xb1,0xfc,0x50,0x64,0x99,0xd7,0x82,0x24,0x80,0x3d,0xda,0x69,0xac,0x38,0xf2,0x43,0xe5,0x5f,0x82,0x84,
  0xcc,0xcf,0x20,0xde,0x76,0xd7,0x69,0x1d,0x9c,0x89,0x28,0x87,0x90,0x85,0xd5,0xdb,0xdf,0xd2,0xe3,0xd6,
  0x8f,0xef,0x35,0xc7,0x6f,0x3f,0x3e,0x7e,0xbb,0x39,0x7e,0xa7,0x1e,0xcf,0x7b,0x0c,0xd4,0xac,0xdc,0x25,
  0x59,0x6d,0x8b,0x99,0x23,0x3b,0x24,0x0c,0xdd,0xc2,0x5b,0x40,0x9a,0x36,0x48,0x2c,0x50,0x91,0xc9,0xac,
  0x40,0x02,0x6c,0xad,0xb7,0xa7,0x27,0x2f,0x40,0x10,0x42,0x39,0x38,0x09,0xe5,0xf8,0xf6,0x57,0x4b,0x86,
  0x16,0x34,0x29,0x6f,0xff,0x33,0xb6,0x6e,0xac,0x30,0xc6,0x40,0x91,0xc7,0x3c,0xdc,0x17,0x81,0xb0,0x12,
  0x43,0xa0,0x63,0x49,0xec,0x14,0xd6,0x1c,0xd1,0xab,0x24,0x55,0x31,0x16,0x17,0x41,0x9f,0xe6,0xe3,0x6e,
  0x2a,0xd3,0xd8,0x92,0x99,0xb9,0x8b,0x7c,0x95,0x40,0xb8,0x37,0x74,0xfb,0x97,0x42,0x5a,0xd3,0xdb,0xcf,
  0x99,0x95,0xc9,0x71,0xa1,0x20,0xf5,0x4c,0x5a,0xc2,0xcf,0x0b,0x68,0xfb,0x67,0xe1,0x5a,0x27,0xa1,0x95,
  0x0b,0xff,0xf6,0x37,0xe0,0x3c,0x28,0x4c,0x0b,0x99,0xe5,0xa9,0xb0,0x68,0xc3,0xef,0xce,0x5e,0x13,0xd0,
  0x5b,0x62,0x5c,0xfc,0x24,0x40,0xab,0x88,0x78,0x6b,0x08,0x11,0xca,0x87,0xee,0xd2,0x54,0x0d,0x05,0xeb,
  0x8d,0x45,0xc2,0x2a,0x66,0x80,0xa8,0xe5,0x60,0xe4,0xcb,0x66,0xd8,0xd2,0x37,0xad,0x86,0xb4,0xc5,0x4c,
  0x9e,0xeb,0x19,0x6d,0x08,0xfc,0xfb,0x02,0x32,0x14,0x69,0xc5,0x70,0xd6,0x90,0x7b,0x29,0xd0,0x27,0x4d,
  0xd1,0xc2,0x90,0xb2,0x22,0xcc,0xb1,0x53,0x78,0xb7,0x8f,0x87,0x88,0x37,0x99,0x91,0xed,0x6b,0x91,0xfa,
  0xb7,0x9f,0x21,0x4e,0x66,0xff,0x2f,0x85,0x92,0x29,0xc6,0xc1,0xd2,0x07,0xcc,0x7e,0x82,0x1d,0x08,0x32,
  0x3f,0x78,0x0d,0x54,0xe7,0x5a,0xc7,0x24,0x6a,0xe6,0x4e,0x5e,0x13,0xff,0x7e,0x3c,0x4d,0x44,0x9a,0x4b,
  0x12,0x60,0xae,0x80,0x4b,0x31,0xa4,0x0e,0x6b,0x3d,0x7d,0xdd,0xb1,0x44,0x06,0xad,0x11,0x59,0x56,0x96,
  0x34,0xb2,0xad,0x65,0x1a,0x91,0xa4,0x92,0x18,0x32,0xe2,0x57,0x21,0x02,0x65,0xac,0xe5,0xa4,0x1d,0x81,
  0x57,0xc8,0xde,0xc4,0xb9,0x6c,0x95,0x86,0x04,0x2c,0x68,0x1d,0x98,0x21,0x4b,0x1e,0xc0,0x9e,0x7e,0x70,
  0xac,0x42,0x15,0x05,0x29,0xed,0xb1,0x7d,0xea,0x58,0xfb,0xec,0xdd,0xda,0xee,0x54,0xd8,0x32,0xf2,0x8d,
  0x8a,0xe9,0x50,0xa6,0x2d,0x0b,0xf1,0x31,0xf1,0x5a,0x5d,0xb7,0xd7,0xb2,0x00,0x9b,0x74,0xb5,0x87,0x2b,
  0x71,0xed,0xb5,0x9e,0xb5,0x2c,0x06,0x38,0xaf,0xb5,0xed,0x76,0x69,0x20,0x9c,0xd6,0x84,0xf0,0xfe,0x9e,
  0x9c,0xd2,0x0e,0xf4,0x7a,0x66,0xd9,0x93,0x11,0xc4,0x2a,0x61,0x4b,0xc2,0x9a,0x11,0x22,0xdf,0xfe,0x92,
  0xa7,0x24,0xb7,0xf6,0x9f,0x96,0xf6,0x30,0x93,0xab,0x5b,0xe0,0x75,0xf7,0xba,0x66,0xd9,0x5e,0xaf,0x5b,
  0x2d,0xfc,0x6c,0xef,0xc1,0x75,0x1f,0x37,0x98,0x63,0x11,0xfa,0x4d,0x6b,0x81,0x96,0x43,0xbf,0x08,0xe3,
  0x25,0x27,0xdd,0x67,0xfc,0x85,0x83,0xc1,0x85,0x8a,0x00,0x6a,0x86,0xc7,0x08,0x95,0x92,0x47,0xd1,0x60,
  0x41,0x4e,0x00,0x63,0x31,0x2e,0x09,0x60,0xcb,0xd4,0xed,0x6f,0x11,0x6b,0x18,0xd0,0x06,0x0b,0x8b,0xd3,
  0x4e,0xe5,0x02,0x37,0x34,0x86,0x42,0x13,0x4c,0x28,0x2f,0x60,0x1b,0x34,0x8c,0xa8,0x0d,0xc8,0xdf,0x8a,
  0x48,0xe0,0x27,0x57,0x53,0xe1,0x13,0x8d,0x8e,0x15,0xc5,0x34,0x9e,0x88,0xe8,0xb1,0x64,0x0c,0x19,0x4c,
  0x3c,0x4e,0x61,0x03,0x7a,0x5f,0x95,0xbf,0x68,0x4b,0x58,0x75,0x97,0x8a,0x5f,0x3f,0x94,0x22,0x3d,0xe1,
  0x31,0xc4,0xf2,0x3f,0x17,0x2a,0x07,0xc7,0x79,0x1c,0x60,0x67,0x6d,0x8d,0x00,0x3f,0xe3,0xc1,0x4c,0x22,
  0x00,0x10,0x16,0x38,0x8f,0x79,0xcc,0x61,0x20,0x92,0x1c,0xdc,0xa7,0xd6,0x11,0xb4,0x91,0x23,0xe1,0x9a,
  0x68,0x7f,0xb9,0xcf,0xe8,0x8c,0x86,0xb5,0x2e,0x28,0x80,0xc6,0x2d,0x93,0x07,0x0e,0xf3,0x4a,0x9f,0x30,
  0x32,0x8e,0x2f,0x32,0x38,0xa8,0x69,0x5a,0xa7,0x27,0x56,0x7b,0x54,0x44,0xec,0x93,0x0c,0x21,0xea,0x6c,
  0x02,0xd4,0x77,0x56,0xec,0xeb,0x8b,0x56,0xe8,0xb6,0x9a,0x94,0xfd,0x10,0x2e,0x45,0xf0,0xd3,0x46,0xfe,
  0x12,0x5b,0x87,0xf0,0x8a,0x58,0x05,0x35,0xe1,0xda,0xcb,0x46,0x94,0x07,0x18,0xa7,0x1a,0xc5,0xe9,0x54,
  0xbb,0x4b,0x1c,0x8d,0xd4,0xb8,0x62,0xf1,0x4d,0x3c,0x1d,0xc2,0x2a,0x1a,0xb6,0x4c,0xcb,0xb3,0xd9,0xc2,
  0x6b,0xc7,0xc8,0x6c,0x5b,0x4f,0x77,0x5a,0x56,0x2a,0x01,0x20,0x29,0x58,0x5c,0xd9,0xff,0xeb,0xc3,0x63,
  0x2b,0x4e,0x34,0xf2,0x34,0x89,0xc0,0x16,0x5a,0x16,0x42,0xb3,0x2f,0x27,0x48,0x17,0x64,0xea,0xb5,0x0e,
  0x0f,0xfb,0x47,0x47,0xfd,0xe3,0xe3,0xfe,0x8b,0x17,0xfd,0x93,0x93,0xfe,0xcb,0x97,0x4b,0x6b,0xf4,0xbe,
  0xbd,0xe3,0x7a,0x67,0x3f,0xbc,0x69,0x52,0x4c,0x54,0x54,0xfa,0x58,0x02,0x45,0x5d,0x21,0x0e,0x2c,0x53,
  0x78,0xba,0xb2,0xe0,0x07,0x40,0xfa,0xaf,0x71,0x9f,0x84,0x9f,0xc9,0x74,0x06,0x2b,0x21,0xa3,0x65,0x84,
  0xba,0xe3,0x6e,0xa5,0x2f,0x35,0xac,0x87,0x04,0x76,0xaf,0x96,0xca,0x64,0x42,0x47,0x3d,0xd2,0x01,0xd4,
  0x73,0x98,0x88,0xb1,0x5e,0xe1,0x5f,0xd4,0xe6,0x4b,0x45,0xb8,0xea,0xeb,0x20,0x9f,0x52,0xd8,0xc8,0xf0,
  0xc3,0xda,0x0a,0xeb,0x68,0x06,0xfb,0x15,0x29,0xc3,0x0a,0x30,0xd9,0x62,0x17,0xc2,0xcb,0xdb,0xcf,0x48,
  0x61,0x44,0x1f,0x9c,0x51,0x79,0x81,0x17,0x47,0x6f,0xdf,0xbe,0xb7,0x76,0xac,0xcc,0xf9,0x42,0x84,0xc0,
  0xb2,0xb4,0xee,0x49,0x38,0x25,0x87,0x39,0x2e,0x37,0x21,0x18,0xb9,0x77,0xb6,0xbf,0xad,0x59,0x4c,0x0e,
  0x7e,0x84,0x6d,0x92,0x06,0x67,0x40,0x10,0x78,0x0f,0xc1,0x7c,0xd4,0x08,0xac,0xd8,0x32,0xd9,0x06,0x98,
  0x8a,0xd8,0x4a,0x38,0x52,0x92,0x5a,0xc6,0x2c,0x2d,0x40,0x48,0xc4,0xa1,0xd4,0x44,0x4c,0xd7,0x22,0x7a,
  0xc3,0xdb,0xff,0xce,0x10,0x19,0x40,0xad,0x36,0xd9,0x04,0xf7,0x12,0x31,0x96,0xe1,0x0a,0x9a,0x50,0x9c,
  0x0b,0xf8,0x32,0xd2,0x39,0x01,0x45,0x65,0xe4,0x42,0x99,0x8e,0x10,0xf7,0xfb,0xed,0x51,0x18,0x83,0x2a,
  0x0f,0x9f,0x4a,0x8a,0x75,0x84,0x56,0x1f,0x0e,0xbf,0xb7,0xda,0xf2,0x1a,0xb0,0x84,0xe0,0x4f,0x52,0x75,
  0x4c,0xec,0x7b,0xc1,0xf9,0x43,0x92,0xc6,0x89,0xd2,0x79,0xc4,0x87,0x38,0xbc,0xcc,0xae,0x90,0xd8,0x44,
  0x1c,0xb6,0x22,0x8d,0x7e,0x14,0xa3,0x52,0xeb,0xed,0xd1,0x8b,0xcd,0x1f,0x7e,0x20,0xf9,0xdf,0x7e,0x8e,
  0xb0,0xc3,0x0e,0x85,0xbe,0x98,0xd8,0x5e,0x81,0x4e,0x42,0x3d,0x83,0x63,0xd6,0x49,0x44,0xba,0x7c,0x7d,
  0xf2,0xad,0xbb,0x47,0x23,0x87,0xbc,0x3d,0x6b,0xdb,0xca,0x0a,0x14,0x2c,0x16,0xa4,0x01,0xd5,0x01,0x3a,
  0x41,0x0b,0x49,0x29,0x32,0x17,0x15,0xdd,0x48,0x5f,0xef,0xfa,0x66,0x85,0x6e,0x47,0x27,0x29,0xbb,0x1a,
  0x64,0xa3,0xcc,0x0c,0x6a,0xe0,0x6d,0xe6,0x5a,0xe7,0x6c,0x3d,0x1a,0x52,0x07,0xb0,0x21,0x98,0x14,0x60,
  0x35,0xce,0x2a,0xe1,0x35,0x43,0x31,0xa7,0x4f,0xee,0x7d,0xc1,0xb4,0x11,0xb2,0xc4,0xf8,0x88,0xb2,0xe6,
  0x7b,0x03,0x57,0x19,0xb7,0xb6,0xf7,0xf6,0xea,0x80,0xb9,0x12,0xb6,0x9e,0x72,0xd8,0x7a,0xd8,0x18,0x53,
  0x29,0x82,0x0f,0x62,0x4c,0x96,0x78,0x2a,0x21,0x11,0x2d,0xa6,0xe5,0x40,0x55,0x46,0x02,0x6c,0xe8,0x6d,
  0x91,0x57,0x91,0x20,0x40,0xd1,0xad,0xc2,0x0c,0x81,0xac,0x98,0x22,0x45,0xb9,0x39,0xf8,0x80,0xf9,0x50,
  0x0c,0x2a,0x0c,0x5f,0x07,0x1a,0x86,0x55,0xc8,0xec,0xe4,0xf8,0x47,0x18,0x8d,0x19,0xa5,0xe3,0x5e,0x49,
  0xf0,0x34,0x26,0xa4,0x2b,0x63,0xce,0x56,0x45,0x73,0x4d,0x6c,0x28,0xd3,0x97,0xd4,0x1a,0xa9,0x74,0x7a,
  0x25,0x52,0xb9,0x9c,0xa7,0x62,0x0c,0x25,0xf7,0x55,0x6e,0xbf,0x59,0x25,0x3c,0x84,0x80,0xee,0x50,0x45,
  0x34,0xde,0x6a,0xeb,0x00,0x88,0x80,0x48,0xf6,0x46,0x79,0x54,0x48,0x1d,0x04,0xa8,0x7b,0xd7,0x7a,0x7d,
  0xe4,0x40,0x99,0x04,0x10,0xe3,0xd8,0x1a,0xe9,0xac,0x96,0x40,0x01,0xc8,0x25,0xac,0x4c,0x8d,0x61,0x44,
  0x86,0x2d,0xa0,0x82,0x36,0x05,0xbd,0x88,0x56,0x67,0x13,0x88,0x46,0x2a,0x94,0x1a,0x84,0x46,0x57,0x2d,
  0x8c,0xf2,0x65,0x92,0x7b,0x2d,0xda,0x05,0x78,0x86,0xed,0x8f,0x11,0xd4,0x33,0xf3,0x3e,0x29,0x13,0x91,
  0x6e,0xb7,0x11,0x56,0x96,0x15,0x4a,0x15,0x2e,0x47,0x0b,0x33,0xf5,0x31,0xe5,0x16,0x09,0xec,0x4c,0xbe,
  0xbc,0x22,0xed,0xde,0x2f,0xba,0xbb,0x91,0x58,0x07,0x26,0xd4,0x55,0x08,0x29,0x31,0x2d,0x5d,0x96,0x44,
  0x8d,0x9c,0xe5,0x9d,0x0c,0x60,0xcc,0xc8,0x53,0x20,0x0f,0xc4,0x4d,0x6a,0x03,0x44,0x32,0x77,0x81,0x54,
  0x67,0x0d,0xb4,0xa1,0x5a,0x60,0x48,0xc0,0x36,0x04,0xb0,0x16,0x64,0xef,0xd6,0xe1,0xcb,0x77,0x94,0x8f,
  0xd4,0x19,0x0e,0x49,0x92,0xb2,0x93,0x54,0x8e,0x50,0x9d,0x72,0x16,0xa7,0xc3,0x1f,0x9c,0x68,0x18,0x22,
  0x7b,0x79,0xb3,0xf5,0x82,0xb1,0x00,0x45,0x9f,0x1a,0x51,0x5e,0xe7,0xa3,0x86,0x70,0xad,0x37,0x31,0xe1,
  0xaf,0x4a,0x8a,0x50,0x97,0x13,0xb9,0x0c,0x6f,0x7f,0x41,0xf1,0x1a,0x1b,0x5c,0x0f,0x0a,0x5f,0xd5,0xb9,
  0x0c,0x6c,0xc8,0x4f,0x55,0x92,0x1f,0x3c,0x81,0x9a,0x91,0x9b,0x5c,0xca,0xc8,0xb3,0xed,0x01,0xc5,0x9d,
  0xdc,0xe2,0xaa,0xc8,0x0b,0x62,0xbf,0x20,0x84,0x72,0x61,0xfd,0xe9,0xcd,0xb9,0xd4,0x09,0x56,0xdb,0xfe,
  0x9a,0x5f,0xdb,0x4e,0x87,0xd3,0xa0,0xf5,0xc3,0x74,0x96,0x64,0x3b,0x03,0x5a,0x61,0x58,0x64,0x37,0x1e,
  0x4c,0x27,0x93,0x65,0xa3,0x09,0x15,0x75,0x60,0x9e,0xa4,0xa8,0x61,0x6e,0x0e,0x73,0xaf,0x3b,0x78,0xa2,
  0x37,0x40,0xe1,0x3c,0xf3,0x3e,0xda,0x00,0x23,0xbb,0x63,0x7f,0x28,0x13,0x25,0x5c,0xbf,0x93,0xa3,0x54,
  0x8d,0x01,0x31,0x90,0x30,0x6e,0x0f,0x7d,0xa9,0xf8,0xe2,0xf5,0xe1,0x4b,0xfc,0x3d,0x15,0xd3,0x21,0x40,
  0x9c,0xc0,0x16,0x3f,0xe7,0x3d,0x3c,0x7a,0xdf,0xc8,0x00,0x45,0x30,0x55,0x6c,0x9e,0x78,0x7e,0x56,0x66,
  0x8f,0xd5,0xc3,0x52,0x2b,0x02,0x6f,0x8f,0x09,0x00,0x2b,0xa5,0xd0,0x93,0xb3,0x38,0x33,0x00,0x8e,0x70,
  0x1d,0x82,0x22,0xd2,0x31,0x26,0x6f,0xb0,0x0f,0x0e,0x4d,0xf3,0xe2,0x34,0x2d,0x21,0xd3,0x8f,0x53,0xed,
  0x40,0x70,0x26,0xb0,0x9f,0x2b,0x68,0x6f,0x65,0x48,0xc8,0xcb,0xdc,0x19,0x72,0x38,0x13,0x91,0xcf,0x69,
  0x2e,0xf4,0x2f,0x23,0x30,0x13,0xe3,0xe9,0x39,0x74,0x88,0x42,0x74,0xdb,0x22,0xde,0x33,0x9d,0xf5,0x8a,
  0x9c,0x0d,0x58,0xef,0xa5,0x1a,0x10,0xc8,0x2c,0x29,0x6e,0x7f,0xb9,0x6f,0xcc,0x11,0xac,0x3f,0xbd,0xfd,
  0x15,0x81,0xdc,0x08,0x89,0x82,0x89,0x2c,0xe3,0xac,0xc3,0xac,0x2f,0xc5,0x8f,0x76,0x65,0x99,0x8e,0x7d,
  0x51,0xea,0x87,0x3a,0x26,0xa4,0x9f,0x34,0x99,0x62,0xc6,0xe5,0x74,0x6b,0x82,0x9f,0xdf,0xff,0x76,0x5c,
  0xfd,0x1d,0x6f,0x65,0xf8,0xfb,0xbf,0xff,0x53,0x3d,0x30,0x56,0x8f,0xab,0x3f,0x99,0x7f,0x1f,0x1a,0xd7,
  0xbf,0xff,0xcd,0x30,0x75,0xf6,0xfa,0xdc,0xbc,0x2a,0xff,0x11,0x25,0xac,0x4b,0x69,0x29,0xb9,0x23,0x74,
  0x9b,0x65,0x54,0xeb,0xe7,0xce,0x7c,0xad,0xe5,0xc1,0x55,0x6d,0xc7,0xcd,0x61,0x80,0xc7,0xa6,0xe1,0x99,
  0x2f,0x9e,0x88,0xec,0x26,0xf2,0xad,0x8a,0xce,0x58,0xe6,0xef,0xc9,0xea,0xdb,0xce,0x5c,0x8d,0xda,0x5f,
  0xb1,0x07,0x38,0x73,0xcd,0x5e,0xea,0x89,0x2b,0xa1,0x72,0x6b,0x24,0x73,0x7f,0xd2,0xb6,0xb7,0x44,0xa2,
  0xb6,0x78,0x80,0xdd,0x99,0x03,0xc7,0x27,0xb2,0x6f,0x47,0xf1,0x66,0x86,0xc5,0xa0,0x2d,0xf2,0x43,0x11,
  0xf6,0x0f,0x87,0x50,0xf7,0x39,0x5f,0xbb,0x28,0x2b,0x64,0x5c,0xe4,0xed,0xdd,0x6e,0xb7,0xeb,0x2c,0x9c,
  0x01,0x2d,0x90,0xba,0xf1,0xa5,0x93,0x4f,0x10,0xd1,0xac,0x93,0x34,0xa5,0x6d,0x9e,0x2b,0xaa,0x30,0xd8,
  0x7a,0x06,0xf0,0x76,0x8e,0xb9,0x0c,0xab,0x3a,0x9d,0x82,0xe3,0x68,0xb7,0xd4,0x7b,0x49,0x99,0x9f,0xb6,
  0xb3,0x80,0xb3,0x14,0x69,0xa4,0x5d,0xf6,0x0e,0x57,0x49,0x9c,0xe5,0xed,0x22,0x0d,0x3b,0x40,0x39,0x71,
  0x3f,0x3b,0xf4,0x76,0x3e,0x95,0xf9,0x24,0x0e,0xfa,0xf6,0xd9,0xdb,0xf3,0xf7,0x76,0x67,0x82,0x88,0x07,
  0xe0,0xee,0xcf,0x6d,0x23,0xaf,0xcd,0xf7,0x40,0x4f,0xbb,0x6f,0x8b,0x84,0x2b,0x6e,0x22,0xbd,0x75,0xbd,
  0x79,0x75,0x75,0xb5,0x49,0x19,0xe6,0x26,0x48,0xc0,0x30,0xe3,0x40,0x92,0x47,0xfe,0x79,0x93,0xc2,0xcb,
  0x26,0x0b,0xd3,0xee,0xeb,0x95,0x6a,0xe1,0x2e,0x3a,0xd4,0x08,0xee,0x47,0xf2,0xca,0xfa,0xf1,0xdd,0xe9,
  0x39,0x0a,0x23,0x7f,0x72,0x86,0x14,0x72,0x9a,0xb5,0x79,0x8b,0x0f,0x89,0x6f,0xcf,0x88,0x4f,0x73,0x91,
  0xaf,0x08,0xe2,0x7e,0xa9,0xe6,0xce,0xa0,0x14,0xd0,0x1d,0xe1,0x94,0x6d,0xa2,0xc4,0x99,0x03,0x6f,0xe6,
  0x9a,0x1c,0x4b,0x4c,0xab,0x18,0xe9,0x30,0xf4,0x39,0xa7,0x9f,0x7e,0x82,0x75,0x4b,0x53,0xb3,0xab,0x9e,
  0x92,0xbd,0xd1,0x7e,0xc3,0x29,0x07,0x68,0x6c,0xf4,0x9c,0x0d,0x9b,0x00,0xdd,0x74,0x87,0x5c,0xdb,0x59,
  0x40,0x54,0x90,0xb0,0x74,0xe6,0xe5,0x54,0xe9,0x9a,0x2b,0x67,0x71,0x67,0x3b,0x24,0xdc,0x9b,0xb2,0x4c,
  0x9c,0x13,0x48,0x4e,0x45,0x76,0x09,0x10,0xbc,0xdf,0xae,0x0f,0xc3,0xb0,0x02,0x55,0x8b,0x43,0x6a,0xdf,
  0x94,0x70,0xb0,0x75,0xa8,0xe5,0x04,0x86,0xd9,0xbe,0xf6,0x0e,0x88,0xc8,0x27,0xaf,0xb7,0xbf,0x6f,0x76,
  0x7a,0xad,0xbb,0xa3,0x0e,0xcc,0xe9,0x3e,0xa6,0x0d,0x4a,0xc3,0x24,0x30,0xaf,0xc1,0x34,0xdd,0x3e,0xb7,
  0xbf,0x37,0x49,0x73,0x9f,0x82,0x98,0x6f,0x1a,0x37,0x48,0xb7,0xb0,0x3b,0xda,0x46,0x05,0x1c,0x9c,0x88,
  0xfe,0x52,0x96,0x0f,0x41,0xec,0xc2,0x78,0xc8,0xbe,0x75,0x4f,0x8c,0xd7,0xe8,0x53,0x5b,0xe5,0x1a,0xf9,
  0x45,0x5d,0xf8,0xfe,0x61,0x91,0x2d,0x55,0xd6,0xf3,0x2f,0x95,0xd3,0xb2,0x7c,0xae,0x5d,0x23,0x36,0x1d,
  0x7c,0x9c,0x81,0x16,0xc9,0x92,0x36,0x16,0x35,0xde,0x64,0x93,0xf8,0xaa,0x3d,0x62,0x90,0x18,0xb9,0x59,
  0x91,0xd0,0x41,0x8a,0xe7,0x79,0x5d,0xc7,0x98,0x99,0x8d,0x70,0x6c,0x0f,0xf8,0xad,0x4e,0x51,0x3c,0x2f,
  0x2a,0xc2,0xb0,0x7a,0xfd,0xf7,0xbf,0xfe,0x9b,0x79,0x8d,0xac,0x21,0x94,0xd5,0xf3,0xc3,0x28,0x47,0x48,
  0x8f,0xed,0xd2,0x5c,0x8d,0xb6,0x0c,0x15,0xa0,0x57,0xfc,0x52,0x5d,0xcb,0x00,0x0f,0x02,0x35,0x06,0xda,
  0x3a,0xf7,0xf8,0x3a,0x38,0xe5,0x8d,0x51,0x70,0xfd,0xf4,0x09,0xf5,0x83,0x74,0x23,0xec,0xd6,0xd9,0x37,
  0x01,0xd5,0x2c,0x36,0xe0,0xe0,0x9b,0xa7,0x85,0x64,0x13,0x58,0x8f,0x71,0xa1,0x9a,0xc9,0x3f,0x08,0x71,
  0x3b,0x8f,0x42,0x5c,0x4a,0xc1,0x88,0xeb,0x44,0xee,0xc4,0x51,0xdf,0xd8,0x2e,0x7d,0x3a,0xa8,0x7c,0xfa,
  0xa7,0x2c,0x06,0x5a,0x0c,0x1e,0x49,0x26,0xa8,0xf9,0xb6,0x82,0xec,0x01,0xc9,0x35,0x27,0xb1,0xdb,0xa8,
  0x89,0x6a,0x0b,0xb4,0xbf,0xf9,0x26,0x70,0x87,0xf9,0x57,0x9e,0x56,0xf3,0x73,0x1b,0x16,0x79,0x5a,0x75,
  0x69,0x05,0xca,0x58,0xaa,0xe5,0x2c,0xbf,0xe0,0x8e,0xf6,0x5a,0x43,0xd6,0x65,0x0e,0x9d,0x3d,0x71,0x62,
  0x46,0x07,0x68,0x48,0x6d,0x61,0xdf,0xeb,0xb7,0xca,0x1d,0x8c,0x3b,0xbb,0xe4,0xa7,0xcf,0xed,0xaa,0x95,
  0x83,0x60,0x77,0x74,0x7a,0x42,0x01,0x3e,0x26,0x5f,0xa2,0x62,0x08,0x79,0x9c,0x0f,0x37,0xb1,0x37,0xcc,
  0xe8,0xbe,0xfd,0xc0,0x2a,0x3a,0x07,0xbd,0xb3,0xcc,0x90,0x8c,0xd3,0x70,0x5c,0xd7,0xb2,0x82,0x2a,0x7d,
  0x30,0xd3,0x9e,0xc6,0x3a,0xc3,0xd4,0xe9,0x24,0x27,0x21,0x48,0xed,0x4f,0x28,0x17,0x1c,0xea,0x9e,0xb6,
  0xae,0x9a,0x29,0xfc,0xe7,0x85,0x91,0x49,0x47,0xd7,0xce,0xb7,0x9f,0x21,0x0c,0xa4,0x97,0x19,0x2e,0x5a,
  0x77,0x6b,0xf4,0x16,0x7c,0xde,0x28,0x03,0xb8,0xf8,0xfb,0x7f,0xd5,0x3d,0x03,0xa0,0x66,0xe0,0x12,0xaa,
  0x32,0x64,0x6e,0xed,0xd0,0x4b,0xea,0xd0,0x11,0xa3,0xc8,0x20,0x5e,0xfd,0x5c,0x19,0x3b,0x43,0xea,0xab,
  0x9f,0x69,0x40,0x05,0x12,0x3c,0x2c,0x4b,0xa4,0x0c,0xee,0x0e,0x64,0xca,0x95,0xfe,0x1b,0x27,0x14,0x15,
  0xeb,0xf6,0x73,0x9b,0x4b,0x17,0xa4,0xc1,0x10,0x75,0xc1,0xb8,0x55,0x6b,0xbb,0x03,0x75,0x1b,0xd6,0xc5,
  0x50,0xfc,0x84,0xa4,0xba,0x28,0x05,0x50,0x0b,0x4f,0x5e,0x93,0xc6,0xc1,0xbb,0x91,0x02,0x61,0x9b,0xad,
  0x2d,0xbe,0x91,0xca,0x3a,0x73,0x4e,0x5a,0x2b,0xa4,0x69,0x47,0x1d,0xe5,0x78,0x07,0xc6,0xdb,0xfc,0x3a,
  0x4d,0xf6,0x51,0x5f,0xe6,0x12,0xc5,0x19,0xdd,0xb5,0x6d,0xd4,0x8d,0xe4,0x0e,0x2e,0x57,0xbc,0x6f,0xa8,
  0x8b,0x66,0x53,0x7e,0x8d,0x54,0xdc,0x55,0x51,0x24,0xd3,0x57,0xef,0x5f,0x9f,0x7a,0xf6,0x3e,0x97,0x97,
  0xa6,0xc8,0xac,0x0f,0x32,0x18,0x2b,0x5a,0xf7,0xbc,0xa0,0x04,0xed,0xbe,0xe7,0x50,0x42,0xf9,0x98,0x56,
  0xf0,0x27,0x2a,0x0c,0x50,0x64,0x7c,0xec,0x5e,0x2c,0xd9,0x51,0xd4,0x7c,0xb7,0xbd,0xfc,0x8e,0x73,0xbf,
  0x8f,0xea,0x62,0xc0,0x65,0x80,0x0b,0xdc,0x44,0x86,0xda,0xf6,0x4b,0x97,0xe6,0x7e,0xcf,0x5a,0x6e,0xf9,
  0x6d,0xe5,0xfe,0xc3,0xf8,0x7a,0xed,0x48,0x83,0xdc,0x03,0x8c,0x71,0xb9,0x96,0xb3,0xcb,0x1e,0x96,0xcd,
  0xcf,0x34,0xd8,0x2a,0xbe,0x2e,0x01,0xfd,0x28,0x46,0x79,0x26,0x22,0xd8,0x04,0x45,0xaf,0x6f,0xda,0x08,
  0x82,0xca,0xd1,0x24,0x02,0x95,0x51,0xf5,0x14,0x78,0x78,0x39,0x52,0x32,0x0c,0x88,0x85,0x4f,0x9f,0xe6,
  0x0b,0xa7,0x09,0xea,0x3c,0x14,0xb5,0xe2,0x44,0x44,0x63,0xe9,0x35,0x42,0x82,0xd9,0xf0,0xd5,0xe4,0x66,
  0xed,0x86,0xb9,0xae,0xa2,0x6a,0x87,0x58,0x2c,0xc5,0x02,0x7a,0x9d,0x95,0x09,0xef,0x21,0xcb,0x37,0xc8,
  0x9d,0xda,0x36,0x2c,0x3b,0x72,0x3a,0xa0,0xe9,0x0c,0x18,0xde,0xca,0x49,0x4c,0xa1,0x4e,0x7c,0xc4,0x28,
  0x7d,0xc4,0x7a,0x30,0xe2,0xae,0xfd,0xd0,0xc3,0x55,0x0b,0xa2,0x62,0xb3,0xca,0xe7,0x1f,0x33,0xa7,0xb2,
  0x01,0xa1,0x7f,0xed,0x65,0x7d,0x83,0x3a,0x5c,0xa0,0x51,0xc9,0x51,0x78,0x59,0xac,0xb8,0xc0,0xbf,0x36,
  0x5d,0x60,0xe4,0x2d,0x4b,0xde,0x88,0xbd,0xbf,0xd9,0xeb,0xf0,0xba,0x7d,0x0a,0x9b,0x1d,0xca,0xbd,0xf8,
  0x82,0xa3,0x65,0x5f,0xd7,0x87,0x3a,0x02,0xf6,0xbb,0x8b,0xb2,0x3e,0xf5,0xf4,0x5e,0x2a,0x13,0x25,0x6b,
  0xac,0xef,0x7a,0xcb,0x06,0x6b,0x22,0xf8,0xca,0x08,0x66,0xf9,0x54,0x65,0x39,0x30,0x65,0x3c,0x0e,0xa1,
  0x8e,0x21,0x15,0x98,0x65,0x98,0x6e,0x8e,0xde,0x59,0xa6,0x37,0xa2,0xa3,0x62,0x13,0xe6,0x9f,0x73,0x88,
  0xab,0x9a,0x7b,0x40,0x86,0x57,0x28,0x0f,0x09,0xf1,0x78,0xd4,0x56,0x8f,0xc2,0xe3,0x32,0x6a,0x65,0xb6,
  0xd1,0x76,0x63,0xf7,0xab,0xe8,0x5e,0xa6,0x2d,0x95,0xd5,0x2e,0xa5,0x1e,0x8f,0xcf,0x37,0xb6,0xb8,0xb2,
  0xed,0x06,0x89,0xe7,0xb6,0x85,0xc4,0x84,0x82,0x9d,0xd4,0xc1,0x8d,0xba,0x3f,0x31,0xd2,0x25,0xca,0xef,
  0x85,0xdd,0x6f,0x0e,0xee,0x71,0xec,0xe4,0xf1,0x48,0x02,0xb1,0x21,0xb9,0xd4,0x29,0xae,0xc0,0xd4,0xae,
  0x2d,0xd6,0xe8,0x07,0x22,0xce,0x8d,0xa9,0x1e,0xd3,0x66,0x07,0x62,0xad,0x92,0x2a,0xdb,0xd8,0xbb,0xd0,
  0x1a,0x78,0x5e,0x65,0x48,0x88,0x2a,0xe4,0x02,0xa5,0xc0,0x29,0xdf,0xd2,0x8f,0x2a,0xb9,0x6e,0x3b,0x4d,
  0xca,0x2b,0x78,0x55,0x36,0x05,0x6e,0xff,0x5d,0x07,0x1c,0xd3,0x56,0x91,0x8d,0xd9,0x14,0x45,0x46,0x85,
  0x04,0x71,0xab,0xcd,0xd1,0x17,0xd7,0x1b,0x76,0xa7,0x14,0x07,0xe2,0x09,0x55,0xc9,0xba,0x6b,0xe7,0x90,
  0x2c,0xda,0xf7,0x35,0x67,0x02,0xe1,0x34,0xf3,0xd9,0xb2,0xa9,0x51,0xa7,0x65,0x1b,0xdb,0xb0,0x86,0x3f,
  0x18,0xd1,0xd7,0xa5,0x50,0x54,0x31,0x2a,0x1e,0x42,0xf1,0xee,0xef,0x7f,0xfd,0x0f,0xfb,0xa1,0xb2,0x41,
  0xa3,0xe5,0x6a,0x1e,0xbc,0xb4,0x0e,0xe5,0xa9,0xce,0x62,0x84,0xc2,0x33,0x0c,0x6f,0xe6,0x75,0xbb,0x06,
  0x49,0xb8,0x01,0xeb,0x9c,0x8a,0x42,0xaf,0x0d,0x8f,0x5e,0xc7,0x82,0xfe,0x7a,0x81,0x8f,0x82,0x86,0xf9,
  0x45,0xa3,0x3c,0xe1,0xe5,0x07,0x4f,0xd6,0x77,0x94,0x58,0x86,0x18,0x48,0x15,0xc6,0x70,0xaa,0x50,0xeb,
  0x71,0xae,0x2b,0x81,0x1e,0xd2,0x4d,0x52,0x39,0xc3,0xac,0x17,0x72,0x24,0x50,0x7e,0xb4,0x75,0x21,0x53,
  0x96,0x0b,0x77,0x0a,0x1a,0x43,0xab,0xc3,0xf1,0xb8,0xbf,0x76,0x49,0x7a,0x5b,0xee,0xac,0x33,0x15,0xfe,
  0xfa,0x91,0x78,0x59,0x0d,0x4c,0x54,0xb4,0x7e,0x20,0x5e,0x56,0x03,0xe1,0xb5,0x7d,0x2d,0x31,0x54,0x13,
  0xce,0x03,0x89,0x6d,0x63,0x92,0x67,0xdb,0xa5,0xf9,0xa4,0x69,0xa3,0x20,0x4a,0xd3,0x46,0x49,0x34,0xb8,
  0x53,0x13,0x35,0xce,0x4e,0xe6,0x75,0x7e,0xcf,0x5a,0xf8,0x22,0xee,0xdd,0x3c,0x55,0x98,0x3b,0x78,0x58,
  0x92,0xff,0xef,0x32,0xfa,0x52,0x11,0x0d,0x1e,0xd2,0x3c,0x49,0x02,0x1b,0xa6,0x63,0xab,0xb2,0x68,0x5f,
  0xbf,0x17,0x1a,0x05,0xc2,0xc6,0x4c,0x9f,0xdb,0x3d,0xb8,0x76,0x17,0x28,0xf6,0x07,0x8b,0xd2,0xba,0xa5,
  0x5c,0x47,0xba,0xb5,0xb5,0xc1,0x15,0x39,0xa1,0x0a,0x65,0x86,0x94,0x8b,0x53,0xc8,0x51,0xbd,0x88,0x5d,
  0x7f,0x59,0x42,0x6d,0x12,0x35,0x8b,0xad,0x47,0x3a,0xf7,0x28,0xa0,0x4d,0xfd,0xb8,0xd0,0x25,0x26,0x42,
  0xf1,0x81,0xb7,0xdb,0xfb,0x6e,0x77,0xa7,0xbb,0xdb,0x24,0x0c,0xe0,0xd6,0x5d,0xe1,0x92,0xb0,0x69,0xf0,
  0xc7,0x65,0x83,0xbf,0x63,0xf1,0xc1,0x1e,0xf7,0x0b,0xd3,0x31,0x9f,0x35,0x13,0xe6,0xfd,0x78,0x7e,0xe4,
  0x5a,0x2f,0x64,0x46,0xdd,0x40,0xfa,0x30,0xa3,0xa0,0xe4,0xff,0xcb,0x37,0xc5,0xbd,0x65,0x76,0xd7,0xb2,
  0x7b,0xd3,0xe8,0x0c,0x3d,0x20,0xe4,0x72,0xbe,0x91,0x67,0xe0,0x51,0xff,0xe8,0x25,0xb0,0x18,0x60,0x2a,
  0x60,0xaa,0xa3,0xa0,0xcc,0x43,0xec,0xb2,0x73,0x8f,0xd0,0x8d,0xe0,0x4d,0x96,0x5a,0x46,0xa1,0x6b,0x9e,
  0xf5,0xe7,0xd7,0xa7,0xaf,0xf2,0x3c,0x79,0x27,0xe9,0x24,0x8e,0xc0,0x03,0x09,0x1e,0x66,0xb6,0x4d,0xeb,
  0x4b,0x5b,0x8e,0x56,0xa1,0x4d,0x2f,0x33,0x99,0x9b,0xb1,0xaf,0xb8,0x2b,0xd6,0x5e,0x6e,0x70,0x75,0x72,
  0x1a,0x54,0x24,0x61,0x2c,0x02,0xa0,0x55,0x79,0xec,0xe0,0x11,0x52,0x41,0x05,0xd2,0xd5,0x47,0xbb,0xc7,
  0x10,0x6f,0x91,0x53,0xec,0x76,0x1e,0xb0,0x85,0xa4,0x32,0x6b,0xcc,0x03,0x41,0x19,0xfc,0x13,0x12,0x86,
  0x2d,0x0a,0x4d,0x30,0xdd,0x05,0x6d,0x35,0xa2,0xe7,0x0c,0xba,0x95,0x98,0xae,0x5d,0x8a,0x07,0x74,0x40,
  0x4c,0xa9,0xe4,0xa7,0x4f,0x50,0x2f,0x55,0xdb,0x88,0x6e,0xd7,0xae,0x8e,0x21,0x0e,0x57,0x27,0xe5,0x1d,
  0x22,0x27,0x02,0x8f,0x03,0xc6,0xde,0x9b,0xa2,0x9d,0xc8,0xd1,0x61,0x05,0x99,0x2f,0x88,0xd1,0x12,0x6d,
  0xa7,0x43,0xd1,0x09,0xb5,0x3c,0xaf,0x2a,0x89,0x22,0x2f,0x5b,0xd9,0xd0,0xb9,0xe4,0x8e,0xf6,0xed,0x6f,
  0x14,0x08,0x29,0xfa,0x5f,0xeb,0x8f,0x2f,0x0a,0xee,0xc5,0xd3,0xc3,0x86,0x25,0xe0,0x8d,0x6b,0xbd,0x33,
  0x11,0xea,0xf6,0xf3,0xe0,0x0b,0x8f,0x8b,0xec,0x46,0xd3,0xed,0xbc,0x18,0x2a,0xa9,0x63,0x1b,0x65,0x27,
  0xbe,0xc2,0x9e,0xc8,0x86,0x1b,0x27,0xce,0xae,0xd1,0x18,0xec,0x60,0x14,0x38,0x65,0xa0,0x0a,0xc5,0x0d,
  0x98,0xa4,0xf6,0x34,0x1f,0x70,0x73,0xf7,0xbe,0xa7,0x3f,0x12,0x1a,0x63,0xaf,0x01,0x75,0xd8,0xb7,0x75,
  0x1f,0x00,0x57,0xbb,0xd5,0xd5,0xfb,0xfa,0x73,0x2a,0x3a,0x77,0xb8,0xe8,0x64,0x61,0x9c,0x67,0xb0,0x3a,
  0xef,0x63,0xb7,0xd3,0xeb,0x6c,0x77,0x76,0x3b,0xbd,0x66,0x27,0x7a,0x58,0x20,0xe1,0x28,0x3f,0x84,0xa2,
  0x58,0x5a,0xfa,0xff,0x52,0x59,0x73,0x07,0x74,0xf4,0x84,0xb2,0xb2,0x69,0x86,0xe0,0xf2,0xf8,0x25,0x8d,
  0xaf,0x32,0x8f,0x29,0x7e,0xfa,0x84,0x4a,0x13,0xc5,0x6f,0xa8,0x80,0x71,0x03,0xcc,0x41,0xfc,0x6e,0x93,
  0x53,0x29,0x64,0x81,0x6a,0x7f,0x67,0xa0,0x36,0x36,0xca,0x55,0x67,0x5e,0x9b,0x26,0x72,0x72,0x6d,0x77,
  0x3b,0xdb,0x7b,0x7b,0xcd,0x7f,0x35,0x99,0x0e,0x2e,0xa7,0x22,0x31,0x8d,0xcc,0xaa,0x13,0xa3,0x66,0x8f,
  0x14,0x19,0xf8,0xdb,0x2c,0x32,0x34,0x1f,0xe5,0x96,0xf9,0x9b,0xe0,0xb5,0x04,0x86,0xd4,0xcb,0xa6,0x11,
  0xcb,0xfc,0x36,0xdb,0xaa,0x4a,0xb7,0x53,0xed,0xaa,0x8a,0x7c,0xa0,0xd0,0x62,0x61,0x72,0xa5,0xc5,0x8a,
  0xae,0xeb,0x8d,0xbc,0x73,0x49,0x96,0x2d,0x6e,0x4a,0x74,0x20,0x00,0x78,0x9b,0x90,0xb6,0xf8,0x9d,0xc3,
  0x73,0x8c,0xcb,0xcd,0x08,0x81,0x89,0x29,0x33,0x96,0x37,0xd8,0xc1,0xfb,0x52,0x24,0xac,0x7e,0xef,0xe3,
  0x45,0x25,0x74,0xea,0xcd,0x5e,0xee,0xef,0x0e,0x2e,0x6b,0xa1,0x67,0x0f,0xd4,0xba,0xd5,0x3e,0xb3,0xba,
  0x1e,0x6c,0x6c,0x88,0x33,0x2e,0x52,0x0d,0x76,0x75,0xa7,0x75,0xf0,0x13,0xf8,0xb8,0x7f,0x1a,0xbd,0x73,
  0x34,0xcd,0x92,0x8f,0xcb,0x0d,0xd8,0x25,0xef,0xd6,0x4d,0x8a,0x6c,0xd2,0xc6,0x3b,0xa7,0xc9,0x19,0xdd,
  0x1b,0x28,0xa5,0xc8,0xc5,0x6e,0xad,0x87,0x57,0x2b,0x62,0x08,0xcb,0x6e,0x4e,0x74,0x27,0x2a,0x08,0x64,
  0xe4,0x5d,0x1e,0x78,0xa5,0x07,0x7c,0xac,0xc4,0x76,0xb1,0xd0,0x32,0xac,0x8a,0x64,0xa2,0x38,0xa0,0x3f,
  0x6d,0x6d,0xd1,0x66,0x4d,0x2c,0x4f,0xa1,0xb2,0x6e,0xa3,0x6a,0xb3,0x7f,0xcf,0xad,0xfb,0xb9,0xe9,0x79,
  0x7e,0x74,0x5d,0xf7,0xa1,0x26,0xae,0x99,0x64,0x99,0x2f,0x98,0x6d,0xe7,0x82,0x2d,0x97,0x6c,0xf5,0x80,
  0xe7,0x82,0xc7,0xbb,0xd3,0x4a,0xb9,0xeb,0xc1,0x9c,0xe9,0x9a,0x9e,0xea,0x4f,0xb1,0x8a,0xd8,0x01,0xca,
  0x4b,0xb8,0xd4,0xdd,0x53,0x82,0xe6,0xe7,0x8d,0xf3,0x07,0x53,0xcd,0xd2,0x97,0x91,0x70,0xe8,0xab,0xfe,
  0x12,0x9b,0x7f,0x38,0x93,0xa8,0xbe,0x3c,0x28,0x81,0x84,0xbe,0x75,0x58,0x0f,0x25,0xe5,0xd7,0x10,0x55,
  0x82,0xad,0x67,0xc1,0x27,0x1e,0x9c,0xf3,0x96,0xfb,0x2a,0x0f,0x32,0x86,0x51,0x60,0x8a,0x97,0x7f,0x84,
  0x89,0x32,0x52,0x63,0xd1,0x95,0xaa,0x4b,0xde,0x10,0x7a,0x97,0x1f,0x99,0xd8,0x1b,0x4c,0x6d,0xc3,0xe6,
  0x52,0x65,0x05,0xc6,0xba,0x1a,0xc7,0xf4,0x36,0xc8,0xd6,0xcf,0xd2,0x78,0xaa,0x32,0xd9,0x4e,0xc9,0x0b,
  0xaa,0xb0,0x95,0x76,0xb8,0x9c,0xd6,0x07,0xca,0x29,0x73,0x50,0x76,0xb1,0xdb,0x77,0x9b,0xd9,0x9a,0x87,
  0x7f,0xa0,0x97,0xed,0x98,0x66,0x74,0xcd,0x36,0xb5,0x68,0x55,0x54,0x48,0x4a,0xb2,0x52,0x97,0x22,0x50,
  0x10,0x53,0xc3,0x31,0xd4,0x3c,0xda,0x4e,0x39,0x60,0x70,0x47,0x0c,0x25,0xa0,0xd1,0x11,0xdb,0x5a,0xa4,
  0x40,0x1e,0x30,0xa0,0x01,0xcb,0x53,0x8f,0x4a,0xc9,0xa5,0xae,0x16,0xe2,0x86,0xdd,0xe7,0x3b,0xbd,0x01,
  0x5e,0xcb,0x78,0x1b,0x4d,0x76,0x06,0xd8,0x1b,0xec,0x80,0x5a,0xcb,0x9f,0x3e,0x7d,0xbc,0xa8,0x8b,0xbd,
  0xf6,0x4c,0xfb,0x76,0xd9,0x73,0x7f,0x04,0xe7,0xef,0xb6,0x92,0x82,0x3f,0xdc,0x8a,0x5c,0xed,0x1d,0x05,
  0x6b,0x5b,0x8d,0xf6,0x07,0xda,0x32,0x85,0x00,0xc0,0x98,0xd3,0x1c,0xb8,0xd2,0x21,0x98,0xf1,0x5d,0xdc,
  0x1c,0xb1,0x5a,0xe9,0x8f,0x6e,0x7f,0x4b,0xa7,0x05,0x07,0x94,0x19,0x71,0x4f,0xd7,0xba,0x17,0x7d,0xe8,
  0xd1,0x23,0xba,0x39,0xe2,0xab,0x61,0x53,0x7a,0xc1,0x83,0xd5,0x87,0xfe,0x22,0x67,0xa5,0x2c,0x4f,0x91,
  0x36,0x8d,0x55,0x86,0x5c,0x81,0x42,0xf4,0x5a,0x27,0x30,0xc5,0x3b,0x1d,0x9a,0xd1,0x19,0x5a,0x59,0xbc,
  0x53,0x3e,0xa3,0x73,0xb8,0x00,0xd9,0x8f,0x25,0xcc,0xa7,0xca,0xae,0x7d,0x2f,0x18,0xe9,0x4f,0x67,0x1f,
  0x46,0x22,0x6a,0xea,0x91,0xb5,0xab,0x70,0x7d,0xb9,0x83,0x97,0x55,0xe9,0x35,0x7b,0xa0,0x32,0x9e,0x55,
  0x95,0xe1,0xe3,0x00,0x56,0x6d,0x94,0x72,0xc8,0x63,0xae,0x17,0xdb,0x91,0x33,0x6f,0xfa,0x61,0x55,0x45,
  0xfe,0x03,0x27,0xe7,0x6e,0x3e,0x41,0xaa,0x0e,0x14,0x28,0x0f,0x88,0xcc,0x13,0xbf,0xb2,0xe6,0x2f,0x29,
  0x73,0xa9,0x74,0xf5,0x1e,0x2e,0x5d,0x29,0x5f,0xf6,0x4d,0x98,0xc9,0xbe,0xf9,0xe6,0xab,0xc7,0xd2,0xb7,
  0x3a,0x24,0x39,0x4b,0x69,0x60,0x45,0xc3,0x50,0x84,0xcc,0x9d,0x2f,0x51,0x88,0xc7,0x43,0xf5,0x9c,0xd9,
  0x03,0x35,0x43,0xad,0x1b,0x8f,0x06,0x72,0x05,0x49,0x4c,0x9a,0x08,0x57,0x5f,0xe2,0x35,0xdd,0xf0,0x00,
  0x70,0x68,0xde,0x57,0x57,0x78,0x8d,0x6b,0xbd,0x1e,0x8a,0x94,0xf2,0xcc,0xc8,0xf9,0xb2,0xce,0xce,0xc7,
  0xea,0x63,0xac,0x8b,0xba,0x7e,0xd6,0x07,0x8c,0x55,0xfa,0x6e,0x93,0xfa,0xb4,0xf1,0x70,0xf5,0x82,0xa5,
  0xa2,0xfd,0x5e,0xb7,0x51,0x94,0xf2,0x37,0x36,0xd1,0x9d,0xf3,0x28,0x0a,0x10,0x94,0xdf,0xac,0x54,0x2b,
  0xb5,0x79,0x01,0x26,0xb8,0x56,0x71,0x16,0x32,0xa4,0x4f,0xab,0x4a,0x7a,0x6f,0xf8,0xbb,0xce,0xa4,0x20,
  0x8a,0x44,0x3a,0x35,0x85,0x4a,0x83,0xf6,0x00,0x3e,0x13,0xd0,0x87,0x31,0xfa,0xd8,0x47,0xa5,0x8d,0x13,
  0x2f,0x8c,0xe2,0x0a,0x64,0x81,0x94,0xa0,0xb1,0x5c,0xd7,0x19,0x3c,0xd1,0x27,0xad,0xb4,0xa7,0x1f,0xe8,
  0xc3,0x2e,0x70,0xdf,0xa6,0x47,0x9d,0xbd,0x2e,0xbd,0xdd,0xdf,0x32,0x9f,0x52,0xed,0x6f,0xf1,0xff,0xd0,
  0xfb,0x3f,0xf5,0x7b,0xee,0x00,0xb1,0x37,0x00,0x00,
};
static const size_t WEB_UI_GZ_LEN = sizeof(WEB_UI_GZ);
// --- fin del panel web ---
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

// ---- ELM327 por Bluetooth LE ----

// ELM327 por Bluetooth LE: los adaptadores "compatibles con iPhone" (Vgate,
// Veepeak, LELink, clones "OBDII"). Usa NimBLE-Arduino: con esta biblioteca
// el adaptador del usuario conecto; con la BLE del core no. Se comporta como el
// puerto serie del Bluetooth clasico (available/read/write).
class BleElm {
 public:
  void begin(const char* deviceName) {
    if (started_) return;
    NimBLEDevice::init(deviceName);
    NimBLEDevice::setMTU(185);
    started_ = true;
  }

  // Busca por MAC, por nombre (sin distinguir mayusculas) o, si ninguno
  // coincide, el adaptador mas cercano que anuncie un servicio ELM327 conocido.
  bool connect(const char* name, const char* mac, uint32_t scanMs = 5000) {
    if (!started_) return false;
    disconnect();
    found_[0] = 0;
    NimBLEScan* scan = NimBLEDevice::getScan();
    scan->setActiveScan(true);
    scan->setInterval(100);
    scan->setWindow(80);
    NimBLEScanResults results = scan->getResults(scanMs, false);
    const NimBLEAdvertisedDevice* chosen = nullptr;
    const NimBLEAdvertisedDevice* byService = nullptr;
    int bestRssi = -1000;
    for (int i = 0; i < results.getCount(); ++i) {
      const NimBLEAdvertisedDevice* d = results.getDevice(i);
      if (!d) continue;
      const String addr = d->getAddress().toString().c_str();
      const String devName = d->haveName() ? String(d->getName().c_str()) : String();
      if (devName.length()) appendFound(devName.c_str());
      if (mac && mac[0] && addr.equalsIgnoreCase(mac)) { chosen = d; break; }
      if (name && name[0] && devName.length() && devName.equalsIgnoreCase(name)) chosen = d;
      if (advertisesElm(d) && d->getRSSI() > bestRssi) { byService = d; bestRssi = d->getRSSI(); }
    }
    if (!chosen) chosen = byService;
    if (!chosen) { scan->clearResults(); return false; }
    if (!client_) client_ = NimBLEDevice::createClient();
    // Conectar antes de borrar los resultados: el dispositivo vive en ellos.
    const bool ok = client_->connect(chosen);
    address_ = chosen->getAddress().toString().c_str();
    address_.toUpperCase();
    connectedName_ = chosen->haveName() ? String(chosen->getName().c_str()) : String("(sin nombre)");
    scan->clearResults();
    if (!ok) return false;
    if (!findCharacteristics()) { client_->disconnect(); return false; }
    clear();
    auto onData = [this](NimBLERemoteCharacteristic*, uint8_t* data, size_t length, bool) { push(data, length); };
    // Notificacion si la ofrece; si no, indicacion (algunos clones solo indican).
    if (!rx_->subscribe(rx_->canNotify(), onData)) { client_->disconnect(); return false; }
    return true;
  }

  bool connected() { return client_ && tx_ && client_->isConnected(); }

  void disconnect() {
    if (client_ && client_->isConnected()) client_->disconnect();
    tx_ = rx_ = nullptr;
    clear();
  }

  int available() {
    portENTER_CRITICAL(&mux_);
    const int n = int((head_ - tail_) & (SIZE - 1));
    portEXIT_CRITICAL(&mux_);
    return n;
  }

  int read() {
    int c = -1;
    portENTER_CRITICAL(&mux_);
    if (head_ != tail_) { c = buffer_[tail_]; tail_ = (tail_ + 1) & (SIZE - 1); }
    portEXIT_CRITICAL(&mux_);
    return c;
  }

  size_t write(const uint8_t* data, size_t length) {
    if (!connected()) return 0;
    const uint16_t mtu = client_->getMTU();
    const size_t chunk = mtu > 23 ? mtu - 3 : 20;
    for (size_t off = 0; off < length; off += chunk) {
      const size_t n = length - off < chunk ? length - off : chunk;
      if (!tx_->writeValue(data + off, n, withResponse_)) return off;
    }
    return length;
  }

  const String& address() const { return address_; }
  const String& connectedName() const { return connectedName_; }
  const char* found() const { return found_; }

 private:
  static constexpr size_t SIZE = 1024;  // potencia de 2
  // Servicio, escritura y notificacion de los ELM327 BLE conocidos.
  static constexpr const char* PROFILES[][3] = {
    {"0000fff0-0000-1000-8000-00805f9b34fb", "0000fff2-0000-1000-8000-00805f9b34fb", "0000fff1-0000-1000-8000-00805f9b34fb"},
    {"0000ffe0-0000-1000-8000-00805f9b34fb", "0000ffe1-0000-1000-8000-00805f9b34fb", "0000ffe1-0000-1000-8000-00805f9b34fb"},
    {"e7810a71-73ae-499d-8c15-faa9aef0c3f2", "bef8d6c9-9c21-4c9e-b632-bd58c1009f9f", "bef8d6c9-9c21-4c9e-b632-bd58c1009f9f"},
    {"6e400001-b5a3-f393-e0a9-e50e24dcca9e", "6e400002-b5a3-f393-e0a9-e50e24dcca9e", "6e400003-b5a3-f393-e0a9-e50e24dcca9e"},
    {"000018f0-0000-1000-8000-00805f9b34fb", "00002af1-0000-1000-8000-00805f9b34fb", "00002af0-0000-1000-8000-00805f9b34fb"},
  };

  static bool advertisesElm(const NimBLEAdvertisedDevice* d) {
    for (const auto& p : PROFILES) if (d->isAdvertisingService(NimBLEUUID(p[0]))) return true;
    return false;
  }

  static bool canReceive(const NimBLERemoteCharacteristic* c) { return c->canNotify() || c->canIndicate(); }
  static bool canSend(const NimBLERemoteCharacteristic* c) { return c->canWrite() || c->canWriteNoResponse(); }

  bool findCharacteristics() {
    tx_ = rx_ = nullptr;
    for (const auto& p : PROFILES) {
      NimBLERemoteService* s = client_->getService(NimBLEUUID(p[0]));
      if (!s) continue;
      NimBLERemoteCharacteristic* w = s->getCharacteristic(NimBLEUUID(p[1]));
      NimBLERemoteCharacteristic* n = s->getCharacteristic(NimBLEUUID(p[2]));
      if (w && n && canReceive(n) && canSend(w)) { tx_ = w; rx_ = n; break; }
    }
    if (!tx_) {
      // Adaptador desconocido: el primer servicio con una caracteristica que
      // notifique o indique y otra de escritura.
      for (NimBLERemoteService* s : client_->getServices(true)) {
        NimBLERemoteCharacteristic *w = nullptr, *n = nullptr;
        for (NimBLERemoteCharacteristic* c : s->getCharacteristics(true)) {
          if (!n && canReceive(c)) n = c;
          if (!w && canSend(c)) w = c;
        }
        if (w && n) { tx_ = w; rx_ = n; break; }
      }
    }
    if (!tx_) return false;
    withResponse_ = !tx_->canWriteNoResponse();
    return true;
  }

  void push(const uint8_t* data, size_t length) {
    portENTER_CRITICAL(&mux_);
    for (size_t i = 0; i < length; ++i) {
      const size_t next = (head_ + 1) & (SIZE - 1);
      if (next == tail_) break;  // lleno: se descarta, la respuesta quedara incompleta
      buffer_[head_] = data[i];
      head_ = next;
    }
    portEXIT_CRITICAL(&mux_);
  }

  void clear() { portENTER_CRITICAL(&mux_); head_ = tail_ = 0; portEXIT_CRITICAL(&mux_); }

  void appendFound(const char* n) {
    if (strstr(found_, n)) return;
    const size_t used = strlen(found_), add = strlen(n);
    if (used + add + 3 >= sizeof(found_)) return;
    if (used) strcat(found_, ", ");
    strcat(found_, n);
  }

  bool started_ = false;
  bool withResponse_ = false;
  NimBLEClient* client_ = nullptr;
  NimBLERemoteCharacteristic* tx_ = nullptr;
  NimBLERemoteCharacteristic* rx_ = nullptr;
  portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
  uint8_t buffer_[SIZE];
  volatile size_t head_ = 0, tail_ = 0;
  char found_[160] = "";
  String address_;
  String connectedName_;
};

class GolfDashboardFirmware {
public:

enum FieldId { RPM, SPEED, COOLANT, OIL, MAF, LAMBDA, IAT, MAP, LOAD, THROTTLE, VOLTAGE,
               STFT, LTFT, ADVANCE, O2S1, O2S2, BATTERY, MAF_CALC, FIELD_COUNT };
enum class Support : uint8_t { Unknown, Yes, No };
enum class Link : uint8_t { Connecting, Initializing, Ready, Recovering };
enum class Reply { Complete, Timeout, Disconnected, Overflow };
struct AdapterSettings {
  char name[64] = "OBDII";
  char pin[17] = "1234";
  char mac[18] = "";
};
struct Reading {
  float value = 0;
  uint32_t at = 0;
  uint32_t count = 0;
  uint32_t latencyMs = 0;
  bool valid = false;
  Support support = Support::Unknown;
};
struct Dashboard {
  Reading fields[FIELD_COUNT];
  uint8_t page = 0;
  uint8_t lambdaPid = 0; // Solo sensor 1: 0x24 (voltaje) o 0x34 (corriente).
  uint8_t fuelType = 0;  // PID 51 informado por la ECU; 0 = desconocido.
  uint8_t protocol = 0;  // ATDPN: 1..9; 0 = aun no detectado.
  uint32_t pidBits[3] = {0, 0, 0};  // PIDs informados: 01-20, 21-40, 41-60.
  uint32_t extraMask = 0; // Elegidos desde el movil; cero conserva prioridad original.
  Link link = Link::Connecting;
  uint32_t revision = 0;
  float rpmHz = 0;
  float speedHz = 0;
  float mafHz = 0;
  float lambdaHz = 0;
};

// ESP32-WROOM-32 (ESP32 original; requiere Bluetooth clasico SPP).
static constexpr char ELM_NAME[] = "OBDII";
// Si el nombre no conecta, escribir la MAC del adaptador y activar esta opcion.
static constexpr bool USE_ELM_MAC = false;
static constexpr uint8_t ELM_MAC[6] = {0, 0, 0, 0, 0, 0};
// Se utiliza solo si el adaptador solicita PIN. Probar "0000" si 1234 falla.
static constexpr char ELM_PIN[] = "1234";

static constexpr uint8_t OLED_ADDRESS = 0x3C;
static constexpr int OLED_SDA = 21;
static constexpr int OLED_SCL = 22;
static constexpr uint32_t OLED_I2C_HZ = 400000;
static constexpr uint32_t OLED_FRAME_MS = 50; // Hasta 20 refrescos/s; no inventa mediciones.

// ATST20 = 0x20 * 4 ms = 128 ms: espera ELM, NO pausa entre consultas.
// ATAT2 usa temporizacion adaptativa agresiva; ATAT1 es la alternativa estable.
// Si aparecen fallos intermitentes, usar ATAT1 y ATST32 (200 ms).
static constexpr char ELM_ADAPTIVE_COMMAND[] = "ATAT2";
static constexpr char ELM_TIMEOUT_COMMAND[] = "ATST20";
static constexpr uint32_t PID_RESPONSE_MS = 1300;
static constexpr uint32_t AUTO_PROTOCOL_MS = 20000;
static constexpr uint32_t COOLANT_INTERVAL_MS = 1500;
static constexpr uint32_t OIL_INTERVAL_MS = 4000;
static constexpr uint32_t FAST_STALE_MS = 1800;
static constexpr uint32_t COOLANT_STALE_MS = 10000;
static constexpr uint32_t OIL_STALE_MS = 15000;

// Pulsacion corta BOOT mientras el programa YA esta ejecutandose.
// No mantener BOOT al encender: ese boton tambien selecciona el modo de carga.
static constexpr int PAGE_BUTTON_PIN = 0;
static constexpr uint32_t BUTTON_DEBOUNCE_MS = 40;
// AFR mostrado = lambda medida * esta referencia configurable.
// 14,7 es una referencia de gasolina sin etanol; no identifica tu combustible.
static constexpr float STOICHIOMETRIC_AFR = 14.7f;
static_assert(STOICHIOMETRIC_AFR > 0, "La referencia estequiometrica debe ser positiva");
static constexpr char WIFI_AP_NAME[] = "GolfDashboard";
static constexpr char WIFI_AP_PASSWORD[] = "GolfOBD2026"; // Cambiar antes de compartir el codigo.
static constexpr uint32_t EXTRA_INTERVAL_MS = 1000;
static constexpr uint32_t EXTRA_STALE_MS = 30000;

struct Obd {
static int hex(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
  return c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

// Solo acepta lineas hexadecimales completas, sin cabeceras (ATH0).
// Ignora eco, SEARCHING y texto de estado; nunca extrae cifras de ese texto.
static bool payload(const char* response, uint8_t pid, uint8_t* out, size_t count) {
  const char* p = response;
  while (*p) {
    char compact[160];
    size_t n = 0;
    bool valid = true;
    while (*p && *p != '\r' && *p != '\n' && *p != '>') {
      const unsigned char c = static_cast<unsigned char>(*p++);
      if (isspace(c)) continue;
      if (hex(static_cast<char>(c)) < 0 || n == sizeof(compact)) valid = false;
      else compact[n++] = static_cast<char>(c);
    }
    if (*p) ++p;
    if (!valid || n < 4 + count * 2 || n % 2) continue;
    auto byteAt = [&](size_t i) -> uint8_t {
      return static_cast<uint8_t>((hex(compact[2*i]) << 4) | hex(compact[2*i+1]));
    };
    if (byteAt(0) != 0x41 || byteAt(1) != pid) continue;
    for (size_t i = 0; i < count; ++i) out[i] = byteAt(i + 2);
    return true;
  }
  return false;
}

// Mapa de PIDs disponibles. Si responden varias computadoras (motor, caja,
// hibrido...) se suman sus mapas: quedarse con la primera linea podia marcar
// como no disponibles datos del motor cuando la primera en responder era otra.
static bool bitmap(const char* response, uint8_t base, uint32_t& bits) {
  bool any = false;
  uint32_t all = 0;
  const char* line = response;
  while (*line) {
    const char* end = line;
    while (*end && *end != '\r' && *end != '\n') ++end;
    char one[160];
    const size_t n = size_t(end - line) < sizeof(one) - 1 ? size_t(end - line) : sizeof(one) - 1;
    for (size_t i = 0; i < n; ++i) one[i] = line[i];
    one[n] = 0;
    uint8_t b[4];
    if (payload(one, base, b, 4)) {
      all |= (uint32_t(b[0]) << 24) | (uint32_t(b[1]) << 16) | (uint32_t(b[2]) << 8) | b[3];
      any = true;
    }
    line = *end ? end + 1 : end;
  }
  if (any) bits = all;
  return any;
}

// Tension de bateria medida por el ELM327 (ATRV), p. ej. "12.4V".
static bool voltage(const char* response, float& result) {
  const char* p = response;
  while (*p && !(*p >= '0' && *p <= '9')) ++p;
  if (!*p) return false;
  char* end = nullptr;
  const float v = strtof(p, &end);
  if (end == p || v < 5.0f || v > 20.0f) return false;
  result = v;
  return true;
}

// Caudal de aire CALCULADO (densidad del aire x volumen aspirado), para autos
// que informan MAP pero no MAF. No es una medicion: depende de la cilindrada y
// de la eficiencia volumetrica configuradas. Motor de 4 tiempos.
//   densidad = MAP / (287,05 J/kg K * temperatura en K)
//   volumen  = cilindrada * RPM / 120 * eficiencia
static float calcMaf(float mapKPa, float rpm, float iatC, float liters, float efficiency) {
  if (mapKPa <= 0 || rpm < 0 || liters <= 0 || efficiency <= 0 || iatC < -60 || iatC > 150) return -1;
  const float density = (mapKPa * 1000.0f) / (287.05f * (iatC + 273.15f));      // kg/m3
  const float volume = (liters / 1000.0f) * (rpm / 120.0f) * efficiency;        // m3/s
  return density * volume * 1000.0f;                                            // g/s
}

// Protocolo informado por ATDPN ("A6" = automatico, ISO 15765 CAN 11 bit 500k).
// Devuelve 1..9 (A = J1939 se devuelve 10) o 0 si no se entiende.
static uint8_t protocolNumber(const char* response) {
  const char* p = response;
  while (*p && (isspace(static_cast<unsigned char>(*p)) || *p == '>')) ++p;
  if (*p == 'A' || *p == 'a') {
    const int next = hex(p[1]);
    if (next >= 1 && next <= 10) ++p;  // "A6": automatico + protocolo 6
  }
  const int v = hex(*p);
  return v >= 1 && v <= 10 ? uint8_t(v) : 0;
}
static bool isCan11(uint8_t protocol) { return protocol == 6 || protocol == 8; }
static bool isCan29(uint8_t protocol) { return protocol == 7 || protocol == 9; }

// Tipo de combustible (PID 51, SAE J1979) y su relacion aire/combustible
// estequiometrica de referencia. 0 = desconocido o mezcla: usar la configurada.
static float stoichForFuel(uint8_t fuel) {
  switch (fuel) {
    case 1: return 14.7f;  // gasolina
    case 2: return 6.4f;   // metanol
    case 3: return 9.0f;   // etanol
    case 4: return 14.5f;  // diesel
    case 5: return 15.5f;  // GLP
    case 6: return 17.2f;  // GNC
    case 7: return 15.6f;  // propano
    default: return 0.0f;
  }
}
static const char* fuelName(uint8_t fuel) {
  switch (fuel) {
    case 1: return "gasolina"; case 2: return "metanol"; case 3: return "etanol";
    case 4: return "diesel"; case 5: return "GLP"; case 6: return "GNC";
    case 7: return "propano"; case 8: return "electrico";
    default: return "";
  }
}
static bool supported(uint32_t bits, uint8_t base, uint8_t pid) {
  return pid > base && pid <= base + 32 && (bits & (uint32_t(1) << (32 - (pid - base))));
}
static bool value(const char* response, uint8_t pid, float& result) {
  uint8_t b[2];
  if (pid == 0x0C) {
    if (!payload(response, pid, b, 2)) return false;
    result = ((uint16_t(b[0]) << 8) | b[1]) / 4.0f;
  } else if (pid == 0x10) {
    if (!payload(response, pid, b, 2)) return false;
    result = ((uint16_t(b[0]) << 8) | b[1]) / 100.0f;
  } else if (pid == 0x24 || pid == 0x34) {
    // Sensor O2 de banda ancha, no PID 44 (consigna). Requiere los 4 bytes,
    // aunque aqui solo se usa la relacion normalizada de los primeros dos.
    uint8_t wide[4];
    if (!payload(response, pid, wide, 4)) return false;
    result = ((uint16_t(wide[0]) << 8) | wide[1]) / 32768.0f;
    // Cero no representa una lambda fisica valida (p. ej. sensor no listo).
    if (result <= 0) return false;
  } else if (pid == 0x42) {
    if (!payload(response, pid, b, 2)) return false;
    result = ((uint16_t(b[0]) << 8) | b[1]) / 1000.0f;
  } else if (pid == 0x04 || pid == 0x11) {
    if (!payload(response, pid, b, 1)) return false;
    result = b[0] * 100.0f / 255.0f;
  } else if (pid == 0x0D || pid == 0x05 || pid == 0x5C || pid == 0x0F || pid == 0x0B) {
    if (!payload(response, pid, b, 1)) return false;
    result = (pid == 0x0D || pid == 0x0B) ? b[0] : int(b[0]) - 40;
    if (pid == 0x0B) result /= 100.0f; // bar absolutos, no sobrepresion.
  } else if (pid == 0x06 || pid == 0x07) {
    // Correccion de combustible corta/larga banco 1: (A-128)*100/128 %.
    if (!payload(response, pid, b, 1)) return false;
    result = (int(b[0]) - 128) * 100.0f / 128.0f;
  } else if (pid == 0x0E) {
    if (!payload(response, pid, b, 1)) return false;
    result = b[0] / 2.0f - 64.0f;  // grados antes del PMS
  } else if (pid == 0x14 || pid == 0x15) {
    // Sonda O2 de salto (banco 1, sensor 1 o 2): A/200 V. B es su correccion.
    if (!payload(response, pid, b, 2)) return false;
    result = b[0] * 0.005f;
  } else return false; // PID44 es consigna; no es lambda medida.
  return true;
}
};

// Pantallas de la OLED configurables desde la pagina. Cada pantalla tiene un
// diseno y hasta 4 datos en orden de prioridad (el primero es el principal y
// el que mas seguido se consulta).
enum ScreenLayout : uint8_t { LAYOUT_OFF = 0, LAYOUT_ONE = 1, LAYOUT_TWO = 2, LAYOUT_FOUR = 3, LAYOUT_GAUGE = 4, LAYOUT_COUNT };
static constexpr uint8_t SCREEN_COUNT = 3;
static constexpr uint8_t SLOT_NONE = 0xFF;

struct ScreenConfig {
  uint8_t layout = LAYOUT_OFF;
  uint8_t slot[4] = {SLOT_NONE, SLOT_NONE, SLOT_NONE, SLOT_NONE};
};

// Cuantos datos usa cada diseno. El tacometro siempre muestra RPM con la
// aguja; su primer lugar es un dato chico adicional.
static uint8_t layoutSlots(uint8_t layout) {
  switch (layout) {
    case LAYOUT_ONE: return 1;
    case LAYOUT_TWO: return 2;
    case LAYOUT_FOUR: return 4;
    case LAYOUT_GAUGE: return 1;
    default: return 0;
  }
}

static void defaultScreens(ScreenConfig s[SCREEN_COUNT]) {
  s[0].layout = LAYOUT_FOUR;  uint8_t a[4] = {RPM, SPEED, COOLANT, BATTERY};
  s[1].layout = LAYOUT_FOUR;  uint8_t b[4] = {STFT, LTFT, O2S1, ADVANCE};
  s[2].layout = LAYOUT_GAUGE; uint8_t c[4] = {SPEED, SLOT_NONE, SLOT_NONE, SLOT_NONE};
  for (int i = 0; i < 4; ++i) { s[0].slot[i] = a[i]; s[1].slot[i] = b[i]; s[2].slot[i] = c[i]; }
}

// Datos que hay que consultar para una pantalla, sin repetir, en orden.
static uint8_t screenFields(const ScreenConfig& s, uint8_t out[5]) {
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
static bool parseScreens(const char* text, ScreenConfig out[SCREEN_COUNT]) {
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

static void formatScreens(const ScreenConfig s[SCREEN_COUNT], char* out, size_t size) {
  size_t used = 0;
  out[0] = 0;
  for (uint8_t i = 0; i < SCREEN_COUNT && used < size; ++i)
    used += snprintf(out + used, size - used, "%s%u,%u,%u,%u,%u", i ? ";" : "", s[i].layout,
                     s[i].slot[0], s[i].slot[1], s[i].slot[2], s[i].slot[3]);
}

// Siguiente pantalla encendida (boton BOOT corto).
static uint8_t nextScreen(const ScreenConfig s[SCREEN_COUNT], uint8_t current) {
  for (uint8_t n = 1; n <= SCREEN_COUNT; ++n) {
    const uint8_t i = uint8_t((current + n) % SCREEN_COUNT);
    if (s[i].layout != LAYOUT_OFF) return i;
  }
  return current;
}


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
BluetoothSerial elm;
BleElm ble;
// Tipo de Bluetooth del ELM327: LE (compatibles con iPhone) o clasico.
bool useBle = true;
// Nombres vistos en la ultima busqueda BLE, para mostrarlos en la pagina.
char foundNames[160] = "";
Adafruit_SSD1306 oled{128, 64, &Wire, -1, OLED_I2C_HZ, OLED_I2C_HZ};
static constexpr uint8_t PIDS[] = {0x0C, 0x0D, 0x05, 0x5C, 0x10, 0x00, 0x0F, 0x0B, 0x04, 0x11, 0x42,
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
  web.on("/",HTTP_GET,[this](AsyncWebServerRequest* request) {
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
  web.on("/diag",HTTP_GET,[this](AsyncWebServerRequest* request) {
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
  web.on("/api/token",HTTP_GET,[this](AsyncWebServerRequest* request) {
    AsyncWebServerResponse* response = request->beginResponse(200,"text/plain",webToken);
    response->addHeader("Cache-Control","no-store"); request->send(response);
  });
  web.on("/api/live",HTTP_GET,[this](AsyncWebServerRequest* request) {sendLive(request);});
  web.on("/api/config",HTTP_GET,[this](AsyncWebServerRequest* request) {
    AdapterSettings a = adapterSnapshot();
    AsyncWebServerResponse* response = request->beginResponse(200,"application/json",
      "{\"name\":"+jsonText(a.name)+",\"mac\":"+jsonText(a.mac)+",\"ble\":"+(preferences.getBool("ble", true) ? "true" : "false")+
      ",\"screens\":"+jsonText(screensText().c_str())+
      ",\"cil\":"+String(calcLiters,1)+",\"ve\":"+String(int(lroundf(calcEfficiency*100)))+"}");
    response->addHeader("Cache-Control","no-store"); request->send(response);
  });
  web.on("/api/page",HTTP_POST,[this](AsyncWebServerRequest* request) {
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
  web.on("/api/extras",HTTP_POST,[this](AsyncWebServerRequest* request) {
    if (!allowWebWrite(request)) return;
    String mask = postArg(request,"mask"); bool valid = mask.length() > 0 && mask.length() <= 6;
    for (unsigned i=0; i<mask.length(); ++i) if (mask[i]<'0'||mask[i]>'9') valid=false;
    uint32_t number = mask.toInt();
    if (!valid || number >= (uint32_t(1)<<FIELD_COUNT)) {request->send(400,"text/plain","Seleccion invalida");return;}
    portENTER_CRITICAL(&guard); shared.extraMask=number; ++shared.revision; portEXIT_CRITICAL(&guard);
    request->send(200,"text/plain","OK");
  });
  web.on("/api/config",HTTP_POST,[this](AsyncWebServerRequest* request) {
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
    [this](AsyncWebServerRequest* request) {
      const bool ok = updateAccepted && Update.isFinished() && !Update.hasError();
      request->send(ok ? 200 : 400, "text/plain; charset=utf-8",
        ok ? "Firmware actualizado. Reiniciando; volve a abrir la pagina en unos 20 s." : updateMessage);
      if (ok) restartRequested.store(true);
    },
    [this](AsyncWebServerRequest* request, const String& filename, size_t index, uint8_t* data, size_t len, bool final) {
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
  web.on("/api/vag",HTTP_POST,[this](AsyncWebServerRequest* request) {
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
  web.on("/api/vag",HTTP_GET,[this](AsyncWebServerRequest* request) {
    char copy[sizeof(vagResult)];
    portENTER_CRITICAL(&guard);
    memcpy(copy, vagResult, sizeof(copy));
    portEXIT_CRITICAL(&guard);
    AsyncWebServerResponse* response = request->beginResponse(200,"application/json",copy);
    response->addHeader("Cache-Control","no-store"); request->send(response);
  });
  // Parametros del caudal de aire calculado.
  web.on("/api/calc",HTTP_POST,[this](AsyncWebServerRequest* request) {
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
  web.on("/api/screens",HTTP_POST,[this](AsyncWebServerRequest* request) {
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
  web.on("/api/connect",HTTP_POST,[this](AsyncWebServerRequest* request) {
    if (!allowWebWrite(request)) return;
    const bool soloPantalla = postArg(request,"soloPantalla") == "1";
    wifiOffRequested.store(soloPantalla);
    bluetoothRequested.store(true);
    request->send(200,"text/plain; charset=utf-8", soloPantalla
      ? "Conectando al ELM327. El Wi-Fi se apaga en 2 s: desde ahora mira la pantalla. Para volver a configurar, mantener BOOT 3 s."
      : "Bluetooth encendido: buscando el ELM327. La pagina sigue disponible.");
  });
  web.onNotFound([this](AsyncWebServerRequest* request) {request->send(404,"text/plain","Abre http://192.168.4.1/");});
  web.begin();
  // Nombre facil para el telefono: http://golfdash.local/ (la IP sigue valiendo).
  if (MDNS.begin("golfdash")) MDNS.addService("http", "tcp", 80);
  else Serial.println("mDNS no disponible; usar http://192.168.4.1/");
  // Al unirse un telefono, si el ELM no esta conectado se corta la busqueda
  // Bluetooth en curso: comparte radio con el Wi-Fi y no deja cargar el panel.
  WiFi.onEvent([this](arduino_event_id_t, arduino_event_info_t) { freeRadioForWeb(); },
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
void obdTask() {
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
static constexpr const char* FIELD_LABEL[FIELD_COUNT] = {"RPM", "KM/H", "AGUA C", "ACEITE C", "MAF G/S", "LAMBDA",
  "AIRE C", "MAP BAR", "CARGA %", "ACEL %", "ECU V", "CORTA %", "LARGA %", "AVANCE", "O2 ANT V", "O2 POST V", "BAT V", "MAF CALC"};
static constexpr uint8_t FIELD_DIGITS[FIELD_COUNT] = {0, 0, 0, 0, 2, 3, 0, 2, 0, 0, 1, 1, 1, 1, 3, 3, 1, 2};
// Escala del tacometro (rpm) y comienzo de la zona roja.
static constexpr float GAUGE_MAX_RPM = 7000.0f;
static constexpr float GAUGE_RED_RPM = 6000.0f;
float needleRpm = 0;        // aguja del tacometro: solo animacion visual
bool needleMoving = false;  // repintar mientras la aguja se acerca a la lectura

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
  if (xTaskCreatePinnedToCore(runObdTask, "OBD", 8192, this, 2, nullptr, 0) != pdPASS) {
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

static void runObdTask(void* context) {static_cast<GolfDashboardFirmware*>(context)->obdTask();}
};
GolfDashboardFirmware dashboard;
void setup() {dashboard.setup();}
void loop() {dashboard.loop();}
