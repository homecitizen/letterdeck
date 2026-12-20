# 🎬 Letterdeck — Recomendador de Cine Estilo Letterboxd
## ESP32-2432S028 (CYD 2.8" ST7789 320×240 + Touch XPT2046)

Dispositivo de sobremesa autónomo que muestra recomendaciones de películas, pósters oficiales de alta calidad, fichas técnicas y citas célebres con la estética oscura y minimalista de **Letterboxd**.

> **Pósters**: no se incluyen en el repositorio porque tienen derechos de autor. Se descargan y preparan en tu PC
> con dos scripts antes de grabar (ver [Pósters](#pósters)). Sin ellos compila igual y muestra un marcador con el título.

---

## ✨ Características principales

1. **Totalmente Autónomo (Plug & Play)**:
   - Funciona sin necesidad de ordenador ni scripts secundarios. Solo requiere alimentación USB (cargador de móvil o batería externa).
   - Se conecta por Wi-Fi para sincronizar la fecha mediante NTP y ajustar automáticamente las temáticas del calendario.

2. **Calendario Dinámico los 365 Días del Año**:
   - 📅 **Película del Día**: Cada día a medianoche se calcula matemáticamente una película destacada del día con insignia dedicada y la fecha en pantalla (ej: `31 OCT`, `01 NOV`).
   - 🎃 **Especial Halloween / Terror** *(15 Oct – 4 Nov)*: *The Shining, Halloween, Scream, Psycho, Alien, The Thing, The Silence of the Lambs, Hereditary...*
   - 🎄 **Especial Navidad / Invierno** *(1 Dic – 6 Ene)*: *Die Hard, Home Alone, The Nightmare Before Christmas, It's a Wonderful Life...*
   - 🏆 **Temporada de Premios Oscar** *(15 Ene – 15 Mar)*: *Parasite, The Godfather, Whiplash, The Silence of the Lambs...*
   - ⭐ **Grandes Hitos y Top Letterboxd** *(Resto del año)*: *Pulp Fiction, The Matrix, Interstellar, Blade Runner 2049, Fight Club...*

3. **Curiosidades y Anécdotas de Rodaje**:
   - Cada película incluye datos reales de producción, secretos de set y anécdotas de rodaje (por ejemplo, las hachas reales de Kubrick en *The Shining*, la máscara del Capitán Kirk de 2$ en *Halloween*, las llamadas reales del doblador en *Scream* o el chocolate usado en la ducha de *Psycho*).

4. **Soporte Bilingüe Español / Inglés (`ES` / `EN`)**:
   - Píldora táctil interactiva `[ES]` / `[EN]` en pantalla y selector en el portal cautivo Wi-Fi.
   - En inglés muestra las citas originales de Hollywood (*"Here's Johnny!"*, *"I'm gonna make him an offer he can't refuse"*), curiosidades en inglés y sinopsis adaptadas.
   - Guardado permanente en memoria interna NVRAM.

5. **Pósters integrados en la Flash**:
   - Pósters de 108×162 px (generados en tu PC, ver [Pósters](#pósters)) dibujados con `TJpg_Decoder` en menos de 18 ms.

6. **Navegación Táctil**:
   - **Tocar la mitad izquierda (póster / botón inferior)**: Alterna cíclicamente entre **Cita Célebre** ➔ **Curiosidad de Rodaje** ➔ **Sinopsis**.
   - **Tocar la mitad derecha**: Pasa inmediatamente a la siguiente recomendación.
   - **Tocar la píldora de idioma o la fecha superior**: Alterna instantáneamente entre `[ES]` y `[EN]`.

---

## 🆕 Novedades v2

- **10 diseños de pantalla, todos oscuros**: 0 Clásico (el original, sin cambios), 1 Marquesina, 2 Minimal,
  3 Neón retro, 4 Entrada de cine, 5 Calendario, 6 Ambiente (fondo con el color del póster), 7 Panorámico,
  8 Ficha técnica y 9 Panorámico+Ficha. Se eligen en
  **Ajustes** (mantén pulsada la pantalla 1 s) o en la web, y se guardan en la memoria (NVS `theme`).
- **Ajustes táctiles**: tema, idioma, brillo, modo noche, hora en la esquina y calibración táctil de 4 cruces.
  Muestran también la IP, `http://letterdeck.local` y la clave OTA/portal.
- **40 películas integradas** (antes 20); `tools/make_posters.py` genera sus pósters (calidad 85 sin
  submuestreo de color: el doble de nítidos que los primeros).
- **Notas reales**: la nota de cada película es su media en Letterboxd (consultada en diciembre de 2026).
- **No solo películas de temporada**: en Halloween, Navidad y los Óscar se alterna una de la temporada con una de
  «cine» (autor, clásicos, top), cada grupo con su propio orden para no repetir.
- **Hora tardía**: si la hora llega después de arrancar, recalcula la temporada y redibuja.
- **Brillo por PWM y modo noche** (23:00–08:00 al 12 %; un toque lo sube 30 s). Se ajusta en `config.h`.
- **Red de casa**: `http://letterdeck.local` (mDNS) con las mismas protecciones Host/Origin que con la IP.
  Desde ahí se puede cambiar el tema, el brillo, el modo noche, la hora, los segundos entre pases y pasar de película.
- **OTA por Wi-Fi**: `$env:CYD_OTA_PASS="<clave del portal>"; pio run -e ota -t upload`.
- **Barra de progreso** fina hasta el siguiente pase (temas 1–6).
- **Temas 7 Panorámico, 8 Ficha técnica y 9 Panorámico+Ficha** (el 9 alterna los dos con cada película, nunca
  con la misma en pantalla, y es el puesto). Al cambiar de película hay un **fundido a negro**; el paso a sinopsis
  solo repinta ese texto.
  Cita y curiosidad a la vez (tocar el póster cambia a sinopsis), letra **Lato suavizada** (`src/fonts/`,
  `tools/make_vlw.py`), color de acento sacado del **póster** de cada película y sin barra de progreso.
  Las capturas de todos los temas se sacan de la pantalla real con `py tools/capture_screens.py COM5`.
- **Catálogo en la microSD: 160 películas más** (Navidad, Halloween, Óscar, clásicos del top de Letterboxd y
  **cine de autor**: Lynch, Béla Tarr, Coppola, Tarkovsky, Bergman, Kurosawa, Fellini, Varda, Erice...), con
  cita, curiosidad y sinopsis en ES/EN y póster a calidad 90 sin submuestreo de color (más nítido que los integrados).
  Están en `sd/letterdeck/` (`catalog.tsv` + `posters/`, que se genera en local): se copian a la raíz de la tarjeta o se suben por USB sin
  sacarla con `py tools/sd_upload.py COM6` (CRC32 por archivo). Se regeneran con `py tools/make_sd_catalog.py`
  a partir de `tools/sd_movies_*.py`. Sin tarjeta, la CYD usa solo las 40 integradas. La tarjeta comparte bus con el
  táctil: se monta, se lee una película (línea + póster, ~1 s) y se desmonta.
- **Comandos serie (115200)**: `t0`..`t9` tema, `n`/`p` película, `v` vista, `l` idioma, `c` calibrar, `d` comprobar la microSD,
  `R` releer el catálogo de la microSD, `U` subir un archivo a la microSD (lo usa `sd_upload.py`),
  `s` captura de pantalla → `py tools/capture_screens.py COM5`.

---

## 🛠️ Estructura del proyecto

```
letterdeck/
├── platformio.ini              ← Configuración optimizada con driver ST7789 y librerías
├── src/
│   ├── main.cpp                ← Bucle principal, Wi-Fi, portal web y eventos táctiles
│   ├── config.h                ← Credenciales Wi-Fi, rotación, intervalo de cambio
│   ├── movies_db.h             ← Base de datos integrada con películas, citas y sinopsis
│   ├── ui_cinema.h             ← Motor de renderizado estilo Letterboxd
│   ├── poster_fetcher.h        ← Descarga HTTP(S) y decodificador JPEG
│   ├── movie_catalog.h         ← Catálogo: películas integradas + las de la microSD
│   ├── ui_themes.h             ← Los 10 diseños de pantalla
│   ├── settings_ui.h           ← Pantalla de ajustes táctil
│   ├── posters_none.h          ← Sustituto si aún no has generado los pósters
│   └── touch_controller.h      ← Controlador táctil XPT2046 (bus HSPI)
├── data/
│   └── feed.json               ← Ejemplo de feed (el firmware aún no lo descarga)
├── sd/letterdeck/              ← Contenido de la microSD (catalog.tsv; posters/ se genera)
└── tools/
    ├── make_posters.py         ← Descarga y prepara los pósters integrados
    ├── make_sd_catalog.py      ← Genera sd/ a partir de tools/sd_movies_*.py
    ├── sd_upload.py            ← Sube sd/ a la tarjeta por USB
    ├── preview_card.py         ← Generador de vista previa en PC con Pillow
    ├── capture_screens.py      ← Capturas reales de la pantalla por USB
    └── sync_letterboxd.py      ← Importador de listas CSV de Letterboxd a JSON
```

---

## 🚀 Cómo grabarlo en tu CYD (ESP32-2432S028)

## Pósters

Los pósters son propiedad de sus estudios, así que el repositorio no los incluye. Se generan en tu PC a partir de la
imagen principal de cada artículo de la Wikipedia en inglés (necesitas Python con Pillow: `pip install pillow`):

```powershell
py tools/make_posters.py
```
```powershell
py tools/make_sd_catalog.py
```

El primero crea los 40 pósters integrados (`src/embedded_posters*.h`) y el segundo los 160 de la microSD
(`sd/letterdeck/posters/`). Tardan unos minutos la primera vez y guardan una caché en `tools/.poster_cache/`.
Todo eso está en `.gitignore`. Si compilas sin generarlos, funciona igual y en lugar del póster sale un marcador.

---

### Opción A: Con PlatformIO (Recomendada)
1. Conecta la CYD por cable USB al ordenador.
2. Genera los pósters (ver [Pósters](#pósters)) y abre la carpeta `letterdeck` en VS Code con PlatformIO.
3. (Opcional) Abre `src/config.h` y pon el nombre de tu Wi-Fi en `WIFI_SSID` y la clave en `WIFI_PASS`.
4. Haz clic en **Upload** (icono de la flecha en la barra inferior) o ejecuta:
```powershell
pio run -t upload --upload-port COM3
```

### Configurar el Wi-Fi sin tocar el código
1. Si no hay red guardada (o la guardada no conecta), la pantalla muestra la red **`Letterdeck-Setup`** y su **clave** (aleatoria, distinta en cada placa).
2. Conéctate con el móvil y abre `http://192.168.4.1`. Elige tu red e idioma y pulsa *Guardar*.
3. Para cambiar de red más adelante, mantén pulsado **BOOT 3 segundos** y vuelve a salir la pantalla del portal.

Si la red guardada falla (por ejemplo, el router está apagado), el portal se abre pero la placa sigue reintentando cada 30 s y lo cierra sola al conectar. Desde la red de casa (`http://<IP de la placa>` o `http://letterdeck.local`) se cambian los ajustes de pantalla, pero no la red Wi-Fi.

---

### Opción B: Con Arduino IDE
Configura tu Arduino IDE con los siguientes ajustes:
- **Placa**: `ESP32 Dev Module`
- **Partición**: `Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)`
- **Librerías a instalar**:
  1. `TFT_eSPI` (configurar pines en `User_Setup.h` con los mismos valores que los `build_flags` de `platformio.ini`).
  2. `TJpg_Decoder` (de Bodmer).
  3. `ArduinoJson` (de Benoît Blanchon).
  4. `XPT2046_Touchscreen` (de Paul Stoffregen).
