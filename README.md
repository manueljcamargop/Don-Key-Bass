# Don-Key Bass (F-Bass 5 VST3)

**Instrumento VST3 gratuito y open source (AGPLv3) de bajo eléctrico de 5 cuerdas tipo Fender por modelado físico puro**, para macOS (Universal), Windows y Linux — por **Don-Key**.

## Características principales

- **Modelado físico puro de 5 cuerdas (B0 – E1 – A1 – D2 – G2, 24 trastes, B0–G4):**
  - 5 guías de onda digitales independientes con afinación exacta (filtro paso-todo Thiran) y rigidez/inarmonicidad real según calibre de cuerda (`.130` a `.045`).
  - Selector de longitud de escala **34" Classic Fender** / **35" Extended** (mayor tensión y definición en la 5ª cuerda B0).
  - Asignación ergonómica automática de trastes y cuerdas + soporte completo de sustain (CC64) y pitch bend (±2 semitonos).
- **Dedo (Finger) y Púa (Pick) con posición móvil continua:**
  - Arrastra el cursor de **Finger / Pick** directamente sobre las cuerdas del bajo (o en la pista `FINGER / PICK POS`) de **35 mm** (junto al puente, ataque nasal y definido) hasta **260 mm** (sobre el diapasón, grave redondo y cálido).
  - Control de dureza de ataque (`ATTACK`), trasteo metálico dinámico (`BUZZ`), `PALM MUTE`, `ROUNDWOUNDS ↔ FLATWOUNDS`, sensibilidad de velocidad (`VELOCITY`) y ruido natural de liberación (`NOISE`).
- **2 Pickups tipo Fender móviles en tiempo real:**
  - Arrastra tanto la pastilla **Neck (PU1)** como la **Bridge (PU2)** libremente entre **35 mm y 235 mm** desde el puente, directamente sobre el cuerpo del bajo o en `PICKUP POS`.
  - Selector independiente de tipo de pastilla por posición:
    - **J Single-Coil** (Fender Jazz Bass Alnico V)
    - **P Split-Coil** (Fender Precision con desfase real de bobinas B-E-A / D-G)
    - **Humbucker** (doble bobina en serie)
  - Volumen independiente por pastilla y selector de fase (`Phase`).
- **Electrónica Fender, Amplificación y FX:**
  - Circuito de tono pasivo Fender (`TONE`, 250 kΩ + 0.047 µF), `GAIN`, EQ de 3 bandas (`BASS`, `MID`, `TREBLE`) con modo **Active Preamp 18V**, compresor óptico (`COMP`), saturación valvular (`DRIVE`), gabinetes (`Direct DI`, `Fender 4x10`, `Vintage 1x15`), **Stereo Bass Chorus** (crossover 120 Hz), **Studio Room Reverb** (HPF 145 Hz), `PAN` y `VOLUME`.
- **12 Presets completos por género musical:**
  - *Jazz (Walking)*, *Pop (Modern Studio)*, *Rock (Driving Pick P+J)*, *Funk (Jazz Mid-Scoop)*, *Motown / Soul (P-Flat)*, *Metal (5-String Low-B Pick)*, *Reggae / Dub*, *Latin / Salsa (Tumbao)*, *R&B / Neo-Soul*, *Blues (Shuffle)*, *Fusion / Jaco (Bridge Growl)* y *Studio Clean DI*.
- **12 Patrones MIDI por género integrados y exportables (`.mid`):**
  - Reproductor integrado con `PLAY / STOP`, selector de tonalidad (`Key`), `BPM`, sincronización con el DAW (`SYNC`) y botón **`EXP .MID`** para exportar cualquier patrón como archivo MIDI estándar.
  - Los 12 archivos `.mid` listos para arrastrar a tu DAW también se incluyen en [`Resources/MIDI/`](Resources/MIDI/).

## Compilación

```bash
git clone --recursive <URL_DEL_REPO>
cd Don-Key-Bass
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Artefacto generado:
- `build/DonKeyBass_artefacts/Release/VST3/Don-Key Bass.vst3`

Pruebas unitarias (afinación, física de posición de dedo y pickups, presets y patrones MIDI):
```bash
./build/DonKeyBassTests_artefacts/Release/DonKeyBassTests
```

## Licencia

Distribuido bajo licencia **GNU Affero General Public License v3.0 (AGPLv3)**. Ver [`LICENSE`](LICENSE).
