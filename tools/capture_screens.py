"""
capture_screens.py — Capturas REALES de la pantalla de la CYD por el puerto serie.

El firmware (v2) responde al comando serie "s" volcando la pantalla (RLE en hex,
leída con readRect). Este script cambia de tema, pide la captura y la guarda en PNG.

    py tools/capture_screens.py COM5                 -> tools/preview_theme_0..9.png
    py tools/capture_screens.py COM5 --temas 2 5     -> solo esos temas
    py tools/capture_screens.py COM5 --antes nv      -> manda "n" y "v" antes de capturar

Cada captura tarda ~15 s (115200 baudios). El puerto se abre con DTR/RTS a 0
para no reiniciar la placa.
"""
import argparse
import os
import time

import serial
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 320, 240


def grab(port):
    port.reset_input_buffer()
    port.write(b"s")
    buf, t = b"", time.time()
    while b"END" not in buf and time.time() - t < 90:
        buf += port.read(65536)
    txt = buf.decode("latin1")
    lines = [l for l in txt[txt.index("SCREENSHOT"):].splitlines() if l.startswith("L")]
    img = Image.new("RGB", (W, H))
    px = img.load()
    for y, line in enumerate(lines[:H]):
        data, x = line[1:].strip(), 0
        for k in range(0, len(data) - 5, 6):
            c = int(data[k:k + 4], 16)
            c = ((c >> 8) | (c << 8)) & 0xFFFF        # readRect devuelve los bytes invertidos
            n = int(data[k + 4:k + 6], 16)
            rgb = ((c >> 11) << 3, ((c >> 5) & 63) << 2, (c & 31) << 3)
            for _ in range(n):
                if x < W:
                    px[x, y] = rgb
                    x += 1
    return img


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("puerto")
    ap.add_argument("--temas", nargs="*", type=int, default=list(range(10)))
    ap.add_argument("--antes", default="", help="comandos serie a enviar antes (n, p, v, l)")
    ap.add_argument("--escala", type=int, default=2)
    a = ap.parse_args()

    s = serial.Serial()
    s.port, s.baudrate, s.timeout = a.puerto, 115200, 0.3
    s.dtr = False
    s.rts = False
    s.open()
    for c in a.antes:
        s.write(c.encode())
        time.sleep(1.2)
    for t in a.temas:
        s.write(f"t{t}".encode())
        time.sleep(1.5)
        img = grab(s)
        out = os.path.join(HERE, f"preview_theme_{t}.png")
        img.resize((W * a.escala, H * a.escala), Image.Resampling.NEAREST).save(out)
        print("guardada", out)
    s.close()


if __name__ == "__main__":
    main()
