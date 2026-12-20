#pragma once
// ═══════════════════════════════════════════════════════════════════════════
//  TEMAS DE PANTALLA ALTERNATIVOS (v2)
//  El tema 0 ("Clasico") es el diseno original de ui_cinema.h, que NO se toca.
//  Aqui viven los temas 1..9. Todos dibujan la pantalla completa (incluido el
//  poster) y ofrecen redibujado parcial del reloj y de la barra de progreso.
//  Los temas 7..9 (v3) usan fuentes Lato suavizadas (src/fonts/, tools/make_vlw.py),
//  un color de acento sacado del poster y no tienen barra de progreso.
// ═══════════════════════════════════════════════════════════════════════════
#include <Arduino.h>
#include <time.h>
#include <TFT_eSPI.h>
#include <TJpg_Decoder.h>
#include "movies_db.h"
#include "ui_cinema.h"       // cleanText(), MovieView, colores CLR_LB_*
#include "poster_fetcher.h"  // tft_output() (callback del decodificador JPEG)
#include "fonts/lato_b22.h"
#include "fonts/lato_b11.h"
#include "fonts/lato_b9.h"
#include "fonts/lato_r13.h"
#include "fonts/lato_r12.h"
#include "fonts/lato_r11.h"
#include "fonts/lato_i12.h"

enum UiTheme : uint8_t {
    UI_CLASSIC = 0,   // diseno original (ui_cinema.h)
    UI_MARQUEE,       // marquesina de cine con bombillas
    UI_MINIMAL,       // minimalista oscuro, tipografia con serifa
    UI_NEON,          // synthwave: neon rosa/cian y rejilla retro
    UI_TICKET,        // entrada de cine con matriz y codigo de barras
    UI_CALENDAR,      // hoja de calendario: "pelicula del dia"
    UI_AMBIENT,       // fondo degradado con el color medio del poster
    UI_WIDE,          // panoramico: bandas negras y la cita como subtitulo
    UI_SHEET,         // ficha tecnica: tabla de datos, cita y curiosidad
    UI_DUO,           // alterna Panoramico y Ficha tecnica en cada pase
    UI_THEME_COUNT
};

static const char* const UI_THEME_NAMES_ES[UI_THEME_COUNT] = {
    "Clasico", "Marquesina", "Minimal", "Neon retro", "Entrada de cine", "Calendario", "Ambiente",
    "Panoramico", "Ficha tecnica", "Panoramico+Ficha"
};
static const char* const UI_THEME_NAMES_EN[UI_THEME_COUNT] = {
    "Classic", "Marquee", "Minimal", "Retro neon", "Cinema ticket", "Calendar", "Ambient",
    "Widescreen", "Data sheet", "Wide+Sheet"
};

inline const char* uiThemeName(uint8_t t, AppLanguage lang) {
    if (t >= UI_THEME_COUNT) t = 0;
    return (lang == LANG_EN) ? UI_THEME_NAMES_EN[t] : UI_THEME_NAMES_ES[t];
}

// En los temas nuevos, tocar a la izquierda de esta X cambia la vista
// (cita / curiosidad / sinopsis); a la derecha pasa a la siguiente pelicula.
#define THEME_VIEW_ZONE_X  128

// Todo lo que un tema necesita para dibujar una pantalla
struct ScreenInfo {
    const MovieItem* movie;
    MovieView   view;
    AppLanguage lang;
    bool        filmOfDay;
    bool        showClock;
    bool        timeValid;
    struct tm   now;          // solo valido si timeValid
    int         index;        // posicion en el catalogo (0..total-1)
    int         total;
    bool        altLayout;    // tema UI_DUO: false = Panoramico, true = Ficha tecnica
};

static constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

static const char* const WDAY_ES[] = {"DOMINGO", "LUNES", "MARTES", "MIERCOLES", "JUEVES", "VIERNES", "SABADO"};
static const char* const WDAY_EN[] = {"SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"};
static const char* const MONTH_ES[] = {"ENERO", "FEBRERO", "MARZO", "ABRIL", "MAYO", "JUNIO", "JULIO",
                                       "AGOSTO", "SEPTIEMBRE", "OCTUBRE", "NOVIEMBRE", "DICIEMBRE"};
static const char* const MONTH_EN[] = {"JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE", "JULY",
                                       "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"};
static const char* const MON3_ES[] = {"ENE", "FEB", "MAR", "ABR", "MAY", "JUN", "JUL", "AGO", "SEP", "OCT", "NOV", "DIC"};
static const char* const MON3_EN[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};

// Acumulador del color medio del poster (tema Ambiente)
static uint32_t _avgR = 0, _avgG = 0, _avgB = 0, _avgN = 0;
static bool jpg_average_cb(int16_t, int16_t, uint16_t w, uint16_t h, uint16_t* bmp) {
    uint32_t n = (uint32_t)w * h;
    for (uint32_t i = 0; i < n; i += 3) {             // muestrear 1 de cada 3 pixeles basta
        uint16_t c = bmp[i];
        c = (uint16_t)((c >> 8) | (c << 8));            // el decodificador entrega bytes invertidos
        _avgR += (c >> 11) << 3;
        _avgG += ((c >> 5) & 0x3F) << 2;
        _avgB += (c & 0x1F) << 3;
        _avgN++;
    }
    return true;
}

// Histograma de tonos del poster (temas 7..9): color de acento de cada pelicula.
// 24 grupos de tono; cada pixel con color pesa saturacion^2 * brillo.
static constexpr int HUE_BINS = 24;
static float _hueW[HUE_BINS], _hueR[HUE_BINS], _hueG[HUE_BINS], _hueB[HUE_BINS];
static bool jpg_hue_cb(int16_t, int16_t, uint16_t w, uint16_t h, uint16_t* bmp) {
    uint32_t n = (uint32_t)w * h;
    for (uint32_t i = 0; i < n; i++) {
        uint16_t c = bmp[i];
        c = (uint16_t)((c >> 8) | (c << 8));            // el decodificador entrega bytes invertidos
        int r = ((c >> 11) & 0x1F) << 3, g = ((c >> 5) & 0x3F) << 2, b = (c & 0x1F) << 3;
        r |= r >> 5; g |= g >> 6; b |= b >> 5;
        int mx = max(r, max(g, b)), mn = min(r, min(g, b));
        if (mx < 64) continue;                            // casi negro
        float s = (float)(mx - mn) / mx;
        if (s < 0.30f) continue;                          // gris / blanco
        float d = (float)(mx - mn), hue;
        if (mx == r)      hue = (g - b) / d;
        else if (mx == g) hue = 2.0f + (b - r) / d;
        else              hue = 4.0f + (r - g) / d;
        hue /= 6.0f;
        if (hue < 0) hue += 1.0f;
        int k = ((int)(hue * HUE_BINS)) % HUE_BINS;
        float wt = s * s * mx / 255.0f;
        _hueW[k] += wt; _hueR[k] += wt * r; _hueG[k] += wt * g; _hueB[k] += wt * b;
    }
    return true;
}

class ThemeUI {
public:
    explicit ThemeUI(TFT_eSPI& display) : tft(display) {}

