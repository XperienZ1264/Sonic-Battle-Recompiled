![Sonic Battle Recompiled](Documentation/logo.jpg)

# Sonic Battle Recompiled

Port no oficial de **Sonic Battle** (Game Boy Advance) para Windows y Android (beta), hecho por recompilación estática.
**No incluye el juego:** el instalador convierte tu propia ROM en un programa nativo, en tu PC o en tu teléfono.

![El instalador](Documentation/instalador.png)

## Instalar en Windows
1. Descarga `SonicBattleRecompiled-1.1.0-windows.zip` de *Releases* y extráelo entero.
2. Abre `SonicBattle.exe`, agrega tu ROM y elige la carpeta.

Solo funciona la ROM de Estados Unidos (SHA-1 `8cf4fbbe73f6b1907ab9997caab4c4e7d9708937`). Hace falta Windows 10 u 11 de
64 bits, 8 GB de memoria y 1,2 GB libres al instalar. No pidas ni compartas ROMs aquí.
Si ya tienes la 1.0.0, instala la nueva en la misma carpeta: tus partidas y ajustes se conservan.

## Instalar en Android (beta)
1. Descarga `SonicBattleRecompiled-1.0.0-beta4-android.apk` de *Releases* y ábrelo en el teléfono.
2. Agrega la misma ROM. La app arma el juego en el teléfono, una sola vez (un minuto y medio en un Galaxy S26 Ultra).

Hace falta Android 11 o más nuevo, procesador ARM de 64 bits y 1,2 GB libres al instalar. Solo se ha probado en un Galaxy
S26 Ultra. Desinstalar la app borra la partida: expórtala antes desde la pantalla de inicio.

## Qué añade
- 16:9 real, resolución del monitor, HDR, filtros CRT y LCD, y contador de FPS.
- Teclado y mandos configurables, y cámara con el stick derecho.
- Dos jugadores en el mismo PC.
- **Multijugador en la misma red Wi-Fi:** PC contra teléfono o dos teléfonos, cada uno con su pantalla y su cámara. Se busca
  desde el juego (`CONTRA CELULAR` en PC, `2 JUGADORES` en el teléfono). No funciona por Internet.
- Cambio de idioma al momento, con los títulos y los minijuegos traducidos.
- Super Sonic como personaje extra opcional, al terminar la historia. Al activarlo, el instalador descarga la
  [hoja de Joe T.E.](https://sgxp.me/mfz/91).
- Opciones de sonido, con salida envolvente.

Cambios de cada versión en [CAMBIOS.md](CAMBIOS.md), manual en [Documentation/LEEME.md](Documentation/LEEME.md) y detalles en [Documentation/TECNICO.md](Documentation/TECNICO.md).

## English
Unofficial Windows and Android (beta) port of **Sonic Battle** (Game Boy Advance), made by static recompilation. **The game is not included:**
extract the whole Windows ZIP from *Releases*, open `SonicBattle.exe` and add the ROM from your own cartridge (USA version
only). The installer, in six languages, turns it into a native Windows program on your computer.
On Android 11 or newer (64-bit ARM), install the APK and add the same ROM: the app builds the game on the phone.
PC against phone, or two phones, can play over the same Wi-Fi network, each with its own screen and camera.
Super Sonic is an optional extra: turning him on downloads the [sheet by Joe T.E.](https://sgxp.me/mfz/91).

## Compilar / Building
`.\preparar.ps1 -Rom "ruta\juego.gba"`, con MSYS2 `clang64`, CMake, Git y Python 3.11+. Para hacer un release, [release/README.md](release/README.md).

## Licencia
[PolyForm Noncommercial 1.0.0](LICENSE), la misma del motor: gratis y sin fines comerciales. Ver [CREDITOS.md](CREDITOS.md).
Sin relación con SEGA ni con Nintendo.
