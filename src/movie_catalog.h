#pragma once
// ═══════════════════════════════════════════════════════════════════════════
//  CATALOGO DE PELICULAS = las 40 integradas en Flash + las de la microSD
//
//  En la tarjeta:
//    /letterdeck/catalog.tsv        una pelicula por linea, 16 campos separados
//                                   por tabuladores (ver tools/make_sd_catalog.py)
//    /letterdeck/posters/<x>.jpg    poster 108x162 JPEG baseline
//
//  Al arrancar solo se guarda en RAM donde empieza cada linea y su temporada
//  (5 bytes por pelicula). La pelicula que se muestra se lee de la tarjeta en
//  ese momento (texto + poster) a una ranura en RAM.
//
//  La ranura TF de la ESP32-2432S028 (SCK 18, MISO 19, MOSI 23, CS 5) no tiene
//  bus SPI libre: la pantalla usa VSPI y el tactil HSPI. Se le presta el bus del
//  tactil solo mientras se lee o escribe, y se le devuelve despues.
//
//  Por serie se pueden subir archivos a la tarjeta (comando "U", protocolo con
//  confirmacion por bloques y CRC32): tools/sd_upload.py.
// ═══════════════════════════════════════════════════════════════════════════
#include <Arduino.h>
#include <SD.h>
#include "movies_db.h"
#include "touch_controller.h"

#define SD_DIR          "/letterdeck"
#define SD_CATALOG      SD_DIR "/catalog.tsv"
#define SD_POSTER_DIR   SD_DIR "/posters/"
#define SD_PIN_SCK      18
#define SD_PIN_MISO     19
#define SD_PIN_MOSI     23
#define SD_PIN_CS       5
#define SD_MAX_MOVIES   2000
#define SD_LINE_MAX     2048
#define SD_POSTER_MAX   32768   // posters de la SD en calidad 90 (~10-15 KB)

class MovieCatalog {
public:
    explicit MovieCatalog(CinemaTouch& t) : touch(t), sdSPI(HSPI) {}

    // Lee el indice de la tarjeta. Se puede llamar de nuevo tras subir un catalogo.
    void begin() {
        sdCount = 0;
        slotIdx = -1;
        if (!mount()) {
            Serial.println("[SD] Sin tarjeta: solo las peliculas integradas");
            return;
        }
        File f = SD.open(SD_CATALOG, FILE_READ);
        if (!f) {
            Serial.println("[SD] Tarjeta lista, pero sin " SD_CATALOG);
            unmount();
            return;
        }
        if (!offs)   offs   = (uint32_t*)malloc(SD_MAX_MOVIES * sizeof(uint32_t));
        if (!themes) themes = (uint8_t*)malloc(SD_MAX_MOVIES);
        if (!offs || !themes) { f.close(); unmount(); return; }

        // Recorrido por bloques: inicio de cada linea y su campo 7 (temporada)
        static uint8_t buf[512];
        uint32_t pos = 0, lineStart = 0;
        int tabs = 0;
        bool comment = false, empty = true;
        int themeVal = 0;
        auto endLine = [&]() {
            if (!comment && !empty && tabs >= 15 && sdCount < SD_MAX_MOVIES) {
                offs[sdCount] = lineStart;
                themes[sdCount] = (uint8_t)themeVal;
                sdCount++;
            }
        };
        int n;
        while ((n = f.read(buf, sizeof(buf))) > 0) {
            for (int i = 0; i < n; i++, pos++) {
                char c = (char)buf[i];
                if (c == '\n') {
                    endLine();
                    lineStart = pos + 1; tabs = 0; comment = false; empty = true; themeVal = 0;
                    continue;
                }
                if (empty && c == '#') comment = true;
                if (c != '\r') empty = false;
                if (c == '\t') { tabs++; continue; }
                if (tabs == 6 && c >= '0' && c <= '9') themeVal = themeVal * 10 + (c - '0');
            }
        }
        endLine();   // ultima linea sin salto
        f.close();
        unmount();
        Serial.printf("[SD] %d peliculas en la microSD (+%u integradas)\n", sdCount, (unsigned)TOTAL_EMBEDDED_MOVIES);
    }

