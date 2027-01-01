# Cómo se hace un release

1. `.\preparar.ps1 -Rom "ruta\juego.gba"` compila el motor y el port (MSYS2 `clang64`, CMake, Git, Python 3.11+).
2. `python release/hacer_release.py <base> <salida>` hace el kit, el instalador, los dos ZIP y `SHA256SUMS.txt`.
   `<base>` es la carpeta de `preparar.ps1` (de serie, `%USERPROFILE%\SonicBattleRecompiled`).

- `hacer_kit.py` reúne el motor ya compilado, el traductor y el compilador recortado. Se para si encuentra la carpeta
  personal de quien lo ejecuta dentro de algún archivo.
- `instalador/` es el programa de Windows (C#, compilado con el `csc.exe` que trae Windows). `Pelea.cs` es la animación
  de la izquierda. `SonicBattle.exe --silencio <rom> <carpeta>` instala sin ventana y `--pagina <n> <imagen.png>` guarda
  una página como imagen.
- `icono.ico` es el icono de `SonicBattle.exe`: un puño dentro de un anillo, arte propio del port.
- Super Sonic: al activarlo, el instalador descarga en el PC del jugador la [hoja de Joe T.E.](https://sgxp.me/mfz/91) y la convierte (`Hoja.cs`).
  `supersonic.receta` solo tiene coordenadas; la hoja y `supersonic.dat` no se publican. En modo silencioso, el quinto
  dato es la hoja, `si` para descargarla o `no` para quitarlo: `--silencio <rom> <carpeta> <idioma> <hoja>`.
- Nunca se publica nada sacado de la ROM: el código traducido se genera y compila en el PC de cada jugador.
