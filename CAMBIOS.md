# Changelog / Cambios

## Android 1.0.0-beta5 (2027-01-01)
Replaces beta 4. The PC version is still 1.1.0. / Reemplaza a la beta 4. La versión de PC sigue siendo la 1.1.0.

### English
**Fixed**
- Characters, letters and counters were missing or showed as loose squares on a phone with a Mali graphics chip (Infinix Hot 60
  Pro+, [issue 1](https://github.com/XperienZ1264/Sonic-Battle-Recompiled/issues/1)). The graphics chip worked those drawings out
  wrongly, so the processor now does it, on every phone. **Still to be confirmed on a Mali phone:** we don't have one.
- Backgrounds were worked out 16 times more often than needed. Now only once, with the same picture.
- If a phone does not accept the new way of drawing backgrounds, the game goes back to the previous one instead of closing.

**Measured on a Galaxy S26 Ultra, in a fight:** the graphics chip went from 75-81% to 13-34% busy. The processor works a bit more,
from 46% to 57% of one core. 60 FPS in both. These were different fights, so the figures are approximate.

**Not tested yet:** Mali phones, modest phones, battery use, Super Sonic and network play with this beta.

### Español
**Corregido**
- En un teléfono con gráfica Mali (Infinix Hot 60 Pro+, [issue 1](https://github.com/XperienZ1264/Sonic-Battle-Recompiled/issues/1))
  faltaban los personajes, las letras y los marcadores, o salían como cuadritos sueltos. La gráfica calculaba mal esos dibujos;
  ahora los calcula el procesador, en todos los teléfonos. **Falta confirmarlo en un teléfono Mali:** no tenemos uno.
- Los fondos se calculaban 16 veces más de lo necesario. Ahora una sola vez, con la misma imagen.
- Si un teléfono no acepta la forma nueva de dibujar los fondos, el juego vuelve a la anterior en lugar de cerrarse.

**Medido en un Galaxy S26 Ultra, en pelea:** la gráfica pasó de estar ocupada un 75-81 % a un 13-34 %. El procesador trabaja un
poco más, del 46 % al 57 % de un núcleo. 60 FPS en los dos casos. Fueron peleas distintas, así que son cifras aproximadas.

**Sin probar todavía:** teléfonos Mali, teléfonos modestos, gasto de batería, Super Sonic y juego en red con esta beta.

## 1.1.0 (2027-01-01)

### English
**PC**
- New `VS PHONE` mode in the mode wheel: play against a phone on the same Wi-Fi network. It searches by itself, shows that it is
  searching and when it finds someone, and B cancels. Two players on the same PC works as before.
- In network play, each player has their own screen and turns their own camera.
- Network matches use a copy: your save does not change.
- New installer icon.

**Android (first public beta, 1.0.0-beta4)**
- The app builds the game on the phone from your own ROM. Touch controls with buttons to turn the camera, 16:9, the same
  languages as on PC, and save export and import.
- The two-player mode finds another phone, or a PC running 1.1.0, from inside the game.

**Not tested yet:** two real phones against each other, a phone's hotspot, Super Sonic in network play and other models.

### Español
**PC**
- Modo nuevo `CONTRA CELULAR` en la rueda de `Elegir modo`: juega contra un teléfono en la misma red Wi-Fi. Busca solo, avisa
  mientras busca y cuando encuentra, y B cancela. `2 JUGADORES` en el mismo PC sigue igual.
- En red, cada jugador tiene su pantalla y gira su propia cámara.
- Las partidas en red usan una copia: la partida guardada no cambia.
- Icono nuevo del instalador.

**Android (primera beta pública, 1.0.0-beta4)**
- La app arma el juego en el teléfono con tu propia ROM. Mando táctil con botones para girar la cámara, 16:9, los mismos
  idiomas que en PC y exportar o importar la partida.
- `2 JUGADORES` busca a otro teléfono, o a un PC con la 1.1.0, desde dentro del juego.

**Sin probar todavía:** dos teléfonos reales entre sí, la zona Wi-Fi de un teléfono, Super Sonic en red y otros modelos.

## 1.0.0 (2026-12-31)
First public version. / Primera versión pública.
