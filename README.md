# comun-qt

**The shared C++ / Qt 6 library behind my apps: encrypted PC ↔ phone sync, self-updating, yt-dlp download dialogs, release notes and crash reports, and a common theme for Widgets and QML.**

[English](#english) · [Español](#español)

## English

My apps used to carry their own copy of the same code, so the same fix had to be made three times. This library holds it once; each app pulls it into its `comun/` folder with `git subtree`, so every repo still clones and builds on its own.

### Modules
| Folder | What it does | Used by |
|---|---|---|
| `sinc/` | **Encrypted PC ↔ phone sync**: pairing with a one-time 6-digit code through a PAKE (CPace over X25519 + Elligator), session keys with BLAKE2b, everything encrypted with XChaCha20-Poly1305. A Kotlin twin speaks the same protocol on Android | gestor-stock-cpp, ingresos-gastos |
| `apps/` | App catalog, **self-update** and installing the other apps (pacman on Linux, the package installer on Android, a silent Inno Setup install on Windows) | all |
| `descargas/` | yt-dlp format/quality/track picker (MKV, MP4, WebM), `yt-dlp -J` parsing, rsync dry-run summaries | Arch-Linux-Manager, Windows-Manager |
| `red/` | HTTP(S) client that behaves the same on desktop and Android, server config, "new version available" from GitHub | Windows-Manager and others |
| `soporte/` | **Release notes** shown on first launch (with developer-only entries) and **crash/bug reports** | all |
| `ui/` | **Common theme**: dark/light mode, recolorable SVG icons, status chips, cards, toasts with "Undo", window geometry memory — for Qt Widgets and for QML (`Comun.Ui`) | all |
| `terceros/monocypher/` | [Monocypher](https://monocypher.org) 4.0.2 — the crypto, without OpenSSL | `sinc/` |

### Use it in a project
```bash
git subtree add --prefix=comun https://github.com/Sebas-Git-Tail/comun-qt main --squash
```
```cmake
set(COMUN_SINC ON)            # or COMUN_DESCARGAS, COMUN_RED, COMUN_UI, COMUN_APPS_WIDGETS…
add_subdirectory(comun)
target_link_libraries(MyApp PRIVATE comun_sinc)
```

### Tests
7 QtTest suites (sync, crypto, apps, downloads, network, support, UI); GitHub Actions runs them on every push.
```bash
cmake -S . -B build -G Ninja -DCOMUN_PRUEBAS=ON && cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

Full module documentation (in Spanish): [LEEME.md](LEEME.md).

### License
[GPL-3.0](LICENSE). You can use, study, change and share it; if you distribute a modified version, its source must be available under the same license. [Monocypher](terceros/monocypher/LICENCE.md) keeps its own license (BSD-2-Clause or CC0).

---

## Español

**La biblioteca C++ / Qt 6 que comparten mis apps: sincronización cifrada PC ↔ celular, actualización automática, diálogos de descarga con yt-dlp, novedades e informes de fallas, y un tema común para Widgets y QML.**

Cada app llevaba su propia copia del mismo código, y el mismo arreglo había que hacerlo tres veces. Esta biblioteca lo tiene una sola vez; cada app la trae a su carpeta `comun/` con `git subtree`, así cada repo se sigue clonando y compilando solo.

### Módulos
| Carpeta | Qué hace | La usan |
|---|---|---|
| `sinc/` | **Sincronización cifrada PC ↔ celular**: emparejamiento con un código de 6 números de un solo uso por un PAKE (CPace sobre X25519 + Elligator), claves de sesión con BLAKE2b y todo cifrado con XChaCha20-Poly1305. Una gemela en Kotlin habla el mismo protocolo en Android | gestor-stock-cpp, ingresos-gastos |
| `apps/` | Catálogo de apps, **actualizarse sola** e instalar las otras (pacman en Linux, el instalador del sistema en Android, Inno Setup en silencio en Windows) | todas |
| `descargas/` | Elegir formato, calidad y pistas para yt-dlp (MKV, MP4, WebM), leer `yt-dlp -J`, resumir una simulación de rsync | Arch-Linux-Manager, Windows-Manager |
| `red/` | Cliente HTTP(S) que anda igual en la PC y en Android, datos del servidor, aviso de versión nueva desde GitHub | Windows-Manager y otras |
| `soporte/` | **Novedades** al abrir una versión nueva (con entradas solo para el desarrollador) e **informes de fallas** | todas |
| `ui/` | **Tema común**: modo claro y oscuro, íconos SVG que toman cualquier color, chips de estado, tarjetas, avisos con «Deshacer», recordar la ventana; para Qt Widgets y para QML (`Comun.Ui`) | todas |
| `terceros/monocypher/` | [Monocypher](https://monocypher.org) 4.0.2: la criptografía, sin OpenSSL | `sinc/` |

### Usarla en un proyecto
```bash
git subtree add --prefix=comun https://github.com/Sebas-Git-Tail/comun-qt main --squash
```
```cmake
set(COMUN_SINC ON)            # o COMUN_DESCARGAS, COMUN_RED, COMUN_UI, COMUN_APPS_WIDGETS…
add_subdirectory(comun)
target_link_libraries(MiApp PRIVATE comun_sinc)
```

### Pruebas
7 suites de QtTest (sincronización, cripto, apps, descargas, red, soporte, interfaz); GitHub Actions las corre en cada push.
```bash
cmake -S . -B build -G Ninja -DCOMUN_PRUEBAS=ON && cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

La documentación completa de cada módulo está en [LEEME.md](LEEME.md).

### Licencia
[GPL-3.0](LICENSE). Se puede usar, estudiar, cambiar y compartir; quien distribuya una versión modificada tiene que dar también su código, con la misma licencia. [Monocypher](terceros/monocypher/LICENCE.md) conserva la suya (BSD-2-Clause o CC0).
