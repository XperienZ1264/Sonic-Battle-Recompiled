![Sonic Battle Recompiled](Documentation/logo.jpg)

# Sonic Battle Recompiled

**[English](#english) · [Español](#español)**

## English
Unofficial port of **Sonic Battle** (Game Boy Advance) for Windows and Android (beta), made by static recompilation.
**The game is not included:** the installer turns your own ROM into a native program, on your PC or your phone.

![The installer](Documentation/instalador.png)

### Install on Windows
1. Download `SonicBattleRecompiled-1.1.0-windows.zip` from *Releases* and extract all of it.
2. Open `SonicBattle.exe`, add your ROM and choose the folder.

Only the USA ROM works (SHA-1 `8cf4fbbe73f6b1907ab9997caab4c4e7d9708937`). You need 64-bit Windows 10 or 11, 8 GB of memory and
1.2 GB free while installing. Don't ask for or share ROMs here.
If you already have 1.0.0, install the new version to the same folder: your saves and settings are kept.

### Install on Android (beta)
1. Download `SonicBattleRecompiled-1.0.0-beta5-android.apk` from *Releases* and open it on the phone.
2. Add the same ROM. The app builds the game on the phone, only once per version (about a minute on a Galaxy S26 Ultra).

You need Android 11 or newer, a 64-bit ARM processor and 1.2 GB free while installing. It has only been tested on a Galaxy S26
Ultra. Uninstalling the app deletes your save: export it first from the app's start screen.

### What it adds
- True 16:9, monitor resolution, HDR, CRT and LCD filters, and an FPS counter.
- Configurable keyboard and controllers, and camera on the right stick.
- Two players on the same PC.
- **Multiplayer on the same Wi-Fi network:** PC against phone or two phones, each with its own screen and camera. You search
  from inside the game (`VS PHONE` on PC, two-player mode on the phone). It does not work over the Internet.
- Instant language switching, with titles and minigames translated.
- Super Sonic as an optional extra character, once the story is finished. When you turn him on, the installer downloads the
  [sheet by Joe T.E.](https://sgxp.me/mfz/91).
- Sound options, with surround output.

Changes in each version: [CAMBIOS.md](CAMBIOS.md). The [manual](Documentation/LEEME.md) and the
[technical notes](Documentation/TECNICO.md) are in Spanish.

### Building
`.\preparar.ps1 -Rom "path\game.gba"`, with MSYS2 `clang64`, CMake, Git and Python 3.11+. To make a release, see
[release/README.md](release/README.md) (in Spanish).

### License
[PolyForm Noncommercial 1.0.0](LICENSE), the same as the engine: free and noncommercial. See [CREDITOS.md](CREDITOS.md).
Not affiliated with SEGA or Nintendo.

---

## Español
Port no oficial de **Sonic Battle** (Game Boy Advance) para Windows y Android (beta), hecho por recompilación estática.
**No incluye el juego:** el instalador convierte tu propia ROM en un programa nativo, en tu PC o en tu teléfono.

### Instalar en Windows
1. Descarga `SonicBattleRecompiled-1.1.0-windows.zip` de *Releases* y extráelo entero.
2. Abre `SonicBattle.exe`, agrega tu ROM y elige la carpeta.

Solo funciona la ROM de Estados Unidos (SHA-1 `8cf4fbbe73f6b1907ab9997caab4c4e7d9708937`). Hace falta Windows 10 u 11 de
64 bits, 8 GB de memoria y 1,2 GB libres al instalar. No pidas ni compartas ROMs aquí.
Si ya tienes la 1.0.0, instala la nueva en la misma carpeta: tus partidas y ajustes se conservan.

### Instalar en Android (beta)
1. Descarga `SonicBattleRecompiled-1.0.0-beta5-android.apk` de *Releases* y ábrelo en el teléfono.
2. Agrega la misma ROM. La app arma el juego en el teléfono, una sola vez por versión (cerca de un minuto en un Galaxy S26 Ultra).

Hace falta Android 11 o más nuevo, procesador ARM de 64 bits y 1,2 GB libres al instalar. Solo se ha probado en un Galaxy
S26 Ultra. Desinstalar la app borra la partida: expórtala antes desde la pantalla de inicio.

### Qué añade
- 16:9 real, resolución del monitor, HDR, filtros CRT y LCD, y contador de FPS.
- Teclado y mandos configurables, y cámara con el stick derecho.
- Dos jugadores en el mismo PC.
- **Multijugador en la misma red Wi-Fi:** PC contra teléfono o dos teléfonos, cada uno con su pantalla y su cámara. Se busca
  desde el juego (`CONTRA CELULAR` en PC, `2 JUGADORES` en el teléfono). No funciona por Internet.
- Cambio de idioma al momento, con los títulos y los minijuegos traducidos.
- Super Sonic como personaje extra opcional, al terminar la historia. Al activarlo, el instalador descarga la
  [hoja de Joe T.E.](https://sgxp.me/mfz/91).
- Opciones de sonido, con salida envolvente.

Cambios de cada versión en [CAMBIOS.md](CAMBIOS.md), [manual](Documentation/LEEME.md) y
[notas técnicas](Documentation/TECNICO.md).

### Compilar
`.\preparar.ps1 -Rom "ruta\juego.gba"`, con MSYS2 `clang64`, CMake, Git y Python 3.11+. Para hacer un release,
[release/README.md](release/README.md).

### Licencia
[PolyForm Noncommercial 1.0.0](LICENSE), la misma del motor: gratis y sin fines comerciales. Ver [CREDITOS.md](CREDITOS.md).
Sin relación con SEGA ni con Nintendo.
