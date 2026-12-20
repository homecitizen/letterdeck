"""
sd_upload.py — Sube la carpeta sd/ a la microSD de la CYD por el cable USB,
sin sacar la tarjeta (comando serie "U" del firmware, con CRC32 por archivo).

    py tools/sd_upload.py COM6               -> sube sd/letterdeck/ entera y relee el catálogo
    py tools/sd_upload.py COM6 --solo-catalogo

A 115200 baudios va a unos 10 KB/s (un póster tarda ~0,5 s). El puerto se abre
con DTR/RTS a 0 para no reiniciar la placa.
"""
import argparse
import os
import time
import zlib

import serial

HERE = os.path.dirname(os.path.abspath(__file__))
SD_ROOT = os.path.join(os.path.dirname(HERE), "sd")


def wait_for(port, prefixes, timeout=15):
    t = time.time()
    while time.time() - t < timeout:
        line = port.readline().decode("latin1").strip()
        if not line:
            continue
        for p in prefixes:
            if line.startswith(p):
                return line
    raise TimeoutError(f"sin respuesta ({'/'.join(prefixes)})")


def upload(port, local, remote):
    data = open(local, "rb").read()
    port.reset_input_buffer()
    port.write(f"U{remote}\t{len(data)}\n".encode())
    r = wait_for(port, ["READY", "ERR"])
    if r.startswith("ERR"):
        raise RuntimeError(f"{remote}: {r}")
    for i in range(0, len(data), 1024):
        port.write(data[i:i + 1024])
        r = wait_for(port, ["K", "ERR"], timeout=10)
        if r.startswith("ERR"):
            raise RuntimeError(f"{remote}: {r}")
    r = wait_for(port, ["DONE", "ERR"])
    want = f"DONE {len(data)} {zlib.crc32(data) & 0xFFFFFFFF:08X}"
    if r != want:
        raise RuntimeError(f"{remote}: {r} (esperaba {want})")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("puerto")
    ap.add_argument("--solo-catalogo", action="store_true")
    a = ap.parse_args()

    files = []
    for base, _, names in os.walk(os.path.join(SD_ROOT, "letterdeck")):
        for n in sorted(names):
            local = os.path.join(base, n)
            remote = "/" + os.path.relpath(local, SD_ROOT).replace(os.sep, "/")
            if a.solo_catalogo and not remote.endswith("catalog.tsv"):
                continue
            files.append((local, remote))
    # El catálogo al final: así nunca apunta a pósters que aún no están
    files.sort(key=lambda f: f[1].endswith("catalog.tsv"))

    s = serial.Serial()
    s.port, s.baudrate, s.timeout = a.puerto, 115200, 0.5
    s.dtr = False
    s.rts = False
    s.open()
    time.sleep(0.3)
    t0, total = time.time(), 0
    for i, (local, remote) in enumerate(files, 1):
        for intento in range(3):
            try:
                upload(s, local, remote)
                break
            except (RuntimeError, TimeoutError) as e:
                print(f"  reintento {intento + 1}: {e}")
                time.sleep(1)
        else:
            raise SystemExit(f"No se pudo subir {remote}")
        total += os.path.getsize(local)
        print(f"[{i}/{len(files)}] {remote}")
    s.reset_input_buffer()
    s.write(b"R")                       # releer el catálogo
    print(wait_for(s, ["[SD] "], timeout=20))
    s.close()
    print(f"{len(files)} archivos, {total // 1024} KB en {time.time() - t0:.0f} s")


if __name__ == "__main__":
    main()
