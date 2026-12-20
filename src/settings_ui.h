#pragma once
// ═══════════════════════════════════════════════════════════════════════════
//  PANTALLA DE AJUSTES TACTIL (se abre manteniendo pulsada la pantalla 1 s)
// ═══════════════════════════════════════════════════════════════════════════
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "ui_cinema.h"
#include "ui_themes.h"

struct UserSettings {
    uint8_t     theme;        // 0..UI_THEME_COUNT-1
    AppLanguage lang;
    uint8_t     brightness;   // 5..100 %
    bool        nightDim;     // atenuar por la noche
    bool        showClock;    // hora en la esquina (temas nuevos)
};

enum SettingsHit {
    SET_NONE = 0,
    SET_THEME_PREV, SET_THEME_NEXT,
    SET_LANG_ES, SET_LANG_EN,
    SET_BRIGHT_DOWN, SET_BRIGHT_UP,
    SET_NIGHT_TOGGLE, SET_CLOCK_TOGGLE, SET_CALIBRATE,
    SET_DONE
};

class SettingsUI {
public:
    explicit SettingsUI(TFT_eSPI& display) : tft(display) {}

    // ip: direccion en la red de casa ("" si no hay); otaPass: clave OTA/portal
    void draw(const UserSettings& st, const String& ip, const char* host, const String& otaPass,
              int nightFrom, int nightTo, const char* version) {
        bool en = (st.lang == LANG_EN);
        tft.fillScreen(CLR_LB_BG);
        tft.setTextFont(4);
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(CLR_LB_WHITE);
        tft.drawString(en ? "Settings" : "Ajustes", 10, 6);
        tft.setTextFont(1);
        tft.setTextColor(CLR_LB_MUTED);
        tft.setTextDatum(TR_DATUM);
        tft.drawString(String("Letterdeck v") + version, 312, 8);

        // Fila 1: tema
        label(en ? "Theme" : "Tema", ROW_Y[0]);
        button(110, ROW_Y[0], 30, "<", false);
        tft.setTextFont(2);
        tft.setTextColor(CLR_LB_WHITE);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(uiThemeName(st.theme, st.lang), 210, ROW_Y[0] + 13);
        button(280, ROW_Y[0], 30, ">", false);

        // Fila 2: idioma
        label(en ? "Language" : "Idioma", ROW_Y[1]);
        button(110, ROW_Y[1], 60, "ES", st.lang == LANG_ES);
        button(180, ROW_Y[1], 60, "EN", st.lang == LANG_EN);

        // Fila 3: brillo
        label(en ? "Brightness" : "Brillo", ROW_Y[2]);
        button(110, ROW_Y[2], 30, "-", false);
        int bx = 148, bw = 124;
        tft.fillRoundRect(bx, ROW_Y[2] + 9, bw, 8, 4, CLR_LB_BORDER);
        tft.fillRoundRect(bx, ROW_Y[2] + 9, max(8, bw * st.brightness / 100), 8, 4, CLR_LB_GREEN);
        button(280, ROW_Y[2], 30, "+", false);

        // Fila 4: modo noche
        char nightNote[24];
        snprintf(nightNote, sizeof(nightNote), "%02d:00 - %02d:00", nightFrom, nightTo);
        label(en ? "Night dim" : "Modo noche", ROW_Y[3]);
        button(110, ROW_Y[3], 60, st.nightDim ? (en ? "ON" : "SI") : "NO", st.nightDim);
        tft.setTextFont(2);
        tft.setTextColor(CLR_LB_MUTED);
        tft.setTextDatum(ML_DATUM);
        tft.drawString(nightNote, 182, ROW_Y[3] + 13);

        // Fila 5: reloj
        label(en ? "Clock" : "Hora", ROW_Y[4]);
        button(110, ROW_Y[4], 60, st.showClock ? (en ? "ON" : "SI") : "NO", st.showClock);
        tft.setTextFont(1);
        tft.setTextColor(CLR_LB_MUTED);
        tft.setTextDatum(ML_DATUM);
        tft.drawString(en ? "(themes 1-6)" : "(temas 1-6)", 178, ROW_Y[4] + 13);
        button(244, ROW_Y[4], 66, en ? "Calibrate" : "Calibrar", false);

        // Informacion de red
        tft.setTextFont(1);
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(CLR_LB_MUTED);
        if (ip.length()) {
            tft.drawString("http://" + ip, 10, 206);
            tft.drawString(String("http://") + host + ".local", 10, 217);
        } else {
            tft.drawString(en ? "No home Wi-Fi" : "Sin Wi-Fi de casa", 10, 206);
        }
        tft.drawString((en ? "OTA/portal key: " : "Clave OTA/portal: ") + otaPass, 10, 228);

        // Boton Listo
        tft.fillRoundRect(236, 206, 76, 28, 5, CLR_LB_GREEN);
        tft.setTextFont(2);
        tft.setTextColor(CLR_LB_BG);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(en ? "Done" : "Listo", 274, 220);
        tft.setTextDatum(TL_DATUM);
    }

    SettingsHit hit(int x, int y) const {
        if (x >= 230 && y >= 200) return SET_DONE;
        for (int r = 0; r < 5; r++) {
            if (y < ROW_Y[r] - 3 || y > ROW_Y[r] + 29) continue;
            switch (r) {
                case 0: if (x >= 100 && x < 160) return SET_THEME_PREV;
                        if (x >= 250)            return SET_THEME_NEXT;
                        return SET_NONE;
                case 1: if (x >= 100 && x < 175) return SET_LANG_ES;
                        if (x >= 175 && x < 250) return SET_LANG_EN;
                        return SET_NONE;
                case 2: if (x >= 100 && x < 150) return SET_BRIGHT_DOWN;
                        if (x >= 260)            return SET_BRIGHT_UP;
                        return SET_NONE;
                case 3: return (x >= 100 && x < 180) ? SET_NIGHT_TOGGLE : SET_NONE;
                case 4: if (x >= 100 && x < 180) return SET_CLOCK_TOGGLE;
                        if (x >= 236)            return SET_CALIBRATE;
                        return SET_NONE;
            }
        }
        return SET_NONE;
    }

private:
    TFT_eSPI& tft;
    static constexpr int ROW_Y[5] = {36, 70, 104, 138, 172};

    void label(const char* text, int y) {
        tft.setTextFont(2);
        tft.setTextColor(CLR_LB_MUTED);
        tft.setTextDatum(ML_DATUM);
        tft.drawString(text, 10, y + 13);
    }
    void button(int x, int y, int w, const char* text, bool active) {
        tft.fillRoundRect(x, y, w, 26, 5, active ? CLR_LB_GREEN : CLR_LB_CARD);
        tft.drawRoundRect(x, y, w, 26, 5, active ? CLR_LB_GREEN : CLR_LB_BORDER);
        tft.setTextFont(2);
        tft.setTextColor(active ? CLR_LB_BG : CLR_LB_WHITE);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(text, x + w / 2, y + 13);
    }
};

constexpr int SettingsUI::ROW_Y[5];
