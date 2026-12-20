#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <time.h>
#include <TFT_eSPI.h>
#include <TJpg_Decoder.h>

#include "config.h"
#include "movies_db.h"
#include "ui_cinema.h"
#include "poster_fetcher.h"
#include "touch_controller.h"
#include "movie_catalog.h"
#include "ui_themes.h"
#include "settings_ui.h"
#include "touch_calibration.h"

// ═══════════════════════════════════════════════════════════════════════════
//  OBJETOS GLOBALES
// ═══════════════════════════════════════════════════════════════════════════
TFT_eSPI        tft = TFT_eSPI();
CinemaUI        ui(tft);            // tema 0: diseno original (ui_cinema.h)
ThemeUI         themeUi(tft);       // temas 1..6 (ui_themes.h)
SettingsUI      settingsUi(tft);
PosterFetcher   posterFetcher(tft);
CinemaTouch     touchController;
MovieCatalog    catalog(touchController);   // integradas + microSD
WebServer       webServer(80);
Preferences     prefs;

static const char* MONTH_NAMES_ES[] = {
    "ENE", "FEB", "MAR", "ABR", "MAY", "JUN",
    "JUL", "AGO", "SEP", "OCT", "NOV", "DIC"
};
static const char* MONTH_NAMES_EN[] = {
    "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
    "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
};

// Estado del recomendador de cine
static AppLanguage   currentLang       = LANG_ES;
static MovieView     currentView       = VIEW_QUOTE;
static int           currentMovieIdx   = 0;
static int           filmOfTheDayIdx   = 0;
static char          currentDateStr[16] = "";
static int           lastDayRecorded   = -1;
static int           lastMinuteDrawn   = -1;
static unsigned long lastSlideChange   = 0;
static bool          wifiConnected     = false;
static bool          apModeActive      = false;
static bool          timeValid         = false;
static MovieTheme    activeSeasonTheme = THEME_HALLOWEEN;

// Ajustes de usuario (NVS "cyd-cinema": se mantiene el nombre antiguo para no perder Wi-Fi, tema y calibracion)
static uint8_t       uiTheme           = UI_CLASSIC;
static uint8_t       brightnessPct     = DEFAULT_BRIGHTNESS;
static bool          nightDimEnabled   = true;
static bool          showClock         = true;
static uint16_t      slideIntervalSec  = SLIDE_INTERVAL_SEC;
static bool          duoAlt            = false;  // tema 9: false = Panoramico, true = Ficha tecnica
static int           lastShownIdx      = -1;     // pelicula en pantalla (para el fundido al cambiar)

// Temas 7..9: cita y curiosidad a la vez; la "vista" solo elige curiosidad o sinopsis
static inline bool isDualTextTheme(uint8_t t) { return t == UI_WIDE || t == UI_SHEET || t == UI_DUO; }

// Estado Wi-Fi / portal de configuracion
static String        savedSsid;
static String        savedPass;
static String        apPassword;                 // clave WPA2 del portal y de OTA (aleatoria, en NVS)
static bool          webServerStarted  = false;
static bool          netServicesStarted = false; // mDNS + OTA
static bool          apForced          = false;  // abierto a mano con BOOT
static uint32_t      apOpenedAt        = 0;
static uint32_t      lastStaRetry      = 0;
static bool          showingSetupInfo  = false;  // pantalla con red/clave del portal
static uint32_t      setupInfoUntil    = 0;
static constexpr int PIN_BOOT          = 0;      // boton BOOT de la CYD

// Pantallas superpuestas
static bool          settingsOpen      = false;
static uint32_t      settingsTouchedAt = 0;
static bool          otaInProgress     = false;
static bool          needRedraw        = false;

// Brillo
static int16_t       appliedBrightness = -1;   // -1 = aun no escrito: fuerza el primer ledcWrite
static uint32_t      nightWakeUntil    = 0;

void displayMovie(int idx);
void nextMovie();
void prevMovie();
void updateCalendarAndSeason();
static void applyBrightness();

// ═══════════════════════════════════════════════════════════════════════════
//  AJUSTES PERSISTENTES
// ═══════════════════════════════════════════════════════════════════════════
static void loadUserSettings() {
    prefs.begin("cyd-cinema", true);
    uint8_t t = prefs.getUChar("theme", UI_CLASSIC);
    uint8_t b = prefs.getUChar("bri", DEFAULT_BRIGHTNESS);
    uint8_t n = prefs.getUChar("night", 1);
    uint8_t c = prefs.getUChar("clock", 1);
    uint16_t sl = prefs.getUShort("slide", SLIDE_INTERVAL_SEC);
    prefs.end();
    // Validar todo lo leido: un valor corrupto no debe dejar la pantalla rara
    uiTheme          = (t < UI_THEME_COUNT) ? t : UI_CLASSIC;
    brightnessPct    = (b >= 5 && b <= 100) ? b : DEFAULT_BRIGHTNESS;
    nightDimEnabled  = (n != 0);
    showClock        = (c != 0);
    slideIntervalSec = (sl >= 10 && sl <= 600) ? sl : SLIDE_INTERVAL_SEC;
}

static void saveUserSettings() {
    prefs.begin("cyd-cinema", false);
    prefs.putUChar("theme", uiTheme);
    prefs.putUChar("bri", brightnessPct);
    prefs.putUChar("night", nightDimEnabled ? 1 : 0);
    prefs.putUChar("clock", showClock ? 1 : 0);
    prefs.putUShort("slide", slideIntervalSec);
    prefs.putUChar("lang", (uint8_t)currentLang);
    prefs.end();
}

// ═══════════════════════════════════════════════════════════════════════════
//  SEGURIDAD DEL SERVIDOR WEB
//  - Solo se aceptan peticiones dirigidas a la IP del propio dispositivo o a
//    su nombre mDNS (letterdeck.local): bloquea ataques de "DNS rebinding".
//  - Si el navegador manda cabecera Origin, debe coincidir con ese host
//    (bloquea que una web cualquiera envie el formulario por ti: CSRF).
//  - La red Wi-Fi solo se puede cambiar conectandose al portal del propio
//    dispositivo, nunca desde la red de casa.
// ═══════════════════════════════════════════════════════════════════════════
static bool requestFromAP() {
    return apModeActive && webServer.client().localIP() == WiFi.softAPIP();
}

