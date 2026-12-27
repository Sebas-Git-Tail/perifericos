# Periféricos

**A free Qt 6 app for Linux to configure the Redragon M908 and M808-KS mice, the lights of Evision keyboards and the Redragon H510-PRO headset, without the Windows software.**

[English](#english) · [Español](#español)

![What each mouse button does](docs/captura-mouse.png)

![DPI levels of the wireless M808-KS](docs/captura-mouse-m808.png)

![Painting the keyboard key by key](docs/captura-teclado.png)

![Headset volume and microphone test](docs/captura-auriculares.png)

*The screenshots use simulated devices.*

## English

### Features
**Mouse (Redragon M908)**
- The 5 on-board profiles, and which one is in use.
- Lights: effect, color, brightness and speed.
- 5 DPI levels (200–12400), polling rate and wheel speed.
- All 20 buttons: clicks, keys with modifiers, media, rapid fire, sniper and macros.
- The 15 macros, with a step editor and key recording.

**Mouse (Redragon M808-KS Storm Pro, wireless)**
- Battery level, through the receiver.
- Lights: effect, color, brightness, speed, and the DPI indicator.
- 5 DPI levels (100–16000) with their colors, and polling rate.
- All 8 buttons: clicks, double and triple click, keys with modifiers, media, DPI. No macros yet.

**Keyboard (Evision, 60 %)**
- Effect, color, brightness, speed and direction.
- One color per key, painted on a drawing of the keyboard, with a live preview that is not saved.

**Headset (Redragon H510-PRO)**
- Shows whether it is on cable, 2.4 GHz receiver or Bluetooth.
- Volume, microphone gain, mute, and which device programs use by default.
- Microphone test: level meter, and record 5 seconds to hear yourself. The recording stays in memory only.
- Sidetone: hear yourself while you talk (through PipeWire, so with a small delay).

**Mice and keyboard**
- Nothing is sent until you press *Aplicar* (Apply). After writing, the device is read back and compared.
- The previous configuration is saved to `~/.local/share/perifericos/respaldos` before the first write of each session.
- Export and import as JSON.

The interface is in Spanish.

### Supported hardware
| Device | USB ID | Status |
|---|---|---|
| Redragon M908 Impact | `04d9:fc4d` | The frames match a capture of the official software, and what mouse_m908 sends for its example configuration, byte for byte. Reading and writing a macro tested on a real mouse; the rest of the writing, only against the captures |
| Redragon M808-KS Storm Pro | `25a7:fa07` (receiver), `25a7:fa08` (cable) | Reading and applying changes tested on a real mouse, though not every setting one by one. Its memory layout is the same as the M711 Pro's, and the frames match captures of the official software for that mouse, byte for byte |
| Evision 60 % keyboard (sold under several brands) | `320f:5000` | Reading tested on a real keyboard. **Writing not yet tested** |
| Redragon H510-PRO headset | `040b:0897` | Volume, gain and microphone test, through the system's sound server. Battery, lights and 7.1 are not available: the headset does not report them over USB and its private HID channel is undocumented |

The app does not remap keyboard keys: another project warns that doing it on this family can damage the keyboard for good.

Other mice with the same Compx receiver (such as the Redragon M913) keep their settings elsewhere in memory. The app detects them and refuses to touch them.

The M908 does not report its wheel speed, so the app shows the last value it applied, and sends it with every change.

### Install (Arch Linux)
```bash
cd packaging && makepkg -si
```
The package includes a udev rule that lets the logged-in user reach only the configuration interface of these devices, not the ones that carry what you type. On the M808-KS that interface also carries the keys sent by the mouse's own buttons.

### Build from source
```bash
sudo pacman -S cmake ninja qt6-base qt6-svg
cmake -S . -B build -G Ninja && cmake --build build
ctest --test-dir build --output-on-failure
./build/escritorio/perifericos --simular     # simulated devices, touches no hardware
```
`perifericos --leer-mouse` and `--leer-teclado` print the configuration as JSON without changing anything.

### Credits
The protocols were worked out by others:
- [mouse_m908](https://github.com/dokutan/mouse_m908): the M908 protocol and the data used in the tests (GPL-3.0).
- [open-m711pro](https://github.com/mateusands/open-m711pro): the memory map and the captures used for the M808-KS (GPL-3.0).
- [m913-ctl](https://github.com/Qehbr/m913-ctl) (GPL-3.0) and [m913ctl](https://github.com/valentin-baron/m913ctl) (MIT): the Compx protocol, the DPI table and the key events.
- [OpenRGB](https://gitlab.com/CalcProgrammer1/OpenRGB) and [rgb_keyboard](https://github.com/dokutan/rgb_keyboard): the Evision keyboard protocol.

Not affiliated with Redragon or Evision. License: [GPL-3.0](LICENSE).

## Español

### Qué hace
**Mouse (Redragon M908)**
- Los 5 perfiles que guarda el mouse, y cuál está en uso.
- Luces: efecto, color, brillo y velocidad.
- 5 niveles de DPI (200 a 12400), frecuencia de respuesta y velocidad de la rueda.
- Los 20 botones: clics, teclas con modificadores, multimedia, disparo, francotirador y macros.
- Las 15 macros, con editor de pasos y grabación de teclas.

**Mouse (Redragon M808-KS Storm Pro, inalámbrico)**
- Batería, por el receptor.
- Luces: efecto, color, brillo, velocidad y el indicador de DPI.
- 5 niveles de DPI (100 a 16000) con su color, y frecuencia de respuesta.
- Los 8 botones: clics, doble y triple clic, teclas con modificadores, multimedia y DPI. Todavía sin macros.

**Teclado (Evision, 60 %)**
- Efecto, color, brillo, velocidad y dirección.
- Un color por tecla, pintando sobre el teclado dibujado, con vista previa en el teclado sin grabar.

**Auriculares (Redragon H510-PRO)**
- Muestra si están por cable, por el receptor de 2,4 GHz o por Bluetooth.
- Volumen, ganancia del micrófono, silencio y qué dispositivo usan los programas.
- Prueba del micrófono: medidor de nivel, y grabar 5 segundos para escucharte. La grabación queda solo en la memoria.
- Escucharte mientras hablás (con PipeWire, así que con un pequeño retraso).

**Mouses y teclado**
- No se manda nada hasta tocar *Aplicar*. Después de escribir, se vuelve a leer y se compara.
- Antes de la primera escritura de cada sesión se guarda la configuración anterior en `~/.local/share/perifericos/respaldos`.
- Se exporta e importa en JSON.

### Dispositivos
| Dispositivo | USB | Estado |
|---|---|---|
| Redragon M908 Impact | `04d9:fc4d` | Manda lo mismo, byte por byte, que una captura del programa oficial y que mouse_m908 con su configuración de ejemplo. Con un mouse real se probó leer y guardar una macro; el resto de la escritura, solo contra las capturas |
| Redragon M808-KS Storm Pro | `25a7:fa07` (receptor), `25a7:fa08` (cable) | Con un mouse real se probó leer y aplicar cambios, aunque no cada ajuste por separado. Su memoria es igual a la del M711 Pro, y las tramas coinciden byte por byte con capturas del programa oficial para ese mouse |
| Teclado Evision de 60 % (se vende con varias marcas) | `320f:5000` | Lectura probada con un teclado real. **Falta probar la escritura** |
| Auriculares Redragon H510-PRO | `040b:0897` | Volumen, ganancia y prueba del micrófono, con el sonido del sistema. Sin batería, luces ni 7.1: no los informan por USB, y su canal HID propio no está documentado |

No reasigna las teclas del teclado: otro proyecto avisa que hacerlo en esta familia puede dañarlo para siempre.

Otros mouses con el mismo receptor Compx (como el Redragon M913) guardan los ajustes en otro lugar. La app los reconoce y no los toca.

El M908 no informa la velocidad de la rueda: la app muestra la última que aplicó y la manda con cada cambio.

### Instalar (Arch Linux)
```bash
cd packaging && makepkg -si
```
El paquete trae una regla de udev que le da a quien tiene la sesión abierta acceso solo a la interfaz de configuración de estos dispositivos, no a las que llevan lo que se escribe. En el M808-KS por esa interfaz pasan también las teclas que mandan los botones del propio mouse.

### Créditos
Los protocolos los descifraron otros: [mouse_m908](https://github.com/dokutan/mouse_m908) (el del M908 y los datos de sus pruebas, GPL-3.0), [open-m711pro](https://github.com/mateusands/open-m711pro) (la memoria y las capturas que se usan para el M808-KS, GPL-3.0), [m913-ctl](https://github.com/Qehbr/m913-ctl) (GPL-3.0) y [m913ctl](https://github.com/valentin-baron/m913ctl) (MIT) (el protocolo de Compx, la tabla de DPI y las teclas), [OpenRGB](https://gitlab.com/CalcProgrammer1/OpenRGB) y [rgb_keyboard](https://github.com/dokutan/rgb_keyboard) (el del teclado).

Sin relación con Redragon ni Evision. Licencia: [GPL-3.0](LICENSE).
