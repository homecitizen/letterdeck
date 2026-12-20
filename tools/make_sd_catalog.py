"""
make_sd_catalog.py — Genera el catálogo de la microSD de la CYD.

Lee las películas de tools/sd_movies_*.py, descarga los pósters (Wikipedia,
como make_posters.py), los deja en 108x162 JPEG baseline y escribe:

    sd/letterdeck/catalog.tsv
    sd/letterdeck/posters/<slug>.jpg

La carpeta sd/ es una copia exacta de lo que va en la tarjeta: se puede copiar
a mano a la raíz de la microSD o subir por USB con tools/sd_upload.py.

Formato de catalog.tsv (UTF-8 sin tildes, un registro por línea, 16 campos
separados por tabuladores; las líneas que empiezan por # se ignoran):
    titulo, año, director, genero_es, genero_en, nota, temporada(0-5), etiqueta_es,
    etiqueta_en, cita_es, cita_en, curiosidad_es, curiosidad_en, sinopsis_es,
    sinopsis_en, archivo_poster
Temporadas: 0 todo el año, 1 Halloween, 2 Navidad, 3 Oscar, 4 aniversario, 5 top Letterboxd,
6 cine de autor. Las películas se intercalan por archivo para que la rotación mezcle géneros.

Uso:   py tools/make_sd_catalog.py            (los pósters ya bajados no se repiten)
"""
import glob
import importlib.util
import os
import re
import sys
import time
import unicodedata

from PIL import Image, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_posters import fetch, fit_2x3  # noqa: E402
import io  # noqa: E402
import json  # noqa: E402
import urllib.parse  # noqa: E402


def poster_for(article):
    """Imagen original del artículo; si Wikipedia la limita (archivos muy grandes), la miniatura de 330 px.
    Con "File:Nombre.jpg" se baja directamente ese archivo (artículos sin póster)."""
    if article.startswith("File:"):
        url = "https://en.wikipedia.org/wiki/Special:FilePath/" + urllib.parse.quote(article[5:]) + "?width=400"
        return Image.open(io.BytesIO(fetch(url))).convert("RGB")
    api = "https://en.wikipedia.org/api/rest_v1/page/summary/" + urllib.parse.quote(article)
    info = json.loads(fetch(api))
    err = "el articulo no tiene imagen"
    for key in ("originalimage", "thumbnail"):
        if info.get(key):
            try:
                return Image.open(io.BytesIO(fetch(info[key]["source"]))).convert("RGB")
            except Exception as e:  # noqa: BLE001
                err = e
    # Algunos artículos solo exponen el póster (no libre) por la API de pageimages
    q = ("https://en.wikipedia.org/w/api.php?action=query&format=json&prop=pageimages"
         "&piprop=original|thumbnail&pithumbsize=400&pilicense=any&redirects=1&titles=" + urllib.parse.quote(article))
    for page in json.loads(fetch(q)).get("query", {}).get("pages", {}).values():
        for key in ("original", "thumbnail"):
            if page.get(key):
                try:
                    return Image.open(io.BytesIO(fetch(page[key]["source"]))).convert("RGB")
                except Exception as e:  # noqa: BLE001
                    err = e
    raise RuntimeError(f"sin imagen: {err}")

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLS)
OUT = os.path.join(ROOT, "sd", "letterdeck")
POSTERS = os.path.join(OUT, "posters")
CACHE = os.path.join(TOOLS, ".poster_cache")   # originales de Wikipedia (no van a la tarjeta)
YEAR_NOW = 2026

SEASON = {"A": 0, "H": 1, "X": 2, "O": 3, "N": 4, "T": 5, "U": 6}
TAGS = {
    0: ("CLASICO", "CLASSIC"),
    1: ("HALLOWEEN PICK", "HALLOWEEN PICK"),
    2: ("CINE NAVIDENO", "CHRISTMAS PICK"),
    3: ("TEMPORADA OSCAR", "OSCAR SEASON"),
    5: ("TOP LETTERBOXD", "TOP LETTERBOXD"),
    6: ("CINE DE AUTOR", "AUTEUR CINEMA"),
}