static bool requestAllowed() {
    String host = webServer.hostHeader();
    host.toLowerCase();
    if (host.endsWith(":80")) host.remove(host.length() - 3);
    bool sta = (WiFi.status() == WL_CONNECTED);
    bool hostOk = (apModeActive && host == WiFi.softAPIP().toString()) ||
                  (sta && host == WiFi.localIP().toString()) ||
                  (sta && host == MDNS_NAME ".local");
    if (!hostOk) return false;
    if (webServer.hasHeader("Origin")) {
        String origin = webServer.header("Origin");
        origin.toLowerCase();
        if (origin != "http://" + host && origin != "http://" + host + ":80") return false;
    }
    return true;
}

static void rejectRequest() {
    webServer.send(403, "text/plain", "Forbidden");
}

static String makeApPassword() {
    static const char charset[] = "abcdefghjkmnpqrstuvwxyz23456789";  // sin caracteres ambiguos
    char buf[9];
    for (int i = 0; i < 8; i++) buf[i] = charset[esp_random() % (sizeof(charset) - 1)];
    buf[8] = '\0';
    return String(buf);
}

static String htmlEscape(const String& in) {
    String out;
    out.reserve(in.length() + 8);
    for (size_t i = 0; i < in.length(); i++) {
        char c = in[i];
        if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '&') out += "&amp;";
        else if (c == '"') out += "&quot;";
        else if (c == '\'') out += "&#39;";
        else out += c;
    }
    return out;
}

