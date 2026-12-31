![Sonic Battle Recompiled](Documentation/logo.jpg)

# Sonic Battle Recompiled

Port de PC no oficial de **Sonic Battle** (Game Boy Advance), hecho por recompilación estática. **No incluye el juego:**
el instalador convierte tu propia ROM en un programa nativo de Windows, en tu PC.

![El instalador](Documentation/instalador.png)

## Instalar
1. Descarga `SonicBattleRecompiled-1.0.0-windows.zip` de *Releases* y extráelo entero.
2. Abre `SonicBattle.exe`, agrega tu ROM y elige la carpeta.

Solo funciona la ROM de Estados Unidos (SHA-1 `8cf4fbbe73f6b1907ab9997caab4c4e7d9708937`). Hace falta Windows 10 u 11 de
64 bits, 8 GB de memoria y 1,2 GB libres al instalar. No pidas ni compartas ROMs aquí.

## Qué añade
- 16:9 real, resolución del monitor, HDR, filtros CRT y LCD, y contador de FPS.
- Teclado y mandos configurables, y cámara con el stick derecho.
- Dos jugadores en el mismo PC.
- Cambio de idioma al momento, con los títulos y los minijuegos traducidos.
- Super Sonic como personaje extra opcional, al terminar la historia. Al activarlo, el instalador descarga la
  [hoja de Joe T.E.](https://sgxp.me/mfz/91).
- Opciones de sonido, con salida envolvente.

Manual en [Documentation/LEEME.md](Documentation/LEEME.md) y detalles en [Documentation/TECNICO.md](Documentation/TECNICO.md).

## English
Unofficial PC port of **Sonic Battle** (Game Boy Advance), made by static recompilation. **The game is not included:**
extract the whole Windows ZIP from *Releases*, open `SonicBattle.exe` and add the ROM from your own cartridge (USA version
only). The installer, in six languages, turns it into a native Windows program on your computer.
Super Sonic is an optional extra: turning him on downloads the [sheet by Joe T.E.](https://sgxp.me/mfz/91).

## Compilar / Building
`.\preparar.ps1 -Rom "ruta\juego.gba"`, con MSYS2 `clang64`, CMake, Git y Python 3.11+. Para hacer un release, [release/README.md](release/README.md).

## Licencia
[PolyForm Noncommercial 1.0.0](LICENSE), la misma del motor: gratis y sin fines comerciales. Ver [CREDITOS.md](CREDITOS.md).
Sin relación con SEGA ni con Nintendo.