def ascii_text(s):
    """Quita tildes y signos que las fuentes de la CYD no tienen."""
    s = s.replace("¿", "").replace("¡", "").replace("…", "...")
    s = s.replace("“", '"').replace("”", '"').replace("‘", "'").replace("’", "'")
    s = s.replace("–", "-").replace("—", "-").replace("·", "-")
    s = unicodedata.normalize("NFKD", s)
    s = "".join(c for c in s if not unicodedata.combining(c))
    if any(ord(c) > 126 or c in "\t\n\r" for c in s):
        raise ValueError(f"caracter no admitido en: {s!r}")
    return s.strip()


def load_movies():
    """Todas las tandas, intercaladas (una de cada archivo por turno)."""
    groups = []
    for path in sorted(glob.glob(os.path.join(TOOLS, "sd_movies_*.py"))):
        spec = importlib.util.spec_from_file_location(os.path.basename(path)[:-3], path)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        for m in mod.MOVIES:
            if len(m) != 15:
                raise SystemExit(f"{path}: {m[0]} tiene {len(m)} campos (deben ser 15)")
        groups.append(list(mod.MOVIES))
    movies = []
    while any(groups):
        for g in groups:
            if g:
                movies.append(g.pop(0))
    return movies


def embedded_titles():
    src = open(os.path.join(ROOT, "src", "movies_db.h"), encoding="utf-8").read()
    return {t.lower() for t in re.findall(r'^\s*"([^"]+)", (?:19|20)\d\d, "', src, re.M)}


def main():
    os.makedirs(POSTERS, exist_ok=True)
    taken = embedded_titles()
    seen, rows, missing = set(), [], []
    for (slug, wiki, title, year, director, g_es, g_en, rating, season,
         q_es, q_en, c_es, c_en, s_es, s_en) in load_movies():
        if title.lower() in taken or slug in seen:
            print(f"[SALTO] {title}: ya está en el catálogo")
            continue
        seen.add(slug)
        th = SEASON[season]
        if th == 4:
            tag_es, tag_en = f"ANIVERSARIO ({YEAR_NOW - year} ANOS)", f"ANNIVERSARY ({YEAR_NOW - year} YRS)"
        else:
            tag_es, tag_en = TAGS[th]
        poster = os.path.join(POSTERS, slug + ".jpg")
        if not os.path.exists(poster):
            try:
                orig = os.path.join(CACHE, slug + ".jpg")
                if os.path.exists(orig):
                    src = Image.open(orig).convert("RGB")
                else:
                    src = poster_for(wiki)
                    os.makedirs(CACHE, exist_ok=True)
                    src.save(orig, "JPEG", quality=95)
                    time.sleep(1.5)
                img = fit_2x3(src)
                # Más nitidez que los integrados: enfoque suave tras escalar, calidad 90 y
                # color sin submuestrear (4:4:4). Sigue siendo JPEG baseline para TJpg_Decoder.
                img = img.filter(ImageFilter.UnsharpMask(radius=1.0, percent=60, threshold=2))
                img.save(poster, "JPEG", quality=90, optimize=True, progressive=False, subsampling=0)
                print(f"[OK] {slug}.jpg")
            except Exception as e:  # noqa: BLE001
                print(f"[SIN POSTER] {title} ({wiki}): {e}")
                missing.append(title)
        fields = [title, str(year), director, g_es, g_en, f"{rating:.1f}", str(th), tag_es, tag_en,
                  f'"{q_es}"', f'"{q_en}"', c_es, c_en, s_es, s_en,
                  slug + ".jpg" if os.path.exists(poster) else ""]
        rows.append("\t".join(ascii_text(f) if i != 15 else f for i, f in enumerate(fields)))
    with open(os.path.join(OUT, "catalog.tsv"), "w", encoding="ascii", newline="\n") as f:
        f.write("# Letterdeck - catalogo de la microSD (generado por tools/make_sd_catalog.py)\n")
        f.write("\n".join(rows) + "\n")
    print(f"\n{len(rows)} peliculas -> {OUT}")
    if missing:
        print("Sin poster:", ", ".join(missing))


if __name__ == "__main__":
    main()