// ═══════════════════════════════════════════════════════════════════════════
//  PORTAL CAUTIVO / CONFIGURACION WEB
// ═══════════════════════════════════════════════════════════════════════════
void handleRoot() {
    if (!requestAllowed()) { rejectRequest(); return; }
    String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Letterdeck</title>
  <style>
    body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; background: #14181C; color: #FFF; margin: 0; padding: 20px; text-align: center; }
    .card { background: #1F252B; border: 1px solid #2C343D; border-radius: 12px; padding: 24px; max-width: 400px; margin: 0 auto 16px; box-shadow: 0 8px 24px rgba(0,0,0,0.5); text-align: left; }
    h1 { color: #00E054; margin-top: 0; font-size: 22px; text-align: center; }
    label { color: #9AB0BE; font-size: 13px; font-weight: bold; text-transform: uppercase; display: block; margin-top: 14px; margin-bottom: 4px; }
    input[type="text"], input[type="password"], input[type="number"], select { width: 100%; padding: 10px; border: 1px solid #2C343D; border-radius: 6px; background: #14181C; color: #FFF; box-sizing: border-box; font-size: 14px; }
    input[type="range"] { width: 100%; }
    .chk { display: flex; align-items: center; gap: 8px; margin-top: 12px; color: #FFF; font-size: 14px; text-transform: none; font-weight: normal; }
    button { background: #00E054; color: #14181C; border: none; font-weight: bold; width: 100%; padding: 12px; border-radius: 6px; font-size: 15px; cursor: pointer; margin-top: 20px; }
    button.sec { background: #2C343D; color: #FFF; margin-top: 8px; }
    button:hover { filter: brightness(1.1); }
    .note { color: #6F8290; font-size: 12px; margin-top: 8px; line-height: 1.4; }
    .now { color: #FFF; font-size: 15px; margin: 4px 0 0; }
  </style>
</head>
<body>
  <div class="card">
    <h1>Letterdeck</h1>
)rawliteral";

    const MovieItem& m = catalog.get(currentMovieIdx);
    html += "<label>En pantalla</label><p class='now'>" + htmlEscape(cleanText(m.title)) + " (" + String(m.year) + ")</p>";
    html += R"rawliteral(
    <form method="POST" action="/next"><button class="sec" type="submit">Siguiente pelicula &gt;</button></form>
    <form method="POST" action="/save">
      <input type="hidden" name="cfg" value="1">
      <label>Diseno de pantalla</label>
      <select name="theme">
)rawliteral";
    for (uint8_t t = 0; t < UI_THEME_COUNT; t++) {
        html += "<option value='" + String(t) + "'" + (t == uiTheme ? " selected" : "") + ">" +
                String(t) + " - " + uiThemeName(t, LANG_ES) + "</option>";
    }
    html += "</select><label>Idioma / Language</label><select name='lang'>";
    html += String("<option value='0'") + (currentLang == LANG_ES ? " selected" : "") + ">Espanol (ES)</option>";
    html += String("<option value='1'") + (currentLang == LANG_EN ? " selected" : "") + ">English (EN)</option>";
    html += "</select>";

    html += "<label>Brillo (" + String(brightnessPct) + " %)</label>";
    html += "<input type='range' name='bri' min='5' max='100' step='5' value='" + String(brightnessPct) + "'>";
    html += String("<label class='chk'><input type='checkbox' name='night' value='1'") + (nightDimEnabled ? " checked" : "") +
            "> Bajar el brillo por la noche (" + String(NIGHT_START_HOUR) + ":00 - " + String(NIGHT_END_HOUR) + ":00)</label>";
    html += String("<label class='chk'><input type='checkbox' name='clock' value='1'") + (showClock ? " checked" : "") +
            "> Mostrar la hora (temas 1-6)</label>";
    html += "<label>Segundos entre pases (10-600)</label>";
    html += "<input type='number' name='slide' min='10' max='600' value='" + String(slideIntervalSec) + "'>";

    if (requestFromAP()) {
        html += R"rawliteral(
      <label>Red Wi-Fi (SSID)</label>
      <input type="text" name="ssid" placeholder="Nombre de red" maxlength="32">

      <label>Contrasena Wi-Fi</label>
      <input type="password" name="pass" placeholder="Clave Wi-Fi" maxlength="63">
)rawliteral";
    } else {
        html += "<p class='note'>Para cambiar la red Wi-Fi manten pulsado BOOT 3 s y conectate a la red " AP_SSID ".</p>";
    }

    html += R"rawliteral(
      <button type="submit">Guardar</button>
    </form>
    <p class="note">En la pantalla: toca a la izquierda para cambiar entre cita, curiosidad y sinopsis; a la derecha para pasar de pelicula. Manten pulsado 1 s para abrir los Ajustes.</p>
)rawliteral";
    html += "<p class='note'>Version " FW_VERSION " &middot; http://" MDNS_NAME ".local &middot; " + String(catalog.count()) +
            " peliculas &middot; encendido hace " + String(millis() / 60000UL) + " min</p>";
    html += "</div></body></html>";

    webServer.send(200, "text/html", html);
}

void handleSave() {
    if (!requestAllowed()) { rejectRequest(); return; }
    if (webServer.hasArg("lang")) {
        int v = webServer.arg("lang").toInt();
        if (v == LANG_ES || v == LANG_EN) currentLang = (AppLanguage)v;
    }
    if (webServer.hasArg("cfg")) {
        // Cada valor se valida; uno fuera de rango se ignora y se queda el anterior
        if (webServer.hasArg("theme")) {
            long t = webServer.arg("theme").toInt();
            if (t >= 0 && t < UI_THEME_COUNT) uiTheme = (uint8_t)t;
        }
        if (webServer.hasArg("bri")) {
            long b = webServer.arg("bri").toInt();
            if (b >= 5 && b <= 100) brightnessPct = (uint8_t)b;
        }
        if (webServer.hasArg("slide")) {
            long sl = webServer.arg("slide").toInt();
            if (sl >= 10 && sl <= 600) slideIntervalSec = (uint16_t)sl;
        }
        nightDimEnabled = webServer.hasArg("night");   // casilla sin marcar = no se envia
        showClock       = webServer.hasArg("clock");
    }
    saveUserSettings();

    String newSsid = webServer.arg("ssid");
    String newPass = webServer.arg("pass");
    bool wifiChanged = false;
    // La red solo se cambia desde el portal propio y con longitudes validas (WPA2: 8-63)
    if (requestFromAP() && newSsid.length() > 0 && newSsid.length() <= 32 &&
        (newPass.length() == 0 || (newPass.length() >= 8 && newPass.length() <= 63))) {
        prefs.begin("cyd-cinema", false);
        prefs.putString("ssid", newSsid);
        prefs.putString("pass", newPass);
        prefs.end();
        wifiChanged = true;
    }

    webServer.send(200, "text/html",
        "<html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width, initial-scale=1'></head>"
        "<body style='background:#14181C;color:#00E054;text-align:center;padding:40px;font-family:sans-serif'>"
        "<h2>Ajustes guardados</h2><p><a style='color:#9AB0BE' href='/'>Volver</a></p></body></html>");

    showingSetupInfo = false;
    settingsOpen = false;
    applyBrightness();
    updateCalendarAndSeason();
    displayMovie(currentMovieIdx);

    if (wifiChanged) {
        delay(1000);
        ESP.restart();
    }
}

void handleNext() {
    if (!requestAllowed()) { rejectRequest(); return; }
    webServer.sendHeader("Location", "/");
    webServer.send(303);
    if (!showingSetupInfo && !settingsOpen && !otaInProgress) nextMovie();
}

static void startWebServerOnce() {
    if (webServerStarted) return;
    static const char* headerKeys[] = {"Origin"};
    webServer.collectHeaders(headerKeys, 1);
    webServer.on("/", handleRoot);
    webServer.on("/save", HTTP_POST, handleSave);
    webServer.on("/next", HTTP_POST, handleNext);
    webServer.begin();
    webServerStarted = true;
}

// ═══════════════════════════════════════════════════════════════════════════
//  mDNS (letterdeck.local) + ACTUALIZACION OTA (con la clave del portal)
// ═══════════════════════════════════════════════════════════════════════════
static void drawOtaScreen(int pct) {
    static int lastPct = -1;
    if (pct == 0 || lastPct < 0) {
        tft.fillScreen(CLR_LB_BG);
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(CLR_LB_GREEN, CLR_LB_BG);
        tft.drawString(currentLang == LANG_EN ? "Updating firmware" : "Actualizando firmware", SCREEN_W / 2, 90, 4);
        tft.setTextColor(CLR_LB_MUTED, CLR_LB_BG);
        tft.drawString(currentLang == LANG_EN ? "Do not unplug" : "No desenchufes", SCREEN_W / 2, 122, 2);
        tft.drawRoundRect(40, 146, 240, 14, 7, CLR_LB_BORDER);
        lastPct = 0;
    }
    if (pct != lastPct) {
        tft.fillRoundRect(42, 148, max(8, 236 * pct / 100), 10, 5, CLR_LB_GREEN);
        char b[8];
        snprintf(b, sizeof(b), " %d%% ", pct);
        tft.setTextColor(CLR_LB_WHITE, CLR_LB_BG);
        tft.drawString(b, SCREEN_W / 2, 180, 2);
        lastPct = pct;
    }
}

static void startNetServices() {
    if (netServicesStarted || WiFi.status() != WL_CONNECTED) return;
    ArduinoOTA.setHostname(MDNS_NAME);          // tambien arranca mDNS con este nombre
    ArduinoOTA.setPassword(apPassword.c_str());
    ArduinoOTA.onStart([]() {
        otaInProgress = true;
        ledcWrite(BACKLIGHT_PWM_CH, 255);
        Serial.println("[OTA] Inicio de actualizacion");
        drawOtaScreen(0);
    });
    ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
        if (total) drawOtaScreen((int)(done * 100ULL / total));
    });
    ArduinoOTA.onEnd([]() {
        Serial.println("[OTA] Completada, reiniciando");
        tft.setTextColor(CLR_LB_WHITE, CLR_LB_BG);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(currentLang == LANG_EN ? "Restarting..." : "Reiniciando...", SCREEN_W / 2, 210, 2);
    });
    ArduinoOTA.onError([](ota_error_t err) {
        Serial.printf("[OTA] Error %u\n", (unsigned)err);
        otaInProgress = false;
        needRedraw = true;
    });
    ArduinoOTA.begin();
    MDNS.addService("http", "tcp", 80);
    netServicesStarted = true;
    Serial.printf("[Red] http://%s.local  (OTA activo, clave = clave del portal)\n", MDNS_NAME);
}

// Pantalla con los datos para conectarse al portal (se quita tocando o a los 60 s)
static void showSetupScreen() {
    bool en = (currentLang == LANG_EN);
    tft.fillScreen(CLR_LB_BG);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(CLR_LB_GREEN, CLR_LB_BG);
    tft.drawString(en ? "Wi-Fi setup" : "Configurar Wi-Fi", SCREEN_W / 2, 28, 4);
    tft.setTextColor(CLR_LB_MUTED, CLR_LB_BG);
    tft.drawString(en ? "Network" : "Red", SCREEN_W / 2, 66, 2);
    tft.setTextColor(CLR_LB_WHITE, CLR_LB_BG);
    tft.drawString(AP_SSID, SCREEN_W / 2, 88, 4);
    tft.setTextColor(CLR_LB_MUTED, CLR_LB_BG);
    tft.drawString(en ? "Password" : "Clave", SCREEN_W / 2, 120, 2);
    tft.setTextColor(CLR_LB_WHITE, CLR_LB_BG);
    tft.drawString(apPassword, SCREEN_W / 2, 142, 4);
    tft.setTextColor(CLR_LB_MUTED, CLR_LB_BG);
    tft.drawString(en ? "Then open http://" : "Luego abre http://", SCREEN_W / 2 - 40, 180, 2);
    tft.drawString(WiFi.softAPIP().toString(), SCREEN_W / 2 + 62, 180, 2);
    tft.drawString(en ? "Touch the screen to continue" : "Toca la pantalla para continuar", SCREEN_W / 2, 220, 2);
    showingSetupInfo = true;
    settingsOpen = false;
    setupInfoUntil = millis() + 60000UL;
}

void startConfigAP(bool forced) {
    apForced = forced;
    apOpenedAt = millis();
    if (!apModeActive) {
        apModeActive = true;
        // AP + STA: el portal queda accesible y, si hay una red guardada, se sigue
        // intentando conectar en segundo plano (por si el router solo estaba apagado).
        WiFi.mode(WIFI_AP_STA);
        WiFi.softAP(AP_SSID, apPassword.c_str());
    }
    startWebServerOnce();

    IPAddress IP = WiFi.softAPIP();
    Serial.println("\n[Wi-Fi AP] Modo configuracion iniciado");
    Serial.printf("[Wi-Fi AP] Conectate a '%s' (clave %s) y entra en http://%s\n",
                  AP_SSID, apPassword.c_str(), IP.toString().c_str());
}

static void closeConfigAP() {
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    apModeActive = false;
    apForced = false;
    Serial.println("[Wi-Fi AP] Portal cerrado");
}

// Llamado desde loop(): reintenta la red guardada y cierra el portal cuando ya no hace falta
static void maintainWifi() {
    if (!apModeActive) return;
    bool clients = WiFi.softAPgetStationNum() > 0;

    if (WiFi.status() == WL_CONNECTED) {
        if (!wifiConnected) {
            wifiConnected = true;
            Serial.printf("[Wi-Fi] Conectado en segundo plano. IP: %s\n", WiFi.localIP().toString().c_str());
            configTzTime(TZ_INFO, NTP_SERVER);   // la hora llegara sola; loop() redibuja al recibirla
            startNetServices();
        }
        uint32_t keepOpen = apForced ? 10UL * 60UL * 1000UL : 0;
        if (!clients && millis() - apOpenedAt >= keepOpen) {
            closeConfigAP();
            if (showingSetupInfo) {
                showingSetupInfo = false;
                displayMovie(currentMovieIdx);
            }
        }
    } else if (savedSsid.length() > 0 && !clients && millis() - lastStaRetry > 30000UL) {
        lastStaRetry = millis();
        WiFi.begin(savedSsid.c_str(), savedPass.c_str());
    }
}

// Mantener BOOT pulsado 3 s abre el portal de configuracion en cualquier momento
static void checkBootLongPress() {
    static uint32_t pressedSince = 0;
    if (digitalRead(PIN_BOOT) == LOW) {
        if (pressedSince == 0) pressedSince = millis();
        else if (millis() - pressedSince > 3000) {
            pressedSince = 0;
            startConfigAP(true);
            showSetupScreen();
            while (digitalRead(PIN_BOOT) == LOW) delay(10);
        }
    } else {
        pressedSince = 0;
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  BRILLO (PWM en la retroiluminacion) Y MODO NOCHE
// ═══════════════════════════════════════════════════════════════════════════
static bool isNightNow() {
    if (!nightDimEnabled || !timeValid) return false;
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    int h = t.tm_hour;
    if (NIGHT_START_HOUR > NIGHT_END_HOUR) return h >= NIGHT_START_HOUR || h < NIGHT_END_HOUR;
    return h >= NIGHT_START_HOUR && h < NIGHT_END_HOUR;
}

static void applyBrightness() {
    uint8_t pct = brightnessPct;
    if (isNightNow() && (int32_t)(millis() - nightWakeUntil) >= 0 && !settingsOpen) {
        pct = min<uint8_t>(pct, NIGHT_BRIGHTNESS);
    }
    uint8_t duty = (uint8_t)((uint16_t)pct * 255 / 100);
    if (duty != appliedBrightness) {
        ledcWrite(BACKLIGHT_PWM_CH, duty);
        appliedBrightness = duty;
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  CALENDARIO DINAMICO Y TEMPORADAS
// ═══════════════════════════════════════════════════════════════════════════
void updateCalendarAndSeason() {
    time_t now = time(nullptr);
    struct tm timeinfo;
    if (localtime_r(&now, &timeinfo) && timeinfo.tm_year > (2020 - 1900)) {
        int month = timeinfo.tm_mon + 1; // 1 - 12
        int day   = timeinfo.tm_mday;
        int yday  = timeinfo.tm_yday;    // 0 - 365

        if (currentLang == LANG_EN) {
            snprintf(currentDateStr, sizeof(currentDateStr), "%s %02d", MONTH_NAMES_EN[timeinfo.tm_mon], day);
        } else {
            snprintf(currentDateStr, sizeof(currentDateStr), "%02d %s", day, MONTH_NAMES_ES[timeinfo.tm_mon]);
        }

        // Pelicula destacada del dia segun el calendario de 365 dias
        filmOfTheDayIdx = yday % catalog.count();

        // 1. Halloween y Terror (15 Oct - 4 Nov)
        if ((month == 10 && day >= 15) || (month == 11 && day <= 4)) {
            activeSeasonTheme = THEME_HALLOWEEN;
        }
        // 2. Cine Navideno (1 Dic - 6 Ene)
        else if (month == 12 || (month == 1 && day <= 6)) {
            activeSeasonTheme = THEME_CHRISTMAS;
        }
        // 3. Temporada Premios Oscar y Grandes Obras (15 Ene - 15 Mar)
        else if ((month == 1 && day > 6) || month == 2 || (month == 3 && day <= 15)) {
            activeSeasonTheme = THEME_OSCARS;
        }
        // 4. Resto del ano: Catalogo continuo
        else {
            activeSeasonTheme = THEME_ALL_YEAR;
        }
    } else {
        if (currentLang == LANG_EN) snprintf(currentDateStr, sizeof(currentDateStr), "OCT 31");
        else snprintf(currentDateStr, sizeof(currentDateStr), "31 OCT");
        activeSeasonTheme = THEME_HALLOWEEN;
        filmOfTheDayIdx = 0;
    }
}

// Pelicula con la que empezar: la del dia si es de la temporada; si no, la primera de la temporada
static int pickStartMovie() {
    if (activeSeasonTheme == THEME_ALL_YEAR) return filmOfTheDayIdx;
    if (catalog.theme(filmOfTheDayIdx) == activeSeasonTheme) return filmOfTheDayIdx;
    for (int i = 0; i < catalog.count(); i++) {
        if (catalog.theme(i) == activeSeasonTheme) return i;
    }
    return 0;
}

// ═══════════════════════════════════════════════════════════════════════════
//  RENDERIZADO Y NAVEGACION CINE
// ═══════════════════════════════════════════════════════════════════════════
static ScreenInfo makeScreenInfo() {
    ScreenInfo s;
    s.movie     = &catalog.get(currentMovieIdx);
    s.view      = currentView;
    s.lang      = currentLang;
    s.filmOfDay = (currentMovieIdx == filmOfTheDayIdx);
    s.showClock = showClock;
    s.timeValid = timeValid;
    time_t now = time(nullptr);
    localtime_r(&now, &s.now);
    s.index     = currentMovieIdx;
    s.total     = catalog.count();
    s.altLayout = duoAlt;
    return s;
}

// Fundido de la retroiluminacion (transicion "a negro" de los temas 7..9).
// Curva cuadratica: el ojo percibe el PWM lineal como un salto brusco al final.
static void fadeBacklight(bool out) {
    int target = (appliedBrightness >= 0) ? appliedBrightness : 255;
    const int steps = 14;
    for (int i = 1; i <= steps; i++) {
        int f = out ? (steps - i) : i;
        ledcWrite(BACKLIGHT_PWM_CH, target * f * f / (steps * steps));
        delay(16);
    }
    ledcWrite(BACKLIGHT_PWM_CH, out ? 0 : target);
}

void displayMovie(int idx) {
    if (idx < 0) idx = catalog.count() - 1;
    if (idx >= catalog.count()) idx = 0;
    currentMovieIdx = idx;
    // Temas 7..9: al cambiar de pelicula, fundido a negro y vuelta (como en el cine)
    bool fade = isDualTextTheme(uiTheme) && lastShownIdx >= 0 && idx != lastShownIdx;
    lastShownIdx = idx;
    if (fade) fadeBacklight(true);

    const MovieItem& movie = catalog.get(currentMovieIdx);
    bool isFilmOfDay = (currentMovieIdx == filmOfTheDayIdx);
    const char* viewName = (currentView == VIEW_QUOTE) ? "Cita" : (currentView == VIEW_CURIOSITY ? "Curiosidad" : "Sinopsis");
    Serial.printf("\n[Cine] Mostrando: %s (%d) [%s] (%s | %s | tema %u)\n",
                  movie.title, movie.year, movie.getTag(currentLang),
                  (currentLang == LANG_EN ? "EN" : "ES"), viewName, uiTheme);

    if (uiTheme == UI_CLASSIC) {
        // ── Tema 0: diseno original, sin cambios ──
        // 1. Limpieza de pantalla completa
        tft.fillScreen(CLR_LB_BG);

        // 2. Dibujar interfaz, badges, valoracion y contenido segun idioma
        ui.renderMovie(movie, currentView, currentDateStr, isFilmOfDay, currentLang);

        // 3. Renderizar el poster oficial JPEG
        bool posterDrawn = false;
        if (movie.posterData && movie.posterLen > 0) {
            TJpgDec.drawJpg(POSTER_X, POSTER_Y, movie.posterData, movie.posterLen);
            tft.drawRoundRect(POSTER_X - 1, POSTER_Y - 1, POSTER_W + 2, POSTER_H + 2, 4, CLR_LB_BORDER);
            posterDrawn = true;
        } else if (wifiConnected && movie.posterUrl && strlen(movie.posterUrl) > 10) {
            posterDrawn = posterFetcher.fetchAndDisplay(movie.posterUrl);
        }

        if (!posterDrawn) {
            ui.drawPlaceholderPoster(movie);
        }
    } else {
        themeUi.render(uiTheme, makeScreenInfo());
    }
    if (fade) fadeBacklight(false);

    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    lastMinuteDrawn = t.tm_min;
    lastSlideChange = millis();
}

// En temporada (Halloween, Navidad, Oscar) no salen solo las de la temporada:
// temporada -> cine de autor -> temporada -> otro clasico -> ... Cada grupo
// lleva su propio cursor para recorrerlo entero sin repetir.
enum PickGroup : uint8_t { PICK_SEASON, PICK_AUTEUR, PICK_CINEMA };
static uint8_t pickTurn = 0;
static int     pickCursor[3] = {-1, -1, -1};

static bool inGroup(MovieTheme t, PickGroup g) {
    switch (g) {
        case PICK_SEASON: return t == activeSeasonTheme;
        case PICK_AUTEUR: return t == THEME_AUTEUR;
        default:          return t != THEME_HALLOWEEN && t != THEME_CHRISTMAS &&
                                 t != THEME_AUTEUR && t != activeSeasonTheme;
    }
}

// Siguiente pelicula del grupo desde su cursor; -1 si el grupo esta vacio
static int nextInGroup(PickGroup g, int from, int dir) {
    const int total = catalog.count();
    int idx = pickCursor[g] < 0 ? from : pickCursor[g];
    for (int tries = 0; tries < total; tries++) {
        idx = (idx + dir + total) % total;
        if (inGroup(catalog.theme(idx), g)) { pickCursor[g] = idx; return idx; }
    }
    return -1;
}

static int stepMovie(int from, int dir) {
    const int total = catalog.count();
    if (activeSeasonTheme == THEME_ALL_YEAR) return (from + dir + total) % total;
    static const PickGroup ORDER[4] = {PICK_SEASON, PICK_AUTEUR, PICK_SEASON, PICK_CINEMA};
    for (int k = 0; k < 4; k++) {           // salta los grupos vacios (p. ej. sin microSD)
        pickTurn = (pickTurn + 1) % 4;
        int idx = nextInGroup(ORDER[pickTurn], from, dir);
        if (idx >= 0) return idx;
    }
    return (from + dir + total) % total;
}

// Tema 9: el diseno solo cambia al pasar de pelicula, nunca con la misma en pantalla
void nextMovie() {
    currentView = VIEW_QUOTE;
    if (uiTheme == UI_DUO) duoAlt = !duoAlt;
    displayMovie(stepMovie(currentMovieIdx, +1));
}

void prevMovie() {
    currentView = VIEW_QUOTE;
    if (uiTheme == UI_DUO) duoAlt = !duoAlt;
    displayMovie(stepMovie(currentMovieIdx, -1));
}

// Cambio de vista: en los temas 7..9 solo se repinta el bloque de curiosidad/sinopsis
static void showView() {
    if (isDualTextTheme(uiTheme) && themeUi.updateSecond(uiTheme, makeScreenInfo())) {
        lastSlideChange = millis();
        Serial.printf("[Cine] Vista: %s\n", currentView == VIEW_SYNOPSIS ? "Sinopsis" : "Curiosidad");
        return;
    }
    displayMovie(currentMovieIdx);
}

// ═══════════════════════════════════════════════════════════════════════════
//  AJUSTES EN PANTALLA
// ═══════════════════════════════════════════════════════════════════════════
static void drawSettings() {
    UserSettings st{uiTheme, currentLang, brightnessPct, nightDimEnabled, showClock};
    String ip = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : String("");
    settingsUi.draw(st, ip, MDNS_NAME, apPassword, NIGHT_START_HOUR, NIGHT_END_HOUR, FW_VERSION);
}

static void openSettings() {
    settingsOpen = true;
    settingsTouchedAt = millis();
    applyBrightness();
    drawSettings();
}

static void closeSettings() {
    settingsOpen = false;
    saveUserSettings();
    applyBrightness();
    updateCalendarAndSeason();
    displayMovie(currentMovieIdx);
}

static void settingsTap(int x, int y) {
    settingsTouchedAt = millis();
    switch (settingsUi.hit(x, y)) {
        case SET_THEME_PREV:   uiTheme = (uiTheme + UI_THEME_COUNT - 1) % UI_THEME_COUNT; break;
        case SET_THEME_NEXT:   uiTheme = (uiTheme + 1) % UI_THEME_COUNT; break;
        case SET_LANG_ES:      currentLang = LANG_ES; break;
        case SET_LANG_EN:      currentLang = LANG_EN; break;
        case SET_BRIGHT_DOWN:  brightnessPct = max(5, brightnessPct - 10); applyBrightness(); break;
        case SET_BRIGHT_UP:    brightnessPct = min(100, brightnessPct + 10); applyBrightness(); break;
        case SET_NIGHT_TOGGLE: nightDimEnabled = !nightDimEnabled; break;
        case SET_CLOCK_TOGGLE: showClock = !showClock; break;
        case SET_CALIBRATE:
            runTouchCalibration(tft, touchController, prefs, "cyd-cinema");
            settingsTouchedAt = millis();
            break;
        case SET_DONE:         closeSettings(); return;
        default:               return;
    }
    drawSettings();
}

// ═══════════════════════════════════════════════════════════════════════════
//  TACTIL: toque corto (al soltar) y pulsacion larga (abre Ajustes)
// ═══════════════════════════════════════════════════════════════════════════
static void onTap(int x, int y) {
    if (showingSetupInfo) {
        showingSetupInfo = false;
        displayMovie(currentMovieIdx);
        return;
    }
    if (settingsOpen) { settingsTap(x, y); return; }

    if (uiTheme == UI_CLASSIC) {
        // Zonas originales del tema 0
        // A) Boton de IDIOMA [ES]/[EN] (barra inferior) o fecha en la esquina superior derecha
        if ((x >= 124 && x <= 165 && y >= 205) || (x >= 260 && y <= 35)) {
            currentLang = (currentLang == LANG_ES) ? LANG_EN : LANG_ES;
            saveUserSettings();
            updateCalendarAndSeason();
            displayMovie(currentMovieIdx);
        }
        // B) Mitad izquierda (poster o boton bajo el poster): Cita -> Curiosidad -> Sinopsis
        else if (x < (POSTER_X + POSTER_W + 12)) {
            currentView = (MovieView)((currentView + 1) % 3);
            displayMovie(currentMovieIdx);
        }
        // C) Mitad derecha: siguiente pelicula
        else {
            nextMovie();
        }
        return;
    }

    // Temas nuevos: izquierda = cambiar vista; derecha = siguiente pelicula
    if (x < THEME_VIEW_ZONE_X) {
        if (isDualTextTheme(uiTheme))   // la cita siempre esta: alterna curiosidad <-> sinopsis
            currentView = (currentView == VIEW_SYNOPSIS) ? VIEW_QUOTE : VIEW_SYNOPSIS;
        else
            currentView = (MovieView)((currentView + 1) % 3);
        showView();
    } else {
        nextMovie();
    }
}

static void pollTouch() {
    static bool     down = false;
    static bool     longFired = false;
    static uint32_t downAt = 0, lastSeen = 0;
    static int      x0 = 0, y0 = 0;

    int x, y;
    uint32_t now = millis();
    if (touchController.readRaw(x, y)) {
        lastSeen = now;
        if (!down) {
            down = true;
            longFired = false;
            downAt = now;
            x0 = x;
            y0 = y;
            // De noche el primer toque solo "despierta" la pantalla un rato
            bool dimmed = isNightNow() && (int32_t)(now - nightWakeUntil) >= 0 && !settingsOpen;
            nightWakeUntil = now + NIGHT_WAKE_SEC * 1000UL;
            if (dimmed) {
                applyBrightness();
                longFired = true;   // no tratarlo como toque
            }
        } else if (!longFired && now - downAt >= LONG_PRESS_MS) {
            longFired = true;
            if (!showingSetupInfo && !settingsOpen) openSettings();
        }
    } else if (down && now - lastSeen > 80) {   // soltado (con margen para rebotes)
        down = false;
        if (!longFired) onTap(x0, y0);
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  COMANDOS POR SERIE (diagnostico y capturas de pantalla)
//    t0..t9  tema    n  siguiente    p  anterior    v  cambiar vista
//    l  idioma       s  captura de pantalla (RLE hex)    c  calibrar tactil    ?  ayuda
// ═══════════════════════════════════════════════════════════════════════════
static void dumpScreen() {
    static uint16_t line[SCREEN_W];
    Serial.printf("\nSCREENSHOT %d %d\n", SCREEN_W, SCREEN_H);
    for (int y = 0; y < SCREEN_H; y++) {
        tft.readRect(0, y, SCREEN_W, 1, line);
        Serial.print('L');
        int i = 0;
        while (i < SCREEN_W) {
            int j = i + 1;
            while (j < SCREEN_W && line[j] == line[i] && j - i < 255) j++;
            Serial.printf("%04X%02X", line[i], j - i);
            i = j;
        }
        Serial.print('\n');
    }
    Serial.println("END");
}

static void handleSerial() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == 't') {
            uint32_t t0 = millis();
            while (!Serial.available() && millis() - t0 < 200) delay(1);
            int d = Serial.available() ? Serial.read() - '0' : -1;
            if (d >= 0 && d < UI_THEME_COUNT) {
                uiTheme = (uint8_t)d;
                saveUserSettings();
                settingsOpen = false;
                showingSetupInfo = false;
                displayMovie(currentMovieIdx);
            }
        } else if (c == 'n') { nextMovie(); }
        else if (c == 'p') { prevMovie(); }
        else if (c == 'v') { currentView = (MovieView)((currentView + 1) % 3); displayMovie(currentMovieIdx); }
        else if (c == 'l') { currentLang = (currentLang == LANG_ES) ? LANG_EN : LANG_ES; updateCalendarAndSeason(); displayMovie(currentMovieIdx); }
        else if (c == 's') { dumpScreen(); }
        else if (c == 'd') { catalog.probe(); }
        else if (c == 'U') { catalog.receiveFile(Serial); }      // subida a la microSD (tools/sd_upload.py)
        else if (c == 'R') {                                     // releer el catalogo de la microSD
            catalog.begin();
            updateCalendarAndSeason();
            if (currentMovieIdx >= catalog.count()) currentMovieIdx = 0;
            displayMovie(currentMovieIdx);
        }
        else if (c == 'c') { runTouchCalibration(tft, touchController, prefs, "cyd-cinema"); displayMovie(currentMovieIdx); }
        else if (c == '?') { Serial.println("[Serie] t0..t9 tema | n/p pelicula | v vista | l idioma | s captura | d microSD | R releer SD | c calibrar tactil"); }
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  SETUP
// ═══════════════════════════════════════════════════════════════════════════
void setup() {
    Serial.setRxBufferSize(4096);   // subidas a la microSD por serie
    Serial.begin(115200);
    delay(100);
    Serial.println("\n--- Letterdeck v" FW_VERSION " (ESP32-2432S028) ---");

    // Inicializar pantalla TFT
    tft.init();
    tft.setRotation(TFT_ROTATION);
    tft.fillScreen(CLR_LB_BG);

    // Retroiluminacion por PWM (para el brillo y el modo noche)
    ledcSetup(BACKLIGHT_PWM_CH, 5000, 8);
    ledcAttachPin(TFT_BL, BACKLIGHT_PWM_CH);
    ledcWrite(BACKLIGHT_PWM_CH, 255);          // encendida desde el primer momento

    // Inicializar controlador tactil (y su calibracion de 4 cruces, si la hay)
    touchController.begin();
    loadTouchCalibration(touchController, prefs, "cyd-cinema");
    catalog.begin();   // peliculas extra de la microSD (si hay tarjeta)

    // Configurar decodificador JPEG
    TJpgDec.setJpgScale(1);
    TJpgDec.setSwapBytes(true);
    TJpgDec.setCallback(tft_output);

    pinMode(PIN_BOOT, INPUT_PULLUP);

    // Leer preferencias guardadas (idioma y Wi-Fi), descartando valores invalidos
    prefs.begin("cyd-cinema", false);
    uint8_t savedLang = prefs.getUChar("lang", (uint8_t)LANG_ES);
    currentLang = (savedLang == LANG_EN) ? LANG_EN : LANG_ES;
    savedSsid = prefs.getString("ssid", WIFI_SSID);
    savedPass = prefs.getString("pass", WIFI_PASS);
    apPassword = prefs.getString("appass", "");
    if (apPassword.length() != 8) {
        apPassword = makeApPassword();
        prefs.putString("appass", apPassword);
    }
    prefs.end();
    loadUserSettings();
    applyBrightness();
    Serial.printf("[Ajustes] tema %u (%s), brillo %u %%, noche %s, hora %s, pase %u s, %u peliculas\n",
                  uiTheme, uiThemeName(uiTheme, LANG_ES), brightnessPct, nightDimEnabled ? "si" : "no",
                  showClock ? "si" : "no", slideIntervalSec, (unsigned)catalog.count());

    bool needSetupScreen = false;
    if (savedSsid.length() > 0) {
        Serial.printf("[Wi-Fi] Conectando a '%s'...\n", savedSsid.c_str());
        WiFi.mode(WIFI_STA);
        WiFi.begin(savedSsid.c_str(), savedPass.c_str());

        int timeout = WIFI_TIMEOUT_SEC * 2;
        while (WiFi.status() != WL_CONNECTED && timeout-- > 0) {
            delay(500);
            Serial.print(".");
        }

        if (WiFi.status() == WL_CONNECTED) {
            wifiConnected = true;
            Serial.println("\n[Wi-Fi] Conectado exitosamente.");
            Serial.printf("[Wi-Fi] IP: %s\n", WiFi.localIP().toString().c_str());

            startWebServerOnce();
            startNetServices();

            configTzTime(TZ_INFO, NTP_SERVER);
            { struct tm ti; getLocalTime(&ti, 8000); }  // esperar la hora real (antes salia "31 OCT")
            updateCalendarAndSeason();
        } else {
            // Antes se quedaba sin Wi-Fi para siempre: ahora abre el portal y sigue reintentando
            Serial.println("\n[Wi-Fi] No se pudo conectar. Abriendo portal (se sigue reintentando cada 30 s).");
            startConfigAP(false);
            lastStaRetry = millis();
            needSetupScreen = true;
            updateCalendarAndSeason();
        }
    } else {
        Serial.println("[Wi-Fi] Sin red configurada. Iniciando portal de configuracion.");
        startConfigAP(false);
        needSetupScreen = true;
        updateCalendarAndSeason();
    }

    {
        time_t now = time(nullptr);
        struct tm t;
        timeValid = localtime_r(&now, &t) && t.tm_year > (2020 - 1900);
        if (timeValid) lastDayRecorded = t.tm_mday;
    }
    applyBrightness();

    currentMovieIdx = pickStartMovie();
    delay(300);
    displayMovie(currentMovieIdx);

    if (needSetupScreen) showSetupScreen();
}

// ═══════════════════════════════════════════════════════════════════════════
//  LOOP
// ═══════════════════════════════════════════════════════════════════════════
void loop() {
    // 1. Red: servidor web, OTA, boton BOOT y estado del Wi-Fi
    webServer.handleClient();
    if (netServicesStarted) ArduinoOTA.handle();
    if (otaInProgress) { delay(1); return; }
    checkBootLongPress();
    maintainWifi();
    handleSerial();

    // 2. Tactil
    pollTouch();

    if (needRedraw) {          // p. ej. tras un error de OTA
        needRedraw = false;
        displayMovie(currentMovieIdx);
    }

    // Pantalla con los datos del portal: se quita tocando o a los 60 s
    if (showingSetupInfo) {
        if ((int32_t)(millis() - setupInfoUntil) >= 0) {
            showingSetupInfo = false;
            displayMovie(currentMovieIdx);
        }
        delay(20);
        return;
    }

    // Ajustes: se cierran solos tras 30 s sin tocar
    if (settingsOpen) {
        if (millis() - settingsTouchedAt > 30000UL) closeSettings();
        delay(20);
        return;
    }

    // 3. Hora: llegada tardia, cambio de dia, reloj en pantalla y brillo nocturno
    time_t now = time(nullptr);
    struct tm timeinfo;
    if (localtime_r(&now, &timeinfo) && timeinfo.tm_year > (2020 - 1900)) {
        if (!timeValid) {
            // La hora llega tarde (Wi-Fi en segundo plano): recalcular temporada y redibujar
            timeValid = true;
            lastDayRecorded = timeinfo.tm_mday;
            MovieTheme before = activeSeasonTheme;
            updateCalendarAndSeason();
            Serial.println("[Hora] Sincronizada: recalculando temporada");
            if (before != activeSeasonTheme) currentMovieIdx = pickStartMovie();
            currentView = VIEW_QUOTE;
            displayMovie(currentMovieIdx);
        } else if (lastDayRecorded != timeinfo.tm_mday) {
            lastDayRecorded = timeinfo.tm_mday;
            MovieTheme before = activeSeasonTheme;
            updateCalendarAndSeason();
            if (before != activeSeasonTheme) currentMovieIdx = pickStartMovie();
            displayMovie(currentMovieIdx);
        } else if (timeinfo.tm_min != lastMinuteDrawn) {
            lastMinuteDrawn = timeinfo.tm_min;
            if (uiTheme != UI_CLASSIC) themeUi.drawClock(uiTheme, makeScreenInfo());
        }
    }
    applyBrightness();

    // 4. Pase automatico tras cumplirse el intervalo:
    // Cita -> Curiosidad -> Siguiente pelicula
    // Temas 7..9: (cita + curiosidad) -> (cita + sinopsis) -> siguiente pelicula (con fundido);
    // el tema 9 cambia ademas de diseno (Panoramico <-> Ficha tecnica) con cada pelicula.
    uint32_t elapsed = millis() - lastSlideChange;
    if (elapsed >= slideIntervalSec * 1000UL) {
        if (isDualTextTheme(uiTheme)) {
            if (currentView != VIEW_SYNOPSIS) {
                currentView = VIEW_SYNOPSIS;
                showView();
            } else {
                nextMovie();
            }
        } else if (currentView == VIEW_QUOTE) {
            currentView = VIEW_CURIOSITY;
            displayMovie(currentMovieIdx);
        } else {
            nextMovie();
        }
    } else if (uiTheme != UI_CLASSIC && !isDualTextTheme(uiTheme)) {   // los temas 7..9 no llevan barra
        themeUi.drawProgress((float)elapsed / (slideIntervalSec * 1000UL));
    }

    delay(20);
}
