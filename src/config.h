#pragma once
#include <Arduino.h>

// ═══════════════════════════════════════════════════════════════════════════
//  AJUSTES DE WI-FI
//  (Puedes poner tu Wi-Fi aquí directamente, o dejarlo vacío para usar
//   el portal cautivo de configuración desde tu móvil).
// ═══════════════════════════════════════════════════════════════════════════
#define WIFI_SSID     ""       // Ej: "MiFibra-5G"
#define WIFI_PASS     ""       // Ej: "clave1234"

// Tiempo máximo intentando conectar al Wi-Fi antes de iniciar portal cautivo (segundos)
#define WIFI_TIMEOUT_SEC   15

// Nombre de la red Wi-Fi que emite el ESP32 si no hay conexión configurada
#define AP_SSID            "Letterdeck-Setup"

// ═══════════════════════════════════════════════════════════════════════════
//  INTERVALO Y HORARIO
// ═══════════════════════════════════════════════════════════════════════════
// Tiempo entre recomendaciones automáticas (en segundos)
#define SLIDE_INTERVAL_SEC 35   // valor por defecto; se cambia en el portal (10-600 s)

// Zona horaria (España peninsular: GMT+1 en invierno, GMT+2 en verano)
#define NTP_SERVER         "pool.ntp.org"
#define GMT_OFFSET_SEC     3600
#define DAYLIGHT_OFFSET    3600
// Zona horaria con cambio de horario automatico (Espana peninsular)
#define TZ_INFO            "CET-1CEST,M3.5.0,M10.5.0/3"

// ═══════════════════════════════════════════════════════════════════════════
//  FEED ONLINE DINÁMICO — TODAVÍA NO IMPLEMENTADO
//  Reservado para descargar recomendaciones (data/feed.json). De momento el
//  firmware no lo lee y siempre usa el catálogo integrado en movies_db.h.
// ═══════════════════════════════════════════════════════════════════════════
#define ONLINE_FEED_URL    ""

// ═══════════════════════════════════════════════════════════════════════════
//  VERSION, RED LOCAL Y ACTUALIZACION OTA
// ═══════════════════════════════════════════════════════════════════════════
#define FW_VERSION         "2.0"
// Nombre en la red de casa: http://letterdeck.local  (mDNS). Tambien es el
// nombre para la actualizacion OTA; la clave OTA es la clave del portal
// (se ve en la pantalla de Ajustes: manten pulsada la pantalla 1 s).
#define MDNS_NAME          "letterdeck"

// ═══════════════════════════════════════════════════════════════════════════
//  BRILLO Y MODO NOCHE
// ═══════════════════════════════════════════════════════════════════════════
#define DEFAULT_BRIGHTNESS 100  // % (se cambia desde Ajustes o el portal)
#define NIGHT_START_HOUR   23   // desde las 23:00...
#define NIGHT_END_HOUR     8    // ...hasta las 08:00
#define NIGHT_BRIGHTNESS   12   // % de brillo durante la noche
#define NIGHT_WAKE_SEC     30   // al tocar de noche, brillo normal durante 30 s
#define BACKLIGHT_PWM_CH   4    // canal LEDC para la retroiluminacion (pin 21)

// Pulsacion larga para abrir los Ajustes (ms)
#define LONG_PRESS_MS      900

// ═══════════════════════════════════════════════════════════════════════════
//  HARDWARE Y ROTACIÓN (ESP32-2432S028 / ST7789)
// ═══════════════════════════════════════════════════════════════════════════
#define TFT_ROTATION       1    // 1 = Horizontal 320x240 (cable a la derecha), 3 = 180°

// Pines del táctil XPT2046 (bus HSPI dedicado)
#define XPT2046_CLK        25
#define XPT2046_CS         33
#define XPT2046_MOSI       32
#define XPT2046_MISO       39
#define XPT2046_IRQ        36

// Dimensiones de pantalla
#define SCREEN_W           320
#define SCREEN_H           240