    // ── Pantalla completa ────────────────────────────────────────────────
    void render(uint8_t theme, const ScreenInfo& s) {
        progressW = 0;
        secMovie = nullptr;          // solo los temas 7..9 lo rellenan
        tft.setTextWrap(false, false);
        switch (theme) {
            case UI_MARQUEE:  renderMarquee(s);  break;
            case UI_MINIMAL:  renderMinimal(s);  break;
            case UI_NEON:     renderNeon(s);     break;
            case UI_TICKET:   renderTicket(s);   break;
            case UI_CALENDAR: renderCalendar(s); break;
            case UI_AMBIENT:  renderAmbient(s);  break;
            case UI_WIDE:     renderWide(s);     break;
            case UI_SHEET:    renderSheet(s);    break;
            case UI_DUO:      duoSheet = s.altLayout;
                              if (duoSheet) renderSheet(s); else renderWide(s);
                              break;
            default:          renderMarquee(s);  break;
        }
        font(1);
        tft.setTextDatum(TL_DATUM);
    }

    // ── Temas 7..9: repinta solo el bloque curiosidad/sinopsis ───────────
    // Devuelve false si la pantalla no es de esa pelicula/tema (hay que redibujar todo).
    bool updateSecond(uint8_t theme, const ScreenInfo& s) {
        if (theme != UI_WIDE && theme != UI_SHEET && theme != UI_DUO) return false;
        if (secMovie != s.movie || secKey != movieKey(*s.movie)) return false;
        tft.fillRect(SEC_X, secY, SEC_W, secBottom - secY, secBg);
        drawSecond(s);
        font(1);
        tft.setTextDatum(TL_DATUM);
        return true;
    }

    // ── Solo el reloj (se llama una vez por minuto) ──────────────────────
    void drawClock(uint8_t theme, const ScreenInfo& s) {
        tft.setTextDatum(TL_DATUM);
        switch (theme) {
            case UI_MARQUEE:  clockMarquee(s);  break;
            case UI_MINIMAL:  clockMinimal(s);  break;
            case UI_NEON:     clockNeon(s);     break;
            case UI_TICKET:   clockTicket(s);   break;
            case UI_CALENDAR: clockCalendar(s); break;
            case UI_AMBIENT:  clockAmbient(s);  break;
            case UI_WIDE:     clockWide(s);     break;
            case UI_SHEET:    clockSheet(s);    break;
            case UI_DUO:      if (duoSheet) clockSheet(s); else clockWide(s); break;
            default: break;
        }
        font(1);
        tft.setTextDatum(TL_DATUM);
    }

    // ── Barra fina inferior con el tiempo que queda para el siguiente pase ─
    void drawProgress(float frac) {
        if (frac < 0) frac = 0;
        if (frac > 1) frac = 1;
        int w = (int)(frac * SCREEN_W);
        if (w > progressW) {
            tft.fillRect(progressW, SCREEN_H - 2, w - progressW, 2, progressColor);
            progressW = w;
        }
    }

private:
    TFT_eSPI& tft;
    int       progressW = 0;
    uint16_t  progressColor = CLR_LB_GREEN;
    bool      duoSheet = false;   // tema UI_DUO: que diseno hay ahora en pantalla
    // Bloque curiosidad/sinopsis de los temas 7..9 (para repintarlo solo)
    static constexpr int SEC_X = 136, SEC_W = 170;
    const MovieItem* secMovie = nullptr;
    uint32_t  secKey = 0;
    static uint32_t movieKey(const MovieItem& m) {
        uint32_t h = 5381u + (uint32_t)m.year;
        for (const char* p = m.title; p && *p; p++) h = h * 33u + (uint8_t)*p;
        return h;
    }
    int       secY = 0, secBottom = 0;
    uint16_t  secBg = 0, secOff = 0;
    // Tema Ambiente: colores del degradado (para repintar debajo del reloj)
    uint8_t   ambTop[3] = {0, 0, 0}, ambBot[3] = {0, 0, 0};

    // ═════════════════════════════════════════════════════════════════════
    //  UTILIDADES DE TEXTO Y DIBUJO
    // ═════════════════════════════════════════════════════════════════════
    // Una fuente suave (Lato) tiene prioridad sobre las GFX: hay que soltarla antes
    void font(uint8_t n)            { if (tft.fontLoaded) tft.unloadFont(); tft.setTextFont(n); }
    void font(const GFXfont* f)     { if (tft.fontLoaded) tft.unloadFont(); tft.setFreeFont(f); }

    // Recorta con "..." para que quepa en w pixeles (fuente actual)
    String fitWidth(String s, int w) {
        if (tft.textWidth(s) <= w) return s;
        while (s.length() > 1 && tft.textWidth(s + "...") > w) s.remove(s.length() - 1);
        int sp = s.lastIndexOf(' ');
        if (sp > (int)s.length() / 2) s.remove(sp);
        s.trim();
        return s + "...";
    }

    // Parte el texto en lineas de ancho w (fuente actual). La ultima linea
    // termina en "..." si no cabe todo. Devuelve el numero de lineas.
    int splitLines(const String& text, int w, String* out, int maxLines) {
        String s = text;
        s.trim();
        int n = 0;
        while (s.length() > 0 && n < maxLines) {
            int cut;
            if (tft.textWidth(s) <= w) {
                cut = s.length();
            } else {
                cut = -1;
                int from = 0;
                while (true) {
                    int sp = s.indexOf(' ', from);
                    if (sp < 0) break;
                    if (tft.textWidth(s.substring(0, sp)) <= w) { cut = sp; from = sp + 1; }
                    else break;
                }
                if (cut <= 0) {   // palabra mas larga que la linea: cortar a lo bruto
                    cut = s.length();
                    while (cut > 1 && tft.textWidth(s.substring(0, cut)) > w) cut--;
                }
            }
            String line = s.substring(0, cut);
            s = s.substring(cut);
            s.trim();
            if (n == maxLines - 1 && s.length() > 0) {
                line = fitWidth(line + " " + s, w);
                s = "";
            }
            out[n++] = line;
        }
        return n;
    }

    // Dibuja un parrafo ajustado; devuelve la Y siguiente a la ultima linea
    int paragraph(const String& text, int x, int y, int w, int lineH, int maxY, uint8_t datum = TL_DATUM) {
        int maxLines = (maxY - y) / lineH;
        if (maxLines < 1) return y;
        if (maxLines > 8) maxLines = 8;
        String lines[8];
        int n = splitLines(text, w, lines, maxLines);
        tft.setTextDatum(datum);
        for (int i = 0; i < n; i++) {
            tft.drawString(lines[i], x, y);
            y += lineH;
        }
        return y;
    }

    // Titulo de la pelicula: 12 pt si cabe en 2 lineas; si no, 9 pt (hasta 3).
    // Asi los titulos largos no se comen el espacio de la cita/sinopsis.
    // Con glow=true dibuja antes una copia tenue desplazada (efecto neon).
    int titleBlock(const String& t, int x, int y, int w, bool serif, uint16_t color,
                   bool glow = false, uint16_t glowColor = 0) {
        String lines[3];
        font(serif ? &FreeSerifBold12pt7b : &FreeSansBold12pt7b);
        int n = splitLines(t, w, lines, 3);
        int lh = 24;
        if (n > 2) {
            font(serif ? &FreeSerifBold9pt7b : &FreeSansBold9pt7b);
            n = splitLines(t, w, lines, 3);
            lh = 19;
            y += 2;
        }
        tft.setTextDatum(TL_DATUM);
        for (int i = 0; i < n; i++) {
            if (glow) {
                tft.setTextColor(glowColor);
                tft.drawString(lines[i], x + 1, y + 1);
                tft.drawString(lines[i], x - 1, y);
            }
            tft.setTextColor(color);
            tft.drawString(lines[i], x, y);
            y += lh;
        }
        return y;
    }

