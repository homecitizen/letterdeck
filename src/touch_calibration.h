#pragma once
// ═══════════════════════════════════════════════════════════════════════════
//  CALIBRACION TACTIL DE 4 CRUCES (misma que cyd-apple-music)
//  Se lanza desde Ajustes ("Calibrar") o con el comando serie 'c'.
//  Se guarda en la NVS (clave "cal3"); sin calibracion el tactil funciona
//  exactamente como antes (map() con TS_MIN/TS_MAX).
// ═══════════════════════════════════════════════════════════════════════════
#include <Arduino.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include "config.h"
#include "touch_controller.h"

static bool extrasSolve3(double M[3][3], const double v[3], double out[3]) {
    auto det3 = [](double A[3][3]) {
        return A[0][0] * (A[1][1] * A[2][2] - A[1][2] * A[2][1])
             - A[0][1] * (A[1][0] * A[2][2] - A[1][2] * A[2][0])
             + A[0][2] * (A[1][0] * A[2][1] - A[1][1] * A[2][0]);
    };
    double D = det3(M);
    if (fabs(D) < 1e-3) return false;
    for (int k = 0; k < 3; ++k) {
        double A[3][3];
        memcpy(A, M, sizeof(A));
        for (int r = 0; r < 3; ++r) A[r][k] = v[r];
        out[k] = det3(A) / D;
    }
    return true;
}

// Ajuste por minimos cuadrados de la transformacion afin (absorbe giros, espejos e inversiones)
static bool fitAffine(const int* sx, const int* sy, const int* rx, const int* ry, TouchAffine& o) {
    double M[3][3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, vx[3] = {0, 0, 0}, vy[3] = {0, 0, 0};
    for (int i = 0; i < 4; ++i) {
        double r[3] = {(double)rx[i], (double)ry[i], 1.0};
        for (int a = 0; a < 3; ++a) {
            for (int b = 0; b < 3; ++b) M[a][b] += r[a] * r[b];
            vx[a] += r[a] * sx[i];
            vy[a] += r[a] * sy[i];
        }
    }
    double px[3], py[3];
    if (!extrasSolve3(M, vx, px) || !extrasSolve3(M, vy, py)) return false;
    TouchAffine n = {(float)px[0], (float)px[1], (float)px[2], (float)py[0], (float)py[1], (float)py[2]};
    for (int i = 0; i < 4; ++i) {                       // comprobar que el ajuste es coherente
        float ex = n.a * rx[i] + n.b * ry[i] + n.c - sx[i];
        float ey = n.d * rx[i] + n.e * ry[i] + n.f - sy[i];
        if (fabsf(ex) > 25 || fabsf(ey) > 25) return false;
    }
    o = n;
    return true;
}

static bool waitTouchAvg(CinemaTouch& touch, int& ax, int& ay, uint32_t timeoutMs) {
    uint32_t t = millis();
    int rx, ry;
    while (!touch.readRawPoint(rx, ry)) {
        if (millis() - t > timeoutMs) return false;
        delay(5);
    }
    delay(80);                                          // dejar que se asiente
    long sx = 0, sy = 0; int n = 0;
    for (int i = 0; i < 12; ++i) {
        if (touch.readRawPoint(rx, ry)) { sx += rx; sy += ry; ++n; }
        delay(8);
    }
    uint32_t t2 = millis();
    while (touch.readRawPoint(rx, ry) && millis() - t2 < 2000) delay(10);   // esperar a que levante el dedo
    if (n < 4) return false;
    ax = sx / n; ay = sy / n;
    return true;
}

static void calibrationMessage(TFT_eSPI& tft, const char* l1, const char* l2 = nullptr) {
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(l1, SCREEN_W / 2, l2 ? SCREEN_H / 2 - 14 : SCREEN_H / 2, strlen(l1) <= 15 ? 4 : 2);
    if (l2) {
        tft.setTextColor(0xA514, TFT_BLACK);
        tft.drawString(l2, SCREEN_W / 2, SCREEN_H / 2 + 20, 2);
    }
    tft.setTextDatum(TL_DATUM);
}

static void drawCalibrationCross(TFT_eSPI& tft, int x, int y) {
    tft.drawLine(x - 14, y, x + 14, y, TFT_WHITE);
    tft.drawLine(x, y - 14, x, y + 14, TFT_WHITE);
    tft.drawCircle(x, y, 7, TFT_WHITE);
}

// Asistente de 4 cruces. Guarda el resultado en la NVS (namespace ns, clave "cal3").
static bool runTouchCalibration(TFT_eSPI& tft, CinemaTouch& touch, Preferences& prefs, const char* ns) {
    static const int px[4] = {30, 290, 30, 290};
    static const int py[4] = {30, 30, 210, 210};
    int rx[4], ry[4];
    tft.setFreeFont(NULL);
    for (int i = 0; i < 4; ++i) {
        tft.fillScreen(TFT_BLACK);
        tft.setTextColor(TFT_WHITE, TFT_BLACK);
        tft.setTextDatum(MC_DATUM);
        tft.drawString("Calibracion", SCREEN_W / 2, 95, 4);
        tft.drawString("Toca el centro de la cruz", SCREEN_W / 2, 130, 2);
        char b[8];
        snprintf(b, sizeof(b), "%d / 4", i + 1);
        tft.drawString(b, SCREEN_W / 2, 155, 2);
        drawCalibrationCross(tft, px[i], py[i]);
        delay(500);
        if (!waitTouchAvg(touch, rx[i], ry[i], 30000)) {
            calibrationMessage(tft, "Calibracion", "cancelada");
            delay(1500);
            return false;
        }
    }
    TouchAffine n;
    if (!fitAffine(px, py, rx, ry, n) || !touchAffineValid(n)) {
        calibrationMessage(tft, "Calibracion fallida", "Toca el centro de las cruces");
        delay(2500);
        return false;
    }
    touch.setCalibration(n);
    prefs.begin(ns, false);
    prefs.putBytes("cal3", &n, sizeof(n));
    prefs.end();
    calibrationMessage(tft, "Calibracion guardada");
    Serial.println("[Tactil] Calibracion guardada");
    delay(1000);
    return true;
}

// Carga la calibracion guardada por este firmware. (No se usa la de otros
// firmwares que hubiera en la placa: sin calibracion propia, el tactil sigue
// igual que en la version original, que ya funcionaba bien.)
static void loadTouchCalibration(CinemaTouch& touch, Preferences& prefs, const char* ns) {
    TouchAffine m;
    size_t got = 0;
    prefs.begin(ns, true);
    if (prefs.isKey("cal3") && prefs.getBytesLength("cal3") == sizeof(m)) got = prefs.getBytes("cal3", &m, sizeof(m));
    prefs.end();
    if (got == sizeof(m) && touchAffineValid(m)) {
        touch.setCalibration(m);
        Serial.println("[Tactil] Calibracion cargada");
    }
}
