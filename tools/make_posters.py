"""
make_posters.py — Descarga los pósters de las 40 películas integradas,
los recorta/escala a 108x162 (JPEG baseline, compatible con TJpg_Decoder)
y genera src/embedded_posters.h (las 20 primeras) y src/embedded_posters_extra.h.

Calidad 85 sin submuestreo de color (4:4:4) y un enfoque suave tras escalar:
~9,5 KB por póster, el doble de nítido que los antiguos (calidad 72, 4:2:0).
Los originales se guardan en tools/.poster_cache/ para no volver a bajarlos.

Uso:   py tools/make_posters.py            (--rehacer para volver a comprimir todos)
Fuente: imagen principal del artículo de la Wikipedia en inglés (API REST).
"""
import io
import json
import os
import sys
import time
import urllib.parse
import urllib.error
import urllib.request

from PIL import Image, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
POSTER_DIR = os.path.join(ROOT, "src", "posters")
HEADER = os.path.join(ROOT, "src", "embedded_posters_extra.h")
HEADER_BASE = os.path.join(ROOT, "src", "embedded_posters.h")
CACHE = os.path.join(ROOT, "tools", ".poster_cache")
QUALITY = 85
W, H = 108, 162
UA = {"User-Agent": "letterdeck-poster-tool/1.0"}

# Las 20 de la v1 (antes eran pósters de TMDb a muy baja calidad)
FILMS_BASE = [
    ("alien", "Alien_(film)"),
    ("blade_runner_2049", "Blade_Runner_2049"),
    ("die_hard", "Die_Hard"),
    ("fight_club", "Fight_Club"),
    ("halloween", "Halloween_(1978_film)"),
    ("hereditary", "Hereditary_(film)"),
    ("home_alone", "Home_Alone"),
    ("interstellar", "Interstellar_(film)"),
    ("its_a_wonderful_life", "It's_a_Wonderful_Life"),
    ("parasite", "Parasite_(2019_film)"),
    ("psycho", "Psycho_(1960_film)"),
    ("pulp_fiction", "Pulp_Fiction"),
    ("scream", "Scream_(1996_film)"),
    ("the_godfather", "The_Godfather"),
    ("the_matrix", "The_Matrix"),
    ("the_nightmare_before_christmas", "The_Nightmare_Before_Christmas"),
    ("the_shining", "The_Shining_(film)"),
    ("the_silence_of_the_lambs", "The_Silence_of_the_Lambs_(film)"),
    ("the_thing", "The_Thing_(1982_film)"),
    ("whiplash", "Whiplash_(2014_film)"),
]

# nombre de variable C  ->  artículo de Wikipedia
FILMS = [
    ("the_exorcist", "The_Exorcist"),
    ("get_out", "Get_Out"),
    ("rosemarys_baby", "Rosemary's_Baby_(film)"),
    ("it_follows", "It_Follows"),
    ("the_babadook", "The_Babadook"),
    ("elf", "Elf_(film)"),
    ("gremlins", "Gremlins"),
    ("love_actually", "Love_Actually"),
    ("klaus", "Klaus_(film)"),
    ("edward_scissorhands", "Edward_Scissorhands"),
    ("everything_everywhere", "Everything_Everywhere_All_at_Once"),
    ("oppenheimer", "Oppenheimer_(film)"),
    ("moonlight", "Moonlight_(2016_film)"),
    ("pans_labyrinth", "Pan's_Labyrinth"),
    ("casablanca", "Casablanca_(film)"),
    ("spirited_away", "Spirited_Away"),
    ("goodfellas", "Goodfellas"),
    ("back_to_the_future", "Back_to_the_Future"),
    ("inception", "Inception"),
    ("amelie", "Amélie"),
]


def fetch(url, tries=5):
    """GET con reintentos: la Wikipedia responde 429 si se pide muy seguido."""
    for i in range(tries):
        try:
            req = urllib.request.Request(url, headers=UA)
            with urllib.request.urlopen(req, timeout=20) as r:
                return r.read()
        except urllib.error.HTTPError as e:
            if e.code != 429 or i == tries - 1:
                raise
            time.sleep(5 * (i + 1))
    raise RuntimeError("inalcanzable")


def poster_for(article):
    api = "https://en.wikipedia.org/api/rest_v1/page/summary/" + urllib.parse.quote(article)
    info = json.loads(fetch(api))
    img = info.get("originalimage") or info.get("thumbnail")
    if not img:
        raise RuntimeError("sin imagen")
    return Image.open(io.BytesIO(fetch(img["source"]))).convert("RGB")


def fit_2x3(img):
    """Recorta al centro a proporción 2:3 y escala a 108x162."""
    w, h = img.size
    target = W / H
    if w / h > target:            # demasiado ancho
        nw = int(h * target)
        img = img.crop(((w - nw) // 2, 0, (w - nw) // 2 + nw, h))
    else:                         # demasiado alto
        nh = int(w / target)
        img = img.crop((0, (h - nh) // 2, w, (h - nh) // 2 + nh))
    return img.resize((W, H), Image.Resampling.LANCZOS)


def source_image(var, article):
    """Original del artículo (de la caché si ya se bajó)."""
    path = os.path.join(CACHE, var + ".jpg")
    if os.path.exists(path):
        return Image.open(path).convert("RGB")
    img = poster_for(article)
    os.makedirs(CACHE, exist_ok=True)
    img.save(path, "JPEG", quality=95)
    time.sleep(2)
    return img


def write_header(header, films, title, redo):
    parts = ["#pragma once", "#include <Arduino.h>", "",
             f"// {title}",
             f"// Posters 108x162 JPEG baseline, calidad {QUALITY} 4:4:4.",
             "// Generado por tools/make_posters.py: no editar a mano.", ""]
    total = 0
    for var, article in films:
        path = os.path.join(POSTER_DIR, var + ".jpg")
        if redo or not os.path.exists(path):
            try:
                img = fit_2x3(source_image(var, article))
            except Exception as e:  # noqa: BLE001
                print(f"[ERROR] {article}: {e}")
                sys.exit(1)
            img = img.filter(ImageFilter.UnsharpMask(radius=1.0, percent=60, threshold=2))
            img.save(path, "JPEG", quality=QUALITY, optimize=True, progressive=False, subsampling=0)
            print(f"[OK] {var}.jpg")
        data = open(path, "rb").read()
        total += len(data)
        parts.append(f"// {var}.jpg ({len(data)} bytes)")
        parts.append(f"static const uint8_t poster_{var}[] PROGMEM = {{")
        for i in range(0, len(data), 16):
            parts.append("  " + ", ".join(f"0x{b:02X}" for b in data[i:i + 16]) + ",")
        parts.append("};")
        parts.append(f"static const size_t poster_{var}_len = {len(data)};")
        parts.append("")
    with open(header, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(parts))
    print(f"Cabecera escrita: {header} ({total} bytes de JPEG)")
    return total


def main():
    os.makedirs(POSTER_DIR, exist_ok=True)
    redo = "--rehacer" in sys.argv
    t = write_header(HEADER_BASE, FILMS_BASE, "Posters de las 20 peliculas de la v1.", redo)
    t += write_header(HEADER, FILMS, "Posters de las 20 peliculas anadidas en la v2.", redo)
    print(f"Total: {t // 1024} KB")


if __name__ == "__main__":
    main()
