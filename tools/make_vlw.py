"""
make_vlw.py — Convierte una fuente TrueType en una fuente suave (.vlw, antialias)
para TFT_eSPI y la escribe como array C en Flash (tft.loadFont(ARRAY)).

Uso:
  py tools/make_vlw.py <fuente.ttf> <tam_px> <NOMBRE_ARRAY> <salida.h> [--chars "..."]

El formato .vlw (Processing) es: cabecera de 6 int32 big-endian, 7 int32 por glifo
(unicode, alto, ancho, avance, dY, dX, 0) y despues los mapas alfa de 8 bits.
Por defecto incluye ASCII imprimible (32..126).
"""
import argparse
import struct
from PIL import Image, ImageDraw, ImageFont


def build_vlw(ttf, size, chars):
    font = ImageFont.truetype(ttf, size)
    ascent, descent = font.getmetrics()
    glyphs = []
    pad = size
    for ch in chars:
        adv = int(round(font.getlength(ch)))
        img = Image.new("L", (size * 3 + pad * 2, size * 3 + pad * 2), 0)
        d = ImageDraw.Draw(img)
        base = pad + ascent
        d.text((pad, base), ch, font=font, fill=255, anchor="ls")
        bb = img.getbbox()
        if bb is None:                      # espacio u otro glifo vacio
            glyphs.append((ord(ch), 0, 0, adv, 0, 0, b""))
            continue
        x0, y0, x1, y1 = bb
        crop = img.crop(bb)
        w, h = crop.size
        glyphs.append((ord(ch), h, w, adv, base - y0, x0 - pad, crop.tobytes()))

    out = bytearray()
    # Mismo tamano de "punto" que de pixel: TFT_eSPI solo usa ascent/descent.
    out += struct.pack(">6i", len(glyphs), 11, size, 0, ascent, descent)
    for (u, h, w, adv, dy, dx, _) in glyphs:
        out += struct.pack(">7i", u, h, w, adv, dy, dx, 0)
    for g in glyphs:
        out += g[6]
    name = b"CYD"
    out += bytes([len(name)]) + name + b"\x00"
    out += bytes([len(name)]) + name + b"\x00"
    out += b"\x01"                          # antialias
    return bytes(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("ttf")
    ap.add_argument("size", type=int)
    ap.add_argument("name")
    ap.add_argument("out")
    ap.add_argument("--chars", default="".join(chr(c) for c in range(32, 127)))
    a = ap.parse_args()
    data = build_vlw(a.ttf, a.size, a.chars)
    lines = [f"// Generado con tools/make_vlw.py ({a.ttf.split('/')[-1].split(chr(92))[-1]}, {a.size} px, {len(data)} bytes)",
             "#pragma once", "#include <Arduino.h>",
             f"const uint8_t {a.name}[] PROGMEM = {{"]
    for i in range(0, len(data), 24):
        lines.append("  " + ",".join(f"0x{b:02X}" for b in data[i:i + 24]) + ",")
    lines.append("};")
    with open(a.out, "w", encoding="ascii", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print(f"{a.out}: {len(data)} bytes")


if __name__ == "__main__":
    main()
