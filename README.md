# HB Plugins (by AsthomHB)

Tres efectos VST3 (macOS 10.15+ y Windows), hechos con JUCE 8 a partir de los efectos de texturr.

- **HB Vintage Chorus:** estilo Juno-60; botones I, II o los dos.
- **Niceverb:** reverb Room/Plate/Hall con damping y filtros.
- **HB Delay:** limpio, cinta o analogico, al tempo y ping-pong.

## Fuente del logo

Copiar el archivo de Early Quake como `fonts/logo.ttf` y volver a compilar. Sin el, se usa una
fuente provisional. La version DEMO suele permitir solo uso personal: revisar su licencia antes
de repartir o vender los plugins.

## Compilar

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