    // Estrella de 5 puntas rellena
    void star(int cx, int cy, int r, uint16_t c) {
        int px[10], py[10];
        for (int i = 0; i < 10; i++) {
            float a = -PI / 2 + i * PI / 5;
            float rr = (i % 2 == 0) ? r : r * 0.45f;
            px[i] = cx + (int)lroundf(cosf(a) * rr);
            py[i] = cy + (int)lroundf(sinf(a) * rr);
        }
        for (int i = 0; i < 10; i++) {
            int j = (i + 1) % 10;
            tft.fillTriangle(cx, cy, px[i], py[i], px[j], py[j], c);
        }
    }

    // Valoracion con 5 estrellas (medias estrellas incluidas). Devuelve el ancho.
    int stars(int x, int cy, int r, float rating, uint16_t on, uint16_t off) {
        int full = (int)rating;
        float frac = rating - full;
        bool half = (frac >= 0.25f && frac < 0.75f);
        if (frac >= 0.75f) full++;
        int step = 2 * r + 3;
        for (int i = 0; i < 5; i++) {
            int cx = x + r + i * step;
            if (i < full) {
                star(cx, cy, r, on);
            } else if (i == full && half) {
                star(cx, cy, r, off);
                tft.setViewport(cx - r - 1, cy - r - 1, r + 1, 2 * r + 3, false);
                star(cx, cy, r, on);
                tft.resetViewport();
            } else {
                star(cx, cy, r, off);
            }
        }
        return 5 * step - 3;
    }

    // Tres puntos que indican la vista activa (cita / curiosidad / sinopsis)
    void viewDots(int xRight, int cy, MovieView v, uint16_t on, uint16_t off) {
        for (int i = 0; i < 3; i++) {
            int cx = xRight - (2 - i) * 8 - 2;
            if (i == (int)v) tft.fillCircle(cx, cy, 2, on);
            else             tft.drawCircle(cx, cy, 2, off);
        }
    }

    void drawPoster(const MovieItem& m, int x, int y, uint16_t placeholderBg, uint16_t placeholderFg) {
        if (m.posterData && m.posterLen > 0) {
            TJpgDec.setCallback(tft_output);
            TJpgDec.drawJpg(x, y, m.posterData, m.posterLen);
            return;
        }
        tft.fillRect(x, y, POSTER_W, POSTER_H, placeholderBg);
        font(2);
        tft.setTextColor(placeholderFg);
        paragraph(cleanText(m.title), x + POSTER_W / 2, y + 60, POSTER_W - 10, 16, y + POSTER_H - 10, TC_DATUM);
    }

    static const char* viewHeader(MovieView v, AppLanguage l) {
        if (v == VIEW_QUOTE)     return (l == LANG_EN) ? "ICONIC QUOTE" : "CITA CELEBRE";
        if (v == VIEW_CURIOSITY) return (l == LANG_EN) ? "BEHIND THE SCENES" : "CURIOSIDAD DE RODAJE";
        return (l == LANG_EN) ? "SYNOPSIS" : "SINOPSIS";
    }
    static const char* viewText(const MovieItem& m, MovieView v, AppLanguage l) {
        if (v == VIEW_QUOTE)     return m.getQuote(l);
        if (v == VIEW_CURIOSITY) return m.getCuriosity(l);
        return m.getSynopsis(l);
    }
    static String topLabel(const ScreenInfo& s) {
        if (s.filmOfDay) return (s.lang == LANG_EN) ? "FILM OF THE DAY" : "PELICULA DEL DIA";
        return cleanText(s.movie->getTag(s.lang));
    }
    static String metaLine(const MovieItem& m) {
        return String(m.year) + "  -  " + cleanText(m.director);
    }
    static String clockText(const ScreenInfo& s) {
        if (!s.timeValid) return "--:--";
        char b[8];
        snprintf(b, sizeof(b), "%02d:%02d", s.now.tm_hour, s.now.tm_min);
        return String(b);
    }
    static String ratingText(float r) {
        char b[8];
        snprintf(b, sizeof(b), "%.1f", r);
        return String(b);
    }
    static uint16_t seasonColor(MovieTheme t) {
        switch (t) {
            case THEME_HALLOWEEN:   return CLR_LB_ORANGE;
            case THEME_CHRISTMAS:   return CLR_LB_CYAN;
            case THEME_OSCARS:
            case THEME_ANNIVERSARY: return CLR_LB_GOLD;
            default:                return CLR_LB_GREEN;
        }
    }

    // ═════════════════════════════════════════════════════════════════════
    //  TEMA 1 · MARQUESINA
    // ═════════════════════════════════════════════════════════════════════
    static constexpr uint16_t MQ_BG    = rgb565(18, 8, 10);
    static constexpr uint16_t MQ_PANEL = rgb565(52, 12, 18);
    static constexpr uint16_t MQ_GOLD  = rgb565(255, 196, 64);
    static constexpr uint16_t MQ_GOLD2 = rgb565(130, 90, 30);
    static constexpr uint16_t MQ_BULB  = rgb565(255, 236, 170);
    static constexpr uint16_t MQ_CREAM = rgb565(246, 234, 214);
    static constexpr uint16_t MQ_MUTED = rgb565(196, 164, 140);

    void renderMarquee(const ScreenInfo& s) {
        const MovieItem& m = *s.movie;
        progressColor = MQ_GOLD2;
        tft.fillScreen(MQ_BG);

        // Letrero con bombillas
        tft.fillRoundRect(4, 4, 312, 50, 7, MQ_PANEL);
        tft.drawRoundRect(4, 4, 312, 50, 7, MQ_GOLD);
        tft.drawRoundRect(6, 6, 308, 46, 6, MQ_GOLD2);
        for (int x = 16; x <= 304; x += 12) {
            tft.fillCircle(x, 9, 2, MQ_BULB);
            tft.fillCircle(x, 49, 2, MQ_BULB);
        }
        for (int y = 19; y <= 39; y += 10) {
            tft.fillCircle(9, y, 2, MQ_BULB);
            tft.fillCircle(311, y, 2, MQ_BULB);
        }
        font(1);
        tft.setTextColor(MQ_GOLD);
        tft.setTextDatum(TC_DATUM);
        String label = (s.lang == LANG_EN ? "NOW SHOWING  *  " : "EN CARTEL  *  ") + topLabel(s);
        tft.drawString(label, 160, 15);

        String title = cleanText(m.title);
        font(&FreeSansBold12pt7b);
        if (tft.textWidth(title) > 284) font(&FreeSansBold9pt7b);
        tft.setTextColor(MQ_CREAM);
        tft.setTextDatum(TC_DATUM);
        tft.drawString(fitWidth(title, 284), 160, 28);

        // Poster enmarcado en dorado
        tft.drawRect(7, 61, 114, 168, MQ_GOLD2);
        tft.drawRect(8, 62, 112, 166, MQ_GOLD);
        drawPoster(m, 10, 64, MQ_PANEL, MQ_CREAM);

        // Columna derecha
        const int rx = 132, rw = 180;
        font(2);
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(MQ_MUTED);
        tft.drawString(fitWidth(metaLine(m), rw), rx, 62);
        tft.drawString(fitWidth(cleanText(m.getGenre(s.lang)), rw), rx, 79);

        int sw = stars(rx, 107, 6, m.rating, MQ_GOLD, rgb565(80, 36, 36));
        tft.setTextColor(MQ_GOLD);
        tft.drawString(ratingText(m.rating), rx + sw + 6, 100);

        for (int x = rx; x < rx + rw; x += 4) tft.drawPixel(x, 122, MQ_GOLD2);

        font(1);
        tft.setTextColor(MQ_GOLD);
        tft.drawString(viewHeader(s.view, s.lang), rx, 129);
        viewDots(rx + rw, 132, s.view, MQ_GOLD, MQ_GOLD2);

        font(2);
        tft.setTextColor(MQ_CREAM);
        paragraph(cleanText(viewText(m, s.view, s.lang)), rx, 142, rw, 16, 222);

        clockMarquee(s);
    }
    void clockMarquee(const ScreenInfo& s) {
        tft.fillRect(250, 223, 66, 14, MQ_BG);
        if (!s.showClock || !s.timeValid) return;
        font(2);
        tft.setTextColor(MQ_GOLD);
        tft.setTextDatum(TR_DATUM);
        tft.drawString(clockText(s), 312, 222);
    }

