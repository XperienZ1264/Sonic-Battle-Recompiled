# Sonic Battle Recompiled

Convierte **tu propia copia** de Sonic Battle (GBA, USA Rev. 0) en un programa nativo de
Windows, o de Android (beta), con [gbarecomp](https://github.com/RetroPortingToolKit/gbarecomp).

- **Jugar:** abre `SonicBattle.exe` en la carpeta donde lo instalaste.
- **Vídeo:** `Opciones` > `Opciones de vídeo`: resolución, ventana / sin bordes / pantalla completa,
  monitor, FPS, filtro CRT, líneas de escaneo, efecto LCD y HDR. Todo cambia al momento y se guarda en
  `screen.ini`. De serie se abre sin bordes, en el monitor donde está el ratón y a su resolución.
  `Alt+Enter` alterna ventana y pantalla completa, y `F10` los FPS. CRT y LCD no se combinan.
  - **Resolución:** en ventana es su tamaño; a pantalla completa, el detalle con que se dibuja el
    juego (el monitor sigue en su modo).
  - **HDR:** necesita un monitor compatible y el HDR de Windows activado (`Win+Alt+B`).
- **Sonido:** `Opciones` > `Opciones de sonido`: la prueba de sonido del juego (`A` reproduce), el
  volumen general y la salida. `Envolvente` usa altavoces 5.1 o 7.1 si Windows los tiene configurados;
  con dos altavoces o cascos simula la amplitud. El juego original es estéreo: los canales de más se
  sacan de esa mezcla.
- **Controles:** en el juego, `Opciones` > `Controles`: enseña qué hace cada botón del mando y deja
  cambiar las teclas (`Esc` cancela; si la tecla ya se usaba, se intercambian). También se pueden
  cambiar en `controls.ini`, incluidos los botones del mando; bórralo para volver a los de
  serie. Vale cualquier mando que reconozca SDL, también conectado a mitad de partida.

  | Acción | Teclado | Mando de Xbox |
  |---|---|---|
  | Moverse (dos toques: correr) | `WASD` o flechas | Stick izquierdo o cruceta |
  | Saltar / aceptar | `K`, `Espacio` o `X` | A |
  | Atacar / cancelar | `J` o `Z` | X o B |
  | Ataque especial | `L` o `C` | Y, RB o RT |
  | Cubrirse (mantener: curarse) | `I`, `Ctrl` izq. o `V` | LB o LT |
  | Girar la cámara alrededor de tu personaje | `Q` / `E` | Stick derecho |
  | Saltar una conversación de la historia | `O` | Y |
  | Pausa (Start) | `Enter` | Menú |
  | Select | `Retroceso` | Ver |
  | Menú del port | `Esc` | Pulsar el stick derecho, o Ver + Menú |
  | Avance rápido / FPS | `Tab` / `F10` | — |
- **Idioma:** una partida nueva empieza en el que elegiste en el instalador. `Opciones` > `Language` cambia todo al momento, también los títulos dibujados, que el
  juego original sólo traía en inglés y japonés. Siguen en inglés los nombres propios (escenarios,
  personajes) y las siglas `SHOT`, `POW` y `SET` del combate.
- **Emerl en la historia:** en los primeros combates con Sonic no ataca. Es así en el juego original:
  son lecciones de Tails y Emerl hace de muñeco de prácticas.
- **2 jugadores en el mismo PC:** en `Elegir modo`, `2 JUGADORES` (al lado de `Batalla`). Hace falta al menos un mando.
  - **Quién es quién:** el jugador 1 es quien pulsa A sobre `2 JUGADORES`, con el teclado o con un mando. El resto de
    aparatos son del jugador 2, así que también vale jugar con dos mandos.
  - **Elegir:** primero el 1 y luego el 2, cada uno con lo suyo. `L` y `R` cambian el escenario y las reglas. Las
    habilidades se eligen por turnos; un rótulo dice a quién le toca (el tiempo de quien cae sigue siendo de 30 segundos).
  - **Combate:** la vista sigue a los dos y se aleja si se separan. Al llegar al tope, nadie puede alejarse más. El
    jugador 2 tiene su barra a la derecha. La cámara la gira cualquiera de los dos.
  - **Pausa:** la abre cualquiera. Si se desconecta un mando, el combate se pausa solo.
- **Contra un teléfono (`CONTRA CELULAR`):** los dos en la misma red Wi-Fi (el PC también vale por cable al mismo router).
  - **Conectar:** en el PC elige `CONTRA CELULAR` y en el teléfono `2 JUGADORES`. Se buscan solos; B cancela. Al encontrarse, el
    juego se reinicia en los dos ya conectado: pulsen Start y elijan `2 JUGADORES`. El jugador 1 es quien pulsa A ahí.
  - **Cada uno con su pantalla:** girar la cámara solo cambia la tuya. Siempre en 16:9 y sin avance rápido.
  - **Partida e idioma:** se juega con una copia de la partida y con el idioma del teléfono. Lo que guardes en red no cambia tu
    partida. Super Sonic solo sale si los dos lo tienen activado.
  - **Versiones:** el PC 1.1.0 juega con las betas 4 y 5 de Android (con la 5 todavía no se ha probado). Si dice `OTRA VERSION`, actualiza los dos.
  - **Al salir uno:** el otro recibe un aviso y vuelve al juego normal. No funciona por Internet. Si hay varios buscando en la
    misma red, se junta con el primero que aparece.
- **Dos teléfonos:** los dos eligen `2 JUGADORES`. Sin router, uno puede compartir su zona Wi-Fi y el otro conectarse a ella.
- **Sin cable:** `Batalla` va directa a elegir personaje. En `Minijuegos`, los marcados `MULTI` necesitan otra
  consola y no se abren.
- **Mine Hunt** está traducido a los cinco idiomas europeos. Se sale con `SALIR`, con B en su título o con Start + Select en cualquier momento; vuelves a elegir modo.
- **Salir del juego:** es el último modo de la rueda de `Elegir modo`, entre `Opciones` y `Modo historia`.
- **Super Sonic (opcional):** se activa en el instalador con la hoja de Joe T.E. Al completar la historia aparece en el modo batalla y en el entrenamiento (para ti y para
  el rival), entre Sonic y Tails. Aguanta un
  50 % más de daño y pega un 10 % más. Corre volando, esquiva con Chaos Control y remata con Super Spin y Chaos Field; sus tres habilidades son propias:
  Shot lanza un cometa, Pow es una embestida con aura (en el aire, un picado) y Set deja un anillo que
  explota. No sale en la historia.
- **Conversaciones:** al saltar una, se pasa la escena entera y se para si hay que elegir algo.
- **Recompilar:** `powershell -ExecutionPolicy Bypass -File preparar.ps1 -Rom "ruta\juego.gba"`.
  Compila en `%USERPROFILE%\SonicBattleRecompiled`; se cambia con `-Base` (usa una ruta corta).
- **Panorámico 16:9:** activado de serie. `Esc` > `Display` > `View mode`: `16:9 fixed` o `Native`
  (el 3:2 original). No cambia las partidas.
- **Android:** instala la APK, agrega la ROM y espera a que arme el juego. Los botones salen en la pantalla; las dos flechas
  redondas, o deslizar el dedo de lado, giran la cámara. La partida se exporta e importa desde la pantalla de inicio y es la
  misma que en PC. Desinstalar la app la borra.
- **Cómo está hecho:** [TECNICO.md](TECNICO.md).
- **Requisitos para recompilar:** MSYS2 con `clang64`, CMake, Git y Python 3.11+.

**Activar o quitar a Super Sonic:** el instalador lo pregunta. Al activarlo descarga la
[hoja de Joe T.E.](https://sgxp.me/mfz/91). Si no puede, guárdala tú (clic derecho en la imagen, *Guardar imagen como*) y
agrégala sin cambiarle el tamaño. En un juego ya instalado, `SonicBattle.exe --instalar` abre solo esa opción. Los dibujos quedan en
`supersonic.dat`, junto al juego: no lo compartas. Si recompilas, copia ese archivo junto a `SonicBattlePC.exe`.

No compartas la ROM, el código generado ni la carpeta instalada: el ejecutable contiene código del juego. Créditos en [CREDITOS.md](../CREDITOS.md).
