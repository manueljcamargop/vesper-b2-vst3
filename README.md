<p align="center">
  <img src="assets/branding/don-key-icon-256.png" alt="Don-Key Plugins Logo" width="140" />
</p>

# Don-Key Organ B-2 — Emulación Open Source del Órgano Hammond B-2 (VST3 / AU / Standalone)

**Don-Key Organ B-2** es un instrumento virtual gratuito y de código abierto (**GPLv3**) para la colección **Don-Key Plugins** (por **Manuel Camargo**), que emula fielmente la consola electromecánica **Hammond B-2 (1949–1954)** con sus botones clásicos y un banco original de muestras en Dominio Público (**CC0-1.0**).

> © 2026 **Manuel Camargo — Don-Key Plugins** · Ver [CREDITS.md](CREDITS.md) y [assets/branding/CREDITS.txt](assets/branding/CREDITS.txt).

---

## Características principales

### Motor de Ruedas Fónicas y Muestras CC0 (`assets/samples/`)
- **91 muestras WAV individuales de 24-bit / 48 kHz** (`tw_01.wav` .. `tw_91.wav`), una por cada rueda fónica del generador Hammond, con las relaciones de engranajes síncronas originales a 60 Hz (`A4 = 440 Hz`, quintas ~2.7 cents bajas y terceras ~14 cents altas).
- **12 muestras de *Key Click*** (`click_01.wav` .. `click_12.wav`) simulando el rebote mecánico de los 9 contactos de paladio sobre las barras colectoras.
- **2 respuestas impulsionales (IR) estéreo de gabinete Leslie 122** (`leslie122_horn_ir.wav`, `leslie122_drum_ir.wav`) para convolución acústica de bocina fenólica y tambor de graves de madera.
- **Foldback auténtico**, *crosstalk* entre ruedas vecinas y compresión resistiva de barras colectoras.

### Controles Clásicos del Hammond B-2 Original
- **38 Drawbars escalonados (0–8)** con códigos de color originales (marrón, blanco, negro) y grabados de pies:
  - **Upper Manual**: Banco `A#` (9 drawbars) + Banco `B` (9 drawbars)
  - **Pedalboard**: 2 drawbars centrales (`16'`, `8'`)
  - **Lower Manual**: Banco `A#` (9 drawbars) + Banco `B` (9 drawbars)
- **24 Teclas de Preset de Color Invertido (`C`–`B`)**: 12 teclas negras/marfil a la izquierda de cada manual (`C` = Cancel, `C#`–`A` = 9 presets clásicos cableados del B-2, `A#` = Banco Drawbars A#, `B` = Banco Drawbars B).
- **Sección Vibrato / Chorus B-2**: Selector rotativo `V1, C1, V2, C2, V3, C3` (línea de retardo LC de 18 etapas a ~6.95 Hz) + **2 tabletas independientes** (`VIBRATO SWELL / UPPER` y `VIBRATO GREAT / LOWER`), la firma histórica del B-2.
- **Interruptores Start / Run** con luz piloto ámbar y desaceleración realista del motor síncrono.
- **Pedal Swell (Expresión)** con curva de sonoridad compensada + **Preamp a válvulas AO-28**, **Leslie 122 (Slow / Stop / Fast)** y **Spring Reverb**.
- **16 Presets de fábrica** curados (Jazz 888, Smoky 50s Trio, Gospel Cathedral, Booker T Soul, Deep Rock Drive, Reggae Bubble, etc.).

---

## Compilación (Linux / Windows / macOS)

### Requisitos previos
- CMake >= 3.22 y compilador C++17 (`g++`, `clang++`, MSVC o Xcode).
- En Ubuntu/Debian:
  ```bash
  sudo apt-get install libasound2-dev libxrandr-dev libxinerama-dev libxcursor-dev libgl1-mesa-dev libxext-dev libfreetype-dev libfontconfig1-dev libx11-dev
  ```

### Compilar VST3, Standalone y Tests
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
```

El plugin compilado queda en:
- **VST3**: `build/VesperB2_artefacts/Release/VST3/Vesper B-2 Organ.vst3`
- **Standalone**: `build/VesperB2_artefacts/Release/Standalone/Vesper B-2 Organ`

Para instalar el VST3 en Linux:
```bash
mkdir -p ~/.vst3
cp -r "build/VesperB2_artefacts/Release/VST3/Vesper B-2 Organ.vst3" ~/.vst3/
```

---

## Regenerar las muestras CC0 (opcional)
```bash
python3 tools/generate_samples.py
```

## Licencia
- Código fuente: **GPL-3.0-or-later** (`LICENSE`)
- Muestras WAV en `assets/samples/`: **CC0 1.0 Universal — Dominio Público** (`assets/samples/LICENSE-SAMPLES.txt`)
