#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include "config.h"

// Rango típico de calibración del panel táctil resistivo de la CYD 2.8"
#define TS_MINX 200
#define TS_MAXX 3800
#define TS_MINY 240
#define TS_MAXY 3800

// Transformacion afin pantalla = M * (rawX, rawY, 1).
// Los valores por defecto equivalen al map() con TS_MIN/TS_MAX de arriba;
// la calibracion de 4 cruces (comando serie 0x04 / "CAL") los sustituye.
struct TouchAffine { float a, b, c, d, e, f; };

static inline TouchAffine defaultTouchAffine() {
    const float sx = (float)SCREEN_W / (TS_MAXX - TS_MINX);
    const float sy = (float)SCREEN_H / (TS_MAXY - TS_MINY);
    return { sx, 0.0f, -TS_MINX * sx, 0.0f, sy, -TS_MINY * sy };
}

// Comprueba que una calibracion leida de la NVS es razonable
static inline bool touchAffineValid(const TouchAffine& m) {
    const float v[6] = {m.a, m.b, m.c, m.d, m.e, m.f};
    for (float x : v) if (!isfinite(x)) return false;
    // el centro del panel (crudo ~2000,2000) debe caer dentro de la pantalla
    float cx = m.a * 2000 + m.b * 2000 + m.c;
    float cy = m.d * 2000 + m.e * 2000 + m.f;
    return cx > 0 && cx < SCREEN_W && cy > 0 && cy < SCREEN_H;
}

class CinemaTouch {
public:
    CinemaTouch() : touchSPI(HSPI), ts(XPT2046_CS, XPT2046_IRQ), cal(defaultTouchAffine()) {}

    void begin() {
        touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
        ts.begin(touchSPI);
        ts.setRotation(1); // Mismo sentido landscape que la pantalla
    }

    // La microSD de la CYD (18/19/23/5) no tiene bus SPI propio: se le presta
    // el del tactil un momento y luego se le devuelve.
    void releaseBus() { touchSPI.end(); }
    void reclaimBus() {
        touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
        ts.begin(touchSPI);
        ts.setRotation(1);
    }

    void setCalibration(const TouchAffine& m) { cal = m; }
    const TouchAffine& calibration() const { return cal; }

    // Lectura cruda (sin calibrar), para el asistente de calibracion
    bool readRawPoint(int& rx, int& ry) {
        if (!ts.touched()) return false;
        TS_Point p = ts.getPoint();
        if (p.z < 200) return false;
        rx = p.x; ry = p.y;
        return true;
    }

    // Lectura directa sin antirrebote: true mientras el dedo esta apoyado.
    // Se usa para detectar pulsar / arrastrar / soltar / mantener.
    bool readRaw(int& screenX, int& screenY) {
        int rx, ry;
        if (!readRawPoint(rx, ry)) return false;
        mapPoint(rx, ry, screenX, screenY);
        return true;
    }

    bool checkTouch(int& screenX, int& screenY) {
        if (!ts.touched()) return false;

        unsigned long now = millis();
        if (now - lastTouchTime < 350) { // Antirrebote
            return false;
        }

        int rx, ry;
        if (!readRawPoint(rx, ry)) return false; // Descartar roces leves

        mapPoint(rx, ry, screenX, screenY);
        lastTouchTime = now;
        return true;
    }

private:
    SPIClass touchSPI;
    XPT2046_Touchscreen ts;
    TouchAffine cal;
    unsigned long lastTouchTime = 0;

    void mapPoint(int rx, int ry, int& x, int& y) const {
        x = constrain((int)(cal.a * rx + cal.b * ry + cal.c), 0, SCREEN_W - 1);
        y = constrain((int)(cal.d * rx + cal.e * ry + cal.f), 0, SCREEN_H - 1);
    }
};
