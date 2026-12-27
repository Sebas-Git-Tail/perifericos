# Periféricos

App libre en Qt 6 Widgets para configurar el mouse Redragon M908 (`04d9:fc4d`) y las luces del teclado Evision de
60 % (`320f:5000`), por hidraw, y los auriculares H510-PRO (`040b:0897`), por el sonido del sistema.
- `nucleo/`: protocolos, respaldos y dispositivos simulados. No usa Widgets.
- `escritorio/`: la ventana. La entrada y salida va en otro hilo (`servicios.*`).

## Compilar y probar
```bash
cmake -S . -B build -G Ninja && cmake --build build
ctest --test-dir build --output-on-failure
build/escritorio/perifericos --simular
```

## Reglas
- **Los dispositivos reales no se escriben para probar**, salvo que Sebastián lo pida, y con la copia de su
  configuración ya guardada (`--leer-mouse`, `--leer-teclado`). Para todo lo demás, `--simular`.
- **No reasignar las teclas del teclado.** El manual de rgb_keyboard avisa que puede dañarlo para siempre.
- Las tramas del mouse se comparan byte por byte con la captura del programa oficial (`tests/datos/m908-fabrica.txt`) y
  con lo que manda mouse_m908 para su configuración de ejemplo (`m908-ejemplo*.txt`). Si esas pruebas fallan, está mal
  el código, no los datos.
- Las pruebas usan su propia carpeta temporal (`XDG_DATA_HOME`): corren a la vez y no tienen que tocar las copias reales.
- `comun/` (comun-qt) viene por `git subtree`: **no se edita acá**. Se cambia en `../comun-qt`.
- El `.qrc` de la app no se puede llamar `iconos.qrc`: choca con el de `comun/` y desaparecen los iconos comunes.
- La versión está en `CMakeLists.txt` y en `packaging/PKGBUILD`, y tienen que coincidir.

## Auriculares H510-PRO
- `escritorio/audio.*` usa `pactl`, `parec`, `pacat` y `pw-loopback` como procesos hijos. Van con `LC_ALL=C.UTF-8`: con
  `C`, `parec` no acepta «Periféricos» y se cierra.
- El canal HID propio (página 0xF100, reporte 1; tamaños distintos por cable y por el receptor) no está documentado.
  **No mandarle bytes a ciegas.** Se escuchó el 27/12: solo llegan volumen y pausa (reporte 2). El botón del micrófono, el
  7.1 y prenderlos o apagarlos no avisan nada, y la batería tampoco.
- **No probar con el sonido real de Sebastián**: `--simular`, o un PipeWire aparte con `XDG_RUNTIME_DIR` propio, sin
  `/dev/snd` y con salidas `module-null-sink`.

## Lo que se vio en el mouse real
- Al leer contesta `[reporte] 08 [dirección] [largo] 00 fa fa [datos]`, con la dirección redondeada a par y `0x6000`
  sumado; los datos son los de la dirección pedida. mouse_m908 no mira ese encabezado. `MouseSimulado` contesta igual.
- Leerlo entero tarda unos 2 segundos.

## Lo que no se sabe del hardware
- La espera de las macros va en unidades de 10 ms según los ejemplos de mouse_m908 (`MS_ESPERA`); no se midió. La del
  disparo no está documentada: no decir milisegundos ahí.
- La velocidad de la rueda no se puede leer. Al aplicar se manda la última guardada en los ajustes de la app.
- La velocidad de la luz del mouse está en el byte 12 del bloque; mouse_m908 lee el 13.
- El teclado corta el modo directo (vista previa) si pasan unos 200 ms sin datos. Otro programa que use ese modo a la
  vez, como el servicio `teclado-video`, se pisa con la vista previa.

## Publicación
Sin remoto y sin publicar. Commits en español. Publicar, solo con el OK de Sebastián.