    int count() const { return (int)TOTAL_EMBEDDED_MOVIES + sdCount; }
    int sdMovies() const { return sdCount; }

    MovieTheme theme(int idx) const {
        if (idx < (int)TOTAL_EMBEDDED_MOVIES) return EMBEDDED_MOVIES[idx].theme;
        int i = idx - (int)TOTAL_EMBEDDED_MOVIES;
        return (i < sdCount) ? (MovieTheme)themes[i] : THEME_ALL_YEAR;
    }

    // Pelicula idx. Las de la tarjeta se cargan en una unica ranura: la
    // referencia devuelta deja de valer al pedir otra pelicula de la tarjeta.
    const MovieItem& get(int idx) {
        if (idx < (int)TOTAL_EMBEDDED_MOVIES || sdCount == 0) {
            if (idx < 0 || idx >= (int)TOTAL_EMBEDDED_MOVIES) idx = 0;
            return EMBEDDED_MOVIES[idx];
        }
        if (idx == slotIdx) return slot;
        int i = idx - (int)TOTAL_EMBEDDED_MOVIES;
        if (i >= sdCount) return EMBEDDED_MOVIES[0];
        if (!loadSlot(i)) {                 // tarjeta extraida o linea rota
            Serial.printf("[SD] No se pudo leer la pelicula %d\n", idx);
            return EMBEDDED_MOVIES[idx % TOTAL_EMBEDDED_MOVIES];
        }
        slotIdx = idx;
        return slot;
    }

    // ── Comprobacion (comando serie "d") ─────────────────────────────────
    void probe() {
        if (!mount()) { Serial.println("[SD] No hay tarjeta o no se puede leer"); return; }
        uint8_t t = SD.cardType();
        const char* tn = (t == CARD_MMC) ? "MMC" : (t == CARD_SD) ? "SD" : (t == CARD_SDHC) ? "SDHC" : "desconocida";
        Serial.printf("[SD] Tarjeta %s: %llu MB, usados %llu MB\n", tn,
                      SD.cardSize() / (1024ULL * 1024ULL), SD.usedBytes() / (1024ULL * 1024ULL));
        File root = SD.open("/");
        int n = 0;
        for (File f = root.openNextFile(); f && n < 30; f = root.openNextFile(), n++) {
            Serial.printf("[SD]   %s%s  %u\n", f.name(), f.isDirectory() ? "/" : "", (unsigned)f.size());
            f.close();
        }
        root.close();
        File cat = SD.open(SD_CATALOG, FILE_READ);
        if (cat) { Serial.printf("[SD] " SD_CATALOG ": %u bytes\n", (unsigned)cat.size()); cat.close(); }
        unmount();
        Serial.printf("[SD] Indice: %d peliculas de la tarjeta\n", sdCount);
    }

    // ── Subida de un archivo por serie (comando "U") ─────────────────────
    //  PC -> "U<ruta>\t<bytes>\n"            CYD -> "READY\n"  (o "ERR ...")
    //  PC -> bloques de hasta 1024 bytes;    CYD -> "K\n" tras escribir cada uno
    //  CYD -> "DONE <bytes> <crc32 hex>\n"
    void receiveFile(Stream& io) {
        char hdr[160];
        size_t h = io.readBytesUntil('\n', hdr, sizeof(hdr) - 1);
        hdr[h] = 0;
        char* tab = strchr(hdr, '\t');
        if (!tab || hdr[0] != '/') { io.println("ERR cabecera"); return; }
        *tab = 0;
        long total = atol(tab + 1);
        if (total < 0 || total > 4L * 1024 * 1024 || strncmp(hdr, SD_DIR "/", strlen(SD_DIR) + 1) != 0 ||
            strstr(hdr, "..")) {
            io.println("ERR ruta o tamano");
            return;
        }
        if (!mount()) { io.println("ERR sin tarjeta"); return; }
        // Crear las carpetas intermedias
        for (char* p = hdr + 1; *p; p++) {
            if (*p == '/') { *p = 0; if (!SD.exists(hdr)) SD.mkdir(hdr); *p = '/'; }
        }
        File f = SD.open(hdr, FILE_WRITE);
        if (!f) { unmount(); io.println("ERR no se puede crear"); return; }
        io.println("READY");
        static uint8_t chunk[1024];
        uint32_t crc = 0xFFFFFFFF;
        long got = 0;
        bool ok = true;
        while (got < total) {
            size_t want = (size_t)min<long>(sizeof(chunk), total - got);
            size_t r = 0;
            uint32_t t0 = millis();
            while (r < want && millis() - t0 < 5000) {
                int a = io.available();
                if (a > 0) r += io.readBytes(chunk + r, min<size_t>((size_t)a, want - r));
                else delay(1);
            }
            if (r < want) { ok = false; break; }
            if (f.write(chunk, r) != r) { ok = false; break; }
            for (size_t i = 0; i < r; i++) {
                crc ^= chunk[i];
                for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320 & (0u - (crc & 1)));
            }
            got += r;
            io.println("K");
        }
        f.close();
        if (!ok) SD.remove(hdr);
        unmount();
        if (!ok) { io.println("ERR tiempo agotado o escritura"); return; }
        io.printf("DONE %ld %08lX\n", got, (unsigned long)(crc ^ 0xFFFFFFFF));
    }

