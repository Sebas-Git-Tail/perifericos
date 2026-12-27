# Periféricos

**A free Qt 6 app for Linux to configure the Redragon M908 mouse and the lights of Evision keyboards, without the Windows software.**

[English](#english) · [Español](#español)

![What each mouse button does](docs/captura-mouse.png)

![Painting the keyboard key by key](docs/captura-teclado.png)

*The screenshots use simulated devices.*

## English

### Features
**Mouse (Redragon M908)**
- The 5 on-board profiles, and which one is in use.
- Lights: effect, color, brightness and speed.
- 5 DPI levels (200–12400), polling rate and wheel speed.
- All 20 buttons: clicks, keys with modifiers, media, rapid fire, sniper and macros.
- The 15 macros, with a step editor and key recording.

**Keyboard (Evision, 60 %)**
- Effect, color, brightness, speed and direction.
- One color per key, painted on a drawing of the keyboard, with a live preview that is not saved.

**Both**
- Nothing is sent until you press *Aplicar* (Apply). After writing, the device is read back and compared.
- The previous configuration is saved to `~/.local/share/perifericos/respaldos` before the first write of each session.
- Export and import as JSON.

The interface is in Spanish.

### Supported hardware
| Device | USB ID | Status |
|---|---|---|
| Redragon M908 Impact | `04d9:fc4d` | The frames match a capture of the official software, and what mouse_m908 sends for its example configuration, byte for byte. Reading and writing a macro tested on a real mouse; the rest of the writing, only against the captures |
| Evision 60 % keyboard (sold under several brands) | `320f:5000` | Reading tested on a real keyboard. **Writing not yet tested** |

The app does not remap keyboard keys: another project warns that doing it on this family can damage the keyboard for good.

The mouse does not report its wheel speed, so the app shows the last value it applied, and sends it with every change.

### Install (Arch Linux)
```bash
cd packaging && makepkg -si
```
The package includes a udev rule that lets the logged-in user reach only the configuration interface of these devices, not the ones that carry keystrokes.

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

**Teclado (Evision, 60 %)**
- Efecto, color, brillo, velocidad y dirección.
- Un color por tecla, pintando sobre el teclado dibujado, con vista previa en el teclado sin grabar.

**Los dos**
- No se manda nada hasta tocar *Aplicar*. Después de escribir, se vuelve a leer y se compara.
- Antes de la primera escritura de cada sesión se guarda la configuración anterior en `~/.local/share/perifericos/respaldos`.
- Se exporta e importa en JSON.

### Dispositivos
| Dispositivo | USB | Estado |
|---|---|---|
| Redragon M908 Impact | `04d9:fc4d` | Manda lo mismo, byte por byte, que una captura del programa oficial y que mouse_m908 con su configuración de ejemplo. Con un mouse real se probó leer y guardar una macro; el resto de la escritura, solo contra las capturas |
| Teclado Evision de 60 % (se vende con varias marcas) | `320f:5000` | Lectura probada con un teclado real. **Falta probar la escritura** |

No reasigna las teclas del teclado: otro proyecto avisa que hacerlo en esta familia puede dañarlo para siempre.

El mouse no informa la velocidad de la rueda: la app muestra la última que aplicó y la manda con cada cambio.

### Instalar (Arch Linux)
```bash
cd packaging && makepkg -si
```
El paquete trae una regla de udev que le da a quien tiene la sesión abierta acceso solo a la interfaz de configuración de estos dispositivos, no a las que llevan lo que se escribe.

### Créditos
Los protocolos los descifraron otros: [mouse_m908](https://github.com/dokutan/mouse_m908) (el del M908 y los datos de las pruebas, GPL-3.0), [OpenRGB](https://gitlab.com/CalcProgrammer1/OpenRGB) y [rgb_keyboard](https://github.com/dokutan/rgb_keyboard) (el del teclado).

Sin relación con Redragon ni Evision. Licencia: [GPL-3.0](LICENSE).