    // ═════════════════════════════════════════════════════════════════════
    //  TEMA 2 · MINIMAL (oscuro, tipografia con serifa)
    // ═════════════════════════════════════════════════════════════════════
    static constexpr uint16_t MN_PAPER = rgb565(16, 16, 18);
    static constexpr uint16_t MN_INK   = rgb565(238, 234, 226);
    static constexpr uint16_t MN_SUB   = rgb565(146, 142, 134);
    static constexpr uint16_t MN_HAIR  = rgb565(52, 52, 56);

    static uint16_t minimalAccent(MovieTheme t) {
        switch (t) {
            case THEME_HALLOWEEN:   return rgb565(255, 130, 40);
            case THEME_CHRISTMAS:   return rgb565(236, 70, 78);
            case THEME_OSCARS:
            case THEME_ANNIVERSARY: return rgb565(226, 182, 64);
            default:                return rgb565(40, 204, 112);
        }
    }

    void renderMinimal(const ScreenInfo& s) {
        const MovieItem& m = *s.movie;
        uint16_t acc = minimalAccent(m.theme);
        progressColor = acc;
        tft.fillScreen(MN_PAPER);

        tft.drawRect(15, 38, POSTER_W + 2, POSTER_H + 2, MN_HAIR);   // filete fino
        drawPoster(m, 16, 39, MN_HAIR, MN_INK);

        const int rx = 144, rw = 164;
        font(1);
        tft.setTextColor(acc);
        tft.setTextDatum(TL_DATUM);
        tft.drawString(topLabel(s), rx, 16);
        clockMinimal(s);

        int y = titleBlock(cleanText(m.title), rx, 36, rw, true, MN_INK);

        font(&FreeSerifItalic9pt7b);
        tft.setTextColor(MN_SUB);
        tft.drawString(fitWidth(cleanText(m.director) + ", " + String(m.year), rw), rx, y + 2);
        y += 26;
        tft.fillRect(rx, y, 26, 2, acc);
        y += 10;

        tft.setTextColor(MN_INK);
        paragraph(cleanText(viewText(m, s.view, s.lang)), rx, y, rw, 16, 206);

        int sw = stars(rx, 222, 5, m.rating, acc, MN_HAIR);
        font(2);
        tft.setTextColor(MN_SUB);
        tft.setTextDatum(TL_DATUM);
        tft.drawString(ratingText(m.rating), rx + sw + 6, 215);
        viewDots(rw + rx - 2, 222, s.view, acc, MN_SUB);
    }
    void clockMinimal(const ScreenInfo& s) {
        tft.fillRect(254, 8, 56, 18, MN_PAPER);
        if (!s.showClock || !s.timeValid) return;
        font(2);
        tft.setTextColor(MN_SUB);
        tft.setTextDatum(TR_DATUM);
        tft.drawString(clockText(s), 308, 10);
    }

    // ═════════════════════════════════════════════════════════════════════
    //  TEMA 3 · NEON RETRO
    // ═════════════════════════════════════════════════════════════════════
    static constexpr uint16_t NE_BG      = rgb565(12, 6, 26);
    static constexpr uint16_t NE_PINK    = rgb565(255, 46, 160);
    static constexpr uint16_t NE_PINKDIM = rgb565(96, 18, 78);
    static constexpr uint16_t NE_CYAN    = rgb565(0, 236, 255);
    static constexpr uint16_t NE_CYANDIM = rgb565(0, 84, 104);
    static constexpr uint16_t NE_YELLOW  = rgb565(255, 228, 0);
    static constexpr uint16_t NE_LAV     = rgb565(228, 218, 255);

    void renderNeon(const ScreenInfo& s) {
        const MovieItem& m = *s.movie;
        progressColor = NE_CYAN;
        tft.fillScreen(NE_BG);

        // Sol a rayas sobre el horizonte
        const int hz = 206, scx = 290, sr = 19;
        for (int y = hz - sr; y < hz; y++) {
            int dy = hz - y;
            if (dy < 14 && (dy % 5) < 2) continue;            // franjas
            int half = (int)sqrtf((float)(sr * sr - dy * dy));
            uint8_t a = (uint8_t)(255 * (y - (hz - sr)) / sr);  // amarillo -> rosa
            tft.drawFastHLine(scx - half, y, 2 * half, tft.alphaBlend(a, NE_PINK, NE_YELLOW));
        }
        // Rejilla en perspectiva
        static const uint8_t rows[] = {3, 7, 13, 22, 33};
        for (uint8_t r : rows) tft.drawFastHLine(0, hz + r, SCREEN_W, NE_PINKDIM);
        for (int i = -9; i <= 9; i++) tft.drawLine(160 + i * 8, hz, 160 + i * 52, SCREEN_H, NE_PINKDIM);
        tft.drawFastHLine(0, hz, SCREEN_W, NE_PINK);

        // Poster con halo cian
        tft.drawRect(7, 9, 114, 168, rgb565(0, 40, 52));
        tft.drawRect(8, 10, 112, 166, NE_CYANDIM);
        tft.drawRect(9, 11, 110, 164, NE_CYAN);
        drawPoster(m, 10, 12, NE_PINKDIM, NE_LAV);

        const int rx = 132, rw = 180;
        font(1);
        tft.setTextColor(NE_YELLOW);
        tft.setTextDatum(TL_DATUM);
        tft.drawString(topLabel(s), rx, 8);
        clockNeon(s);

        // Titulo con brillo: copia tenue desplazada + trazo intenso
        int y = titleBlock(cleanText(m.title), rx, 22, rw - 2, false, NE_PINK, true, NE_PINKDIM);

        font(2);
        tft.setTextColor(NE_CYAN);
        tft.drawString(fitWidth(metaLine(m), rw), rx, y + 2);
        y += 22;
        int sw = stars(rx, y + 6, 5, m.rating, NE_YELLOW, rgb565(60, 40, 80));
        tft.setTextColor(NE_YELLOW);
        tft.drawString(ratingText(m.rating), rx + sw + 6, y - 1);
        y += 20;

        font(1);
        tft.setTextColor(NE_CYAN);
        tft.drawString(viewHeader(s.view, s.lang), rx, y);
        viewDots(rx + rw, y + 3, s.view, NE_PINK, NE_PINKDIM);
        y += 12;
        font(2);
        tft.setTextColor(NE_LAV);
        paragraph(cleanText(viewText(m, s.view, s.lang)), rx, y, rw, 16, 190);
    }
    void clockNeon(const ScreenInfo& s) {
        tft.fillRect(262, 2, 54, 18, NE_BG);
        if (!s.showClock || !s.timeValid) return;
        font(2);
        tft.setTextColor(NE_CYAN);
        tft.setTextDatum(TR_DATUM);
        tft.drawString(clockText(s), 314, 3);
    }