private:
    CinemaTouch& touch;
    SPIClass     sdSPI;
    uint32_t*    offs = nullptr;
    uint8_t*     themes = nullptr;
    int          sdCount = 0;

    // Ranura de la pelicula de la tarjeta que se esta mostrando
    int          slotIdx = -1;
    MovieItem    slot{};
    char         line[SD_LINE_MAX];
    uint8_t*     posterBuf = nullptr;

    bool mount() {
        touch.releaseBus();
        sdSPI.begin(SD_PIN_SCK, SD_PIN_MISO, SD_PIN_MOSI, SD_PIN_CS);
        if (SD.begin(SD_PIN_CS, sdSPI, 20000000)) return true;
        sdSPI.end();
        touch.reclaimBus();
        return false;
    }
    void unmount() {
        SD.end();
        sdSPI.end();
        touch.reclaimBus();
    }

    bool loadSlot(int i) {
        if (!mount()) return false;
        bool ok = false;
        File f = SD.open(SD_CATALOG, FILE_READ);
        if (f && f.seek(offs[i])) {
            size_t n = f.readBytesUntil('\n', line, sizeof(line) - 1);
            line[n] = 0;
            if (n && line[n - 1] == '\r') line[n - 1] = 0;
            char* fld[16];
            int k = 0;
            fld[k++] = line;
            for (char* p = line; *p && k < 16; p++) {
                if (*p == '\t') { *p = 0; fld[k++] = p + 1; }
            }
            if (k == 16) {
                slot.title        = fld[0];
                slot.year         = atoi(fld[1]);
                slot.director     = fld[2];
                slot.genre_es     = fld[3];
                slot.genre_en     = fld[4];
                slot.rating       = atof(fld[5]);
                slot.theme        = (MovieTheme)atoi(fld[6]);
                slot.tag_es       = fld[7];
                slot.tag_en       = fld[8];
                slot.quote_es     = fld[9];
                slot.quote_en     = fld[10];
                slot.curiosity_es = fld[11];
                slot.curiosity_en = fld[12];
                slot.synopsis_es  = fld[13];
                slot.synopsis_en  = fld[14];
                slot.posterUrl    = "";
                slot.posterData   = nullptr;
                slot.posterLen    = 0;
                ok = true;
                // Poster (si falta, los temas dibujan un cartel con el titulo)
                if (!posterBuf) posterBuf = (uint8_t*)malloc(SD_POSTER_MAX);
                String path = String(SD_POSTER_DIR) + fld[15];
                File p = (posterBuf && fld[15][0]) ? SD.open(path, FILE_READ) : File();
                if (p) {
                    size_t len = p.size();
                    if (len > 0 && len <= SD_POSTER_MAX && p.read(posterBuf, len) == (int)len) {
                        slot.posterData = posterBuf;
                        slot.posterLen  = len;
                    }
                    p.close();
                }
            }
        }
        if (f) f.close();
        unmount();
        return ok;
    }
};
