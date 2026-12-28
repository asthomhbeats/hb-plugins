# HB Plugins (by AsthomHB)

Tres efectos VST3 (macOS 10.15+ y Windows), hechos con JUCE 8 a partir de los efectos de texturr.

- **HB Vintage Chorus:** estilo Juno-60; botones I, II o los dos.
- **Niceverb:** reverb Room/Plate/Hall con damping y filtros.
- **HB Delay:** limpio, cinta o analogico, al tempo y ping-pong.

## Fuente del logo

Shrikhand, de Jonny Pinhorn (SIL Open Font License 1.1, texto en `fonts/OFL.txt`).

## Compilar

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