    // ═════════════════════════════════════════════════════════════════════
    //  TEMA 4 · ENTRADA DE CINE (ticket negro con tinta crema)
    // ═════════════════════════════════════════════════════════════════════
    static constexpr uint16_t TK_BG    = rgb565(8, 8, 10);
    static constexpr uint16_t TK_PAPER = rgb565(34, 31, 29);
    static constexpr uint16_t TK_DARK  = rgb565(78, 68, 56);
    static constexpr uint16_t TK_INK   = rgb565(242, 228, 198);
    static constexpr uint16_t TK_SUB   = rgb565(170, 150, 120);
    static constexpr uint16_t TK_RED   = rgb565(206, 52, 42);
    // Casillas FILA / BUTACA / FECHA / HORA
    static constexpr int TK_BOX_X[4] = {132, 166, 208, 262};
    static constexpr int TK_BOX_W[4] = {32, 40, 52, 44};
    int ticketBoxY = 112;

    void ticketBox(int i, const char* label, const String& value) {
        int x = TK_BOX_X[i], w = TK_BOX_W[i];
        tft.fillRect(x, ticketBoxY, w, 27, TK_PAPER);
        tft.drawRect(x, ticketBoxY, w, 27, TK_DARK);
        font(1);
        tft.setTextColor(TK_SUB);
        tft.setTextDatum(TC_DATUM);
        tft.drawString(label, x + w / 2, ticketBoxY + 2);
        font(2);
        tft.setTextColor(TK_INK);
        tft.drawString(value, x + w / 2, ticketBoxY + 11);
    }

    void renderTicket(const ScreenInfo& s) {
        const MovieItem& m = *s.movie;
        bool en = (s.lang == LANG_EN);
        progressColor = TK_RED;
        tft.fillScreen(TK_BG);
        tft.fillRoundRect(6, 8, 308, 224, 8, TK_PAPER);
        tft.fillCircle(124, 8, 8, TK_BG);              // muescas del troquel
        tft.fillCircle(124, 231, 8, TK_BG);
        for (int y = 22; y < 220; y += 7) tft.fillRect(123, y, 3, 3, TK_DARK);

        // Matriz (izquierda)
        drawPoster(m, 11, 14, TK_DARK, TK_INK);
        tft.drawRect(10, 13, POSTER_W + 2, POSTER_H + 2, TK_DARK);
        font(2);
        tft.setTextColor(TK_RED);
        tft.setTextDatum(TC_DATUM);
        tft.drawString(en ? "ADMIT ONE" : "ADMITE UNO", 65, 181);
        char num[16];
        snprintf(num, sizeof(num), "N. %06lu", (unsigned long)((m.year * 7919UL + s.index * 131UL) % 1000000UL));
        font(1);
        tft.setTextColor(TK_SUB);
        tft.drawString(num, 65, 199);
        stars(38, 219, 5, m.rating, TK_RED, TK_DARK);

        // Cuerpo de la entrada (derecha)
        const int rx = 132, rw = 174;
        tft.fillRect(rx, 16, rw, 20, TK_RED);
        char band[32];
        snprintf(band, sizeof(band), en ? "LETTERDECK  -  SCREEN %d" : "LETTERDECK  -  SALA %d", s.index % 8 + 1);
        font(2);
        tft.setTextColor(TK_INK);
        tft.setTextDatum(TC_DATUM);
        tft.drawString(band, rx + rw / 2, 18);

        int y = titleBlock(cleanText(m.title), rx, 42, rw, true, TK_INK);
        font(2);
        tft.setTextColor(TK_SUB);
        tft.setTextDatum(TL_DATUM);
        tft.drawString(fitWidth(metaLine(m), rw), rx, y + 1);
        y += 20;

        ticketBoxY = y;
        char seat[6];
        snprintf(seat, sizeof(seat), "%d", m.year % 28 + 1);
        ticketBox(0, en ? "ROW" : "FILA", String((char)('A' + s.index % 12)));
        ticketBox(1, en ? "SEAT" : "BUTACA", String(seat));
        String date = "--";
        if (s.timeValid) {
            char d[12];
            snprintf(d, sizeof(d), "%d %s", s.now.tm_mday, (en ? MON3_EN : MON3_ES)[s.now.tm_mon]);
            date = d;
        }
        ticketBox(2, en ? "DATE" : "FECHA", date);
        clockTicket(s);
        y += 32;

        font(1);
        tft.setTextColor(TK_RED);
        tft.setTextDatum(TL_DATUM);
        tft.drawString(viewHeader(s.view, s.lang), rx, y);
        viewDots(rx + rw, y + 3, s.view, TK_RED, TK_SUB);
        y += 11;
        font(2);
        tft.setTextColor(TK_INK);
        paragraph(cleanText(viewText(m, s.view, s.lang)), rx, y, rw, 15, 209);

        // Codigo de barras generado a partir del titulo
        uint32_t h = 2166136261UL;
        for (const char* p = m.title; *p; p++) h = (h ^ (uint8_t)*p) * 16777619UL;
        int x = rx;
        bool bar = true;
        while (x < rx + rw) {
            int bw = 1 + (h & 3);
            h = h * 1103515245UL + 12345UL;
            if (x + bw > rx + rw) bw = rx + rw - x;
            if (bar) tft.fillRect(x, 212, bw, 13, TK_INK);
            x += bw;
            bar = !bar;
        }
    }
    void clockTicket(const ScreenInfo& s) {
        bool en = (s.lang == LANG_EN);
        ticketBox(3, en ? "TIME" : "HORA", (s.showClock && s.timeValid) ? clockText(s) : String("20:30"));
    }

    // ═════════════════════════════════════════════════════════════════════
    //  TEMA 5 · CALENDARIO
    // ═════════════════════════════════════════════════════════════════════
    static constexpr uint16_t CA_RED  = rgb565(198, 40, 40);
    static constexpr uint16_t CA_RED2 = rgb565(120, 18, 22);
    static constexpr uint16_t CA_RING = rgb565(205, 208, 212);

    void renderCalendar(const ScreenInfo& s) {
        const MovieItem& m = *s.movie;
        bool en = (s.lang == LANG_EN);
        progressColor = CA_RED;
        tft.fillScreen(CLR_LB_BG);

        // Cabecera tipo hoja de calendario
        tft.fillRect(0, 0, SCREEN_W, 48, CA_RED);
        tft.drawFastHLine(0, 48, SCREEN_W, CA_RED2);
        for (int x = 24; x < SCREEN_W; x += 34) tft.fillRoundRect(x - 2, -4, 5, 11, 2, CA_RING);

        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(TFT_WHITE);
        if (s.timeValid) {
            font(&FreeSansBold18pt7b);
            char d[4];
            snprintf(d, sizeof(d), "%d", s.now.tm_mday);
            tft.drawString(d, 10, 12);
            int dx = 14 + tft.textWidth(d);
            font(2);
            tft.drawString((en ? WDAY_EN : WDAY_ES)[s.now.tm_wday], dx, 11);
            char my[20];
            snprintf(my, sizeof(my), "%s %d", (en ? MONTH_EN : MONTH_ES)[s.now.tm_mon], s.now.tm_year + 1900);
            tft.setTextColor(rgb565(255, 210, 210));
            tft.drawString(my, dx, 27);
        } else {
            font(2);
            tft.drawString(en ? "Waiting for the time..." : "Esperando la hora...", 12, 16);
        }
        clockCalendar(s);

        // Poster
        drawPoster(m, 10, 58, CLR_LB_CARD, CLR_LB_WHITE);
        tft.drawRect(9, 57, POSTER_W + 2, POSTER_H + 2, CLR_LB_BORDER);

        const int rx = 130, rw = 182;
        int y = 58;
        String label = topLabel(s);
        font(1);
        if (s.filmOfDay) {
            int bw = tft.textWidth(label) + 12;
            tft.fillRoundRect(rx, y - 2, bw, 13, 3, CLR_LB_GREEN);
            tft.setTextColor(CLR_LB_BG);
            tft.drawString(label, rx + 6, y + 1);
        } else {
            tft.setTextColor(seasonColor(m.theme));
            tft.drawString(label, rx, y + 1);
        }
        y += 16;

        y = titleBlock(cleanText(m.title), rx, y, rw, false, CLR_LB_WHITE);
        font(2);
        tft.setTextColor(CLR_LB_MUTED);
        tft.drawString(fitWidth(metaLine(m), rw), rx, y + 1);
        y += 20;
        int sw = stars(rx, y + 6, 5, m.rating, CLR_LB_GREEN, CLR_LB_BORDER);
        tft.setTextColor(CLR_LB_GREEN);
        tft.drawString(ratingText(m.rating), rx + sw + 6, y - 1);
        y += 20;

        font(1);
        tft.setTextColor(CLR_LB_CYAN);
        tft.drawString(viewHeader(s.view, s.lang), rx, y);
        viewDots(rx + rw, y + 3, s.view, CLR_LB_CYAN, CLR_LB_BORDER);
        y += 12;
        font(2);
        tft.setTextColor(CLR_LB_WHITE);
        paragraph(cleanText(viewText(m, s.view, s.lang)), rx, y, rw, 16, 208);

        // Progreso del ano
        if (s.timeValid) {
            int year = s.now.tm_year + 1900;
            int days = ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0) ? 366 : 365;
            int done = s.now.tm_yday + 1;
            char b[32];
            snprintf(b, sizeof(b), en ? "DAY %d OF %d" : "DIA %d DE %d", done, days);
            font(1);
            tft.setTextColor(CLR_LB_MUTED);
            tft.drawString(b, rx, 214);
            int bx = rx + tft.textWidth(b) + 8, bw = rx + rw - bx;
            tft.fillRoundRect(bx, 215, bw, 6, 3, CLR_LB_BORDER);
            tft.fillRoundRect(bx, 215, max(6, bw * done / days), 6, 3, CA_RED);
        }
    }
    void clockCalendar(const ScreenInfo& s) {
        tft.fillRect(236, 10, 80, 32, CA_RED);
        if (!s.showClock || !s.timeValid) return;
        font(4);
        tft.setTextColor(TFT_WHITE);
        tft.setTextDatum(TR_DATUM);
        tft.drawString(clockText(s), 312, 13);
    }

    // ═════════════════════════════════════════════════════════════════════
    //  TEMA 6 · AMBIENTE (color del poster)
    // ═════════════════════════════════════════════════════════════════════
    uint16_t ambRow(int y) {
        uint8_t c[3];
        for (int i = 0; i < 3; i++) c[i] = ambTop[i] + (int)(ambBot[i] - ambTop[i]) * y / (SCREEN_H - 1);
        return rgb565(c[0], c[1], c[2]);
    }

    void renderAmbient(const ScreenInfo& s) {
        const MovieItem& m = *s.movie;
        // 1. Color medio del poster (decodificando sin dibujar)
        uint8_t r = 40, g = 44, b = 52;
        if (m.posterData && m.posterLen > 0) {
            _avgR = _avgG = _avgB = _avgN = 0;
            TJpgDec.setCallback(jpg_average_cb);
            TJpgDec.drawJpg(0, 0, m.posterData, m.posterLen);
            TJpgDec.setCallback(tft_output);
            if (_avgN) { r = _avgR / _avgN; g = _avgG / _avgN; b = _avgB / _avgN; }
        }
        // Realzar la saturacion para que el fondo no quede gris
        int lum = (r * 3 + g * 6 + b) / 10;
        int rr = constrain(lum + (r - lum) * 3 / 2, 0, 255);
        int gg = constrain(lum + (g - lum) * 3 / 2, 0, 255);
        int bb = constrain(lum + (b - lum) * 3 / 2, 0, 255);
        ambTop[0] = rr * 45 / 100; ambTop[1] = gg * 45 / 100; ambTop[2] = bb * 45 / 100;
        ambBot[0] = rr * 10 / 100; ambBot[1] = gg * 10 / 100; ambBot[2] = bb * 10 / 100;
        // Acento: el mismo tono, aclarado hasta que se lea bien
        int ar = rr, ag = gg, ab = bb;
        while ((ar * 3 + ag * 6 + ab) / 10 < 170) { ar = (ar + 255) / 2; ag = (ag + 255) / 2; ab = (ab + 255) / 2; }
        uint16_t acc = rgb565(ar, ag, ab);
        progressColor = acc;

        for (int y = 0; y < SCREEN_H; y++) tft.drawFastHLine(0, y, SCREEN_W, ambRow(y));

        tft.fillRect(18, 43, POSTER_W, POSTER_H, rgb565(ambBot[0] / 2, ambBot[1] / 2, ambBot[2] / 2));
        drawPoster(m, 14, 39, ambBot[0], TFT_WHITE);

        const int rx = 138, rw = 172;
        font(1);
        tft.setTextColor(acc);
        tft.setTextDatum(TL_DATUM);
        tft.drawString(topLabel(s), rx, 30);
        clockAmbient(s);

        int y = titleBlock(cleanText(m.title), rx, 44, rw, false, TFT_WHITE);
        font(2);
        tft.setTextColor(rgb565(214, 214, 214));
        tft.drawString(fitWidth(metaLine(m), rw), rx, y + 1);
        y += 20;
        int sw = stars(rx, y + 6, 5, m.rating, acc, rgb565(ambTop[0] / 2 + 30, ambTop[1] / 2 + 30, ambTop[2] / 2 + 30));
        tft.setTextColor(acc);
        tft.drawString(ratingText(m.rating), rx + sw + 6, y - 1);
        y += 22;

        font(1);
        tft.setTextColor(acc);
        tft.drawString(viewHeader(s.view, s.lang), rx, y);
        viewDots(rx + rw, y + 3, s.view, acc, rgb565(150, 150, 150));
        y += 12;
        font(2);
        tft.setTextColor(TFT_WHITE);
        paragraph(cleanText(viewText(m, s.view, s.lang)), rx, y, rw, 16, 224);
    }
    void clockAmbient(const ScreenInfo& s) {
        for (int y = 6; y < 24; y++) tft.drawFastHLine(256, y, 58, ambRow(y));
        if (!s.showClock || !s.timeValid) return;
        font(2);
        tft.setTextColor(TFT_WHITE);
        tft.setTextDatum(TR_DATUM);
        tft.drawString(clockText(s), 310, 7);
    }

    // ═════════════════════════════════════════════════════════════════════
    //  TEMAS 7..9 (v3) · PANORAMICO, FICHA TECNICA Y "PANORAMICO+FICHA"
    //  Bocetos en Figma: "CYD Cinema - bocetos", marcos 06 y 07.
    //  Muestran a la vez la cita y la curiosidad (o la sinopsis, al tocar
    //  el poster). Tipografia Lato suavizada y acento con el color del poster.
    // ═════════════════════════════════════════════════════════════════════
    static uint32_t rd32(const uint8_t* p) {
        return ((uint32_t)pgm_read_byte(p) << 24) | ((uint32_t)pgm_read_byte(p + 1) << 16) |
               ((uint32_t)pgm_read_byte(p + 2) << 8) | (uint32_t)pgm_read_byte(p + 3);
    }
    // Carga una fuente .vlw de Flash. La libreria calcula el ancho del espacio
    // "a ojo" (demasiado ancho con Lato): se usa el avance real del glifo 0x20.
    void sfont(const uint8_t* f) {
        tft.loadFont(f);
        uint32_t n = rd32(f);
        for (uint32_t i = 0; i < n; i++) {
            const uint8_t* g = f + 24 + i * 28;
            if (rd32(g) == 0x20) { tft.gFont.spaceWidth = (uint16_t)rd32(g + 12); break; }
        }
    }
    // Texto con espaciado entre letras (etiquetas en mayusculas). Devuelve la X final.
    int tracked(const String& s, int x, int y, int ls) {
        tft.setTextDatum(TL_DATUM);
        for (unsigned i = 0; i < s.length(); i++) {
            if (s[i] == ' ') { x += tft.gFont.spaceWidth + ls; continue; }
            String c = s.substring(i, i + 1);
            tft.drawString(c, x, y);
            x += tft.textWidth(c) + ls;
        }
        return x;
    }
    // Indicador de 2 vistas (curiosidad / sinopsis), alineado a la derecha
    void twoDots(int xRight, int cy, int active, uint16_t on, uint16_t off) {
        int x = xRight - 20;
        for (int i = 0; i < 2; i++) {
            if (i == active) { tft.fillRoundRect(x, cy - 2, 12, 4, 2, on); x += 16; }
            else             { tft.fillCircle(x + 2, cy, 2, off); x += 8; }
        }
    }
    // Titulo en Lato Bold 22 (hasta 2 lineas). Devuelve la Y siguiente.
    int latoTitle(const String& t, int x, int y, int w, uint16_t fg, uint16_t bg) {
        sfont(LATO_B22);
        tft.setTextColor(fg, bg);
        String lines[2];
        int n = splitLines(t, w, lines, 2);
        tft.setTextDatum(TL_DATUM);
        for (int i = 0; i < n; i++) { tft.drawString(lines[i], x, y); y += 25; }
        return y;
    }
    static const char* secondHeader(const ScreenInfo& s) {
        if (s.view == VIEW_SYNOPSIS) return (s.lang == LANG_EN) ? "SYNOPSIS" : "SINOPSIS";
        return (s.lang == LANG_EN) ? "TRIVIA" : "CURIOSIDAD";
    }
    static const char* secondText(const ScreenInfo& s) {
        return (s.view == VIEW_SYNOPSIS) ? s.movie->getSynopsis(s.lang) : s.movie->getCuriosity(s.lang);
    }

    // ── Color de acento de la pelicula, sacado de su poster ──────────────
    // El tono con mas peso (pixeles saturados y luminosos) del poster,
    // aclarado para que se lea sobre fondo oscuro. Se cachea por pelicula.
    const MovieItem* accMovie = nullptr;
    uint32_t         accKey = 0;
    uint16_t         accColor = 0;
    static void hsvClampToRgb(float r, float g, float b, uint8_t out[3]) {
        float mx = max(r, max(g, b)), mn = min(r, min(g, b)), d = mx - mn;
        float h = 0, s = (mx > 0) ? d / mx : 0, v = mx / 255.0f;
        if (d > 0) {
            if (mx == r)      h = (g - b) / d;
            else if (mx == g) h = 2.0f + (b - r) / d;
            else              h = 4.0f + (r - g) / d;
            h /= 6.0f;
            if (h < 0) h += 1.0f;
        }
        s = constrain(s, 0.45f, 0.85f);
        if (v < 0.92f) v = 0.92f;
        int i = (int)(h * 6.0f) % 6;
        float f = h * 6.0f - (int)(h * 6.0f), p = v * (1 - s), q = v * (1 - f * s), t = v * (1 - (1 - f) * s);
        float rr, gg, bb;
        switch (i) {
            case 0:  rr = v; gg = t; bb = p; break;
            case 1:  rr = q; gg = v; bb = p; break;
            case 2:  rr = p; gg = v; bb = t; break;
            case 3:  rr = p; gg = q; bb = v; break;
            case 4:  rr = t; gg = p; bb = v; break;
            default: rr = v; gg = p; bb = q; break;
        }
        out[0] = (uint8_t)(rr * 255); out[1] = (uint8_t)(gg * 255); out[2] = (uint8_t)(bb * 255);
    }
    uint16_t accentFor(const MovieItem& m) {
        uint32_t key = movieKey(m);
        if (accMovie == &m && accKey == key) return accColor;
        accMovie = &m;
        accKey = key;
        // Excepciones: el color "de la pelicula" no siempre es el que mas ocupa
        // en el poster (Pulp Fiction es el amarillo del titulo, no el fondo rojo).
        if (strcmp(m.title, "Pulp Fiction") == 0) return accColor = rgb565(242, 214, 73);
        uint8_t c[3] = {224, 179, 84};                 // dorado si el poster no tiene color
        if (m.posterData && m.posterLen > 0) {
            for (int k = 0; k < HUE_BINS; k++) _hueW[k] = _hueR[k] = _hueG[k] = _hueB[k] = 0;
            TJpgDec.setJpgScale(2);                     // 54x81 basta y es rapido
            TJpgDec.setCallback(jpg_hue_cb);
            TJpgDec.drawJpg(0, 0, m.posterData, m.posterLen);
            TJpgDec.setCallback(tft_output);
            TJpgDec.setJpgScale(1);
            float tot = 0, best = 0;
            int bk = -1;
            for (int k = 0; k < HUE_BINS; k++) {
                tot += _hueW[k];
                float sc = _hueW[k] + 0.5f * (_hueW[(k + HUE_BINS - 1) % HUE_BINS] + _hueW[(k + 1) % HUE_BINS]);
                if (sc > best) { best = sc; bk = k; }
            }
            if (bk >= 0 && tot >= 4.0f) {
                float w = 0, r = 0, g = 0, b = 0;
                for (int d = -1; d <= 1; d++) {
                    int k = (bk + d + HUE_BINS) % HUE_BINS;
                    w += _hueW[k]; r += _hueR[k]; g += _hueG[k]; b += _hueB[k];
                }
                hsvClampToRgb(r / w, g / w, b / w, c);
            }
        }
        accColor = rgb565(c[0], c[1], c[2]);
        Serial.printf("[Tema] Acento de '%s': #%02X%02X%02X\n", m.title, c[0], c[1], c[2]);
        return accColor;
    }

    // ── TEMA 7 · PANORAMICO (subtitulos) ─────────────────────────────────
    static constexpr uint16_t WD_BAND  = rgb565(22, 22, 26);
    static constexpr uint16_t WD_TEXT  = rgb565(244, 242, 238);
    static constexpr uint16_t WD_MUTED = rgb565(160, 160, 168);
    static constexpr uint16_t WD_DIM   = rgb565(110, 110, 118);
    static constexpr uint16_t WD_BODY  = rgb565(200, 200, 204);
    static constexpr uint16_t WD_OFF   = rgb565(58, 58, 64);

    void renderWide(const ScreenInfo& s) {
        const MovieItem& m = *s.movie;
        uint16_t acc = accentFor(m);
        tft.fillScreen(TFT_BLACK);
        tft.fillRect(0, 20, SCREEN_W, 166, WD_BAND);         // la "pantalla" entre bandas negras
        drawPoster(m, 14, 22, WD_OFF, WD_TEXT);

        // Banda superior: solo la hora (sin etiqueta de temporada, a peticion del usuario)
        clockWide(s);

        // Columna derecha: titulo, datos, nota y curiosidad / sinopsis
        const int rx = 136, rw = 170;
        int y = latoTitle(cleanText(m.title), rx, 28, rw, WD_TEXT, WD_BAND);
        sfont(LATO_R12);
        tft.setTextColor(WD_MUTED, WD_BAND);
        tft.drawString(fitWidth(String(m.year) + " \xC2\xB7 " + cleanText(m.director), rw), rx, y + 1);
        y += 19;
        int sw = stars(rx, y + 6, 4, m.rating, acc, WD_OFF);
        sfont(LATO_B11);
        tft.setTextColor(acc, WD_BAND);
        tft.drawString(ratingText(m.rating), rx + sw + 5, y);
        y += 19;
        secMovie = &m; secKey = movieKey(m); secY = y; secBottom = 185; secBg = WD_BAND; secOff = WD_OFF;
        drawSecond(s);

        // Banda inferior: la cita como subtitulo, centrada
        sfont(LATO_R13);
        tft.setTextColor(acc, TFT_BLACK);
        String lines[2];
        int n = splitLines(cleanText(m.getQuote(s.lang)), 296, lines, 2);
        int ly = 186 + (54 - n * 17) / 2;
        tft.setTextDatum(TC_DATUM);
        for (int i = 0; i < n; i++) { tft.drawString(lines[i], SCREEN_W / 2, ly); ly += 17; }
        tft.setTextDatum(TL_DATUM);
    }
    void clockWide(const ScreenInfo& s) {
        // Hora centrada en la banda negra superior
        tft.fillRect(0, 0, SCREEN_W, 20, TFT_BLACK);
        if (!s.showClock || !s.timeValid) return;
        sfont(LATO_B11);
        tft.setTextColor(WD_MUTED, TFT_BLACK);
        String t = clockText(s);
        int w = tft.textWidth(t) + 2 * ((int)t.length() - 1);
        tracked(t, (SCREEN_W - w) / 2, 4, 2);
    }

    // ── TEMA 8 · FICHA TECNICA ────────────────────────────────────────────
    static constexpr uint16_t SH_BG    = rgb565(17, 19, 21);
    static constexpr uint16_t SH_LINE  = rgb565(38, 41, 44);
    static constexpr uint16_t SH_LABEL = rgb565(106, 111, 117);
    static constexpr uint16_t SH_VALUE = rgb565(230, 230, 232);
    static constexpr uint16_t SH_QUOTE = rgb565(232, 230, 225);
    static constexpr uint16_t SH_BODY  = rgb565(200, 200, 204);
    static constexpr uint16_t SH_OFF   = rgb565(46, 50, 54);

    void renderSheet(const ScreenInfo& s) {
        const MovieItem& m = *s.movie;
        uint16_t acc = accentFor(m);
        bool en = (s.lang == LANG_EN);
        tft.fillScreen(SH_BG);
        drawPoster(m, 14, 14, SH_OFF, SH_VALUE);

        // Bajo el poster: nota grande y estrellas
        sfont(LATO_B22);
        tft.setTextColor(acc, SH_BG);
        String rt = ratingText(m.rating);
        tft.drawString(rt, 14, 183);
        int rtw = tft.textWidth(rt);
        stars(14 + rtw + 8, 195, 4, m.rating, acc, SH_OFF);
        clockSheet(s);

        // Columna derecha
        const int rx = 136, rw = 170;
        int y = latoTitle(cleanText(m.title), rx, 10, rw, SH_VALUE, SH_BG) + 4;
        const char* keys[3] = { en ? "YEAR" : "ANO", en ? "DIRECTOR" : "DIRECCION", en ? "GENRE" : "GENERO" };
        String vals[3] = { String(m.year), cleanText(m.director), cleanText(m.getGenre(s.lang)) };
        for (int i = 0; i < 3; i++) {
            tft.fillRect(rx, y, rw, 1, SH_LINE);
            sfont(LATO_B9);
            tft.setTextColor(SH_LABEL, SH_BG);
            int kx = tracked(keys[i], rx, y + 8, 1);
            sfont(LATO_R12);
            tft.setTextColor(SH_VALUE, SH_BG);
            tft.setTextDatum(TR_DATUM);
            tft.drawString(fitWidth(vals[i], rx + rw - kx - 8), rx + rw, y + 6);
            tft.setTextDatum(TL_DATUM);
            y += 24;
        }
        tft.fillRect(rx, y, rw, 1, SH_LINE);
        y += 7;

        // Cita (2 lineas como mucho) y curiosidad / sinopsis
        sfont(LATO_I12);
        tft.setTextColor(SH_QUOTE, SH_BG);
        y = paragraph(cleanText(m.getQuote(s.lang)), rx, y, rw, 15, y + 30) + 5;
        secMovie = &m; secKey = movieKey(m); secY = y; secBottom = 238; secBg = SH_BG; secOff = SH_OFF;
        drawSecond(s);
    }

    // Etiqueta CURIOSIDAD/SINOPSIS, indicador y texto (comun a los temas 7..9)
    void drawSecond(const ScreenInfo& s) {
        uint16_t acc = accentFor(*s.movie);
        int y = secY;
        sfont(LATO_B9);
        tft.setTextColor(acc, secBg);
        tracked(secondHeader(s), SEC_X, y, 1);
        twoDots(SEC_X + SEC_W, y + 5, s.view == VIEW_SYNOPSIS ? 1 : 0, acc, secOff);
        y += 14;
        sfont(LATO_R11);
        tft.setTextColor(secBg == SH_BG ? SH_BODY : WD_BODY, secBg);
        paragraph(cleanText(secondText(s)), SEC_X, y, SEC_W, 14, secBottom - 1);
    }
    // Esquina inferior izquierda: la hora (o "LETTERBOXD" si no hay reloj)
    void clockSheet(const ScreenInfo& s) {
        tft.fillRect(14, 212, 108, 22, SH_BG);
        if (s.showClock && s.timeValid) {
            sfont(LATO_R12);
            tft.setTextColor(SH_LABEL, SH_BG);
            tft.drawString(clockText(s), 14, 214);
        } else {
            sfont(LATO_B9);
            tft.setTextColor(rgb565(85, 89, 94), SH_BG);
            tracked("LETTERBOXD", 14, 216, 2);
        }
    }
};

constexpr int ThemeUI::TK_BOX_X[4];
constexpr int ThemeUI::TK_BOX_W[4];
