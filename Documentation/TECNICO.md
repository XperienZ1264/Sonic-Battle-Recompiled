# Notas técnicas

El juego se traduce a C++ con gbarecomp. `game.toml` describe el cartucho y las funciones en las que
nos enganchamos; `parches\pantalla.patch` son los cambios al motor (pantalla, GPU, controles, ganchos).
`preparar.ps1` aplica el parche y compila todo.

| Archivo (`src\`) | Qué hace |
|---|---|
| `game_entry.cpp` | Arranque y controles de serie |
| `panoramico.cpp` | Menús, historia y combates en 16:9; llama a los demás una vez por fotograma |
| `escenario.cpp` | Piezas 3D sin temblor ni aparición tardía, cámara suave y giro con el stick |
| `opciones.cpp` | Lista de Opciones, pantallas `Controles`, `Opciones de vídeo` y `Opciones de sonido`, y cambio de idioma al momento |
| `rotulos.cpp` | Títulos dibujados en francés, alemán, español e italiano |
| `dialogos.cpp` | Saltar conversaciones |
| `dos_jugadores.cpp` | Dos jugadores en el mismo PC y cámara de cada uno en red |
| `red.cpp` | Buscar al otro aparato, ponerse de acuerdo y volver a abrir el juego conectado |
| `supersonic.cpp` | Super Sonic: selección, poses, ataques, daño y marcador |
| `supersonic_efectos.h` | Dibujos propios de su cometa, anillo y destello (generado) |

## Ganchos
- Cada dirección necesita un `[[extra_func]]` y un `[[mod_function_hook]]` en `game.toml`. El parche sube el
  máximo del motor de 32 a 1024 (`kMaxFunctionHooks`) y los busca por dirección, así que añadir más no
  lo frena. Si se llenara, sale `[mods] hook limit` en la consola.
- Devolver 0 deja correr la función original y deshace los cambios en `cpu->R[]`; otro valor sigue en `cpu->R[15]`.
- Para volver a quien llamó hay que usar `volver()`, que llama a `runtime_call_should_return`. Sin
  eso cada vuelta deja una llamada pendiente y, tras unas mil, el programa se cierra.
- `bus_read_*` y `bus_write_*` sólo sirven dentro de un gancho, no en la función de cada fotograma.

## Rótulos
- Se reconocen comparando la memoria de vídeo con el dibujo original de la ROM.
- Para cambiar un texto basta con editar la tabla `titulos()`; el orden es francés, alemán, español,
  italiano y `|` separa dos renglones. Faltan en el alfabeto propio: `Ç`, `Ù`, `ß`.
- GO y GAME SET entran por los dos lados: cada mitad es un título aparte. READY son dos dibujos, el
  cartel y su silueta negra. Entre READY y GO hay un fotograma sucio que ya trae el original.
- La pantalla de Reglas original traía cambiados el español y el italiano; se corrige al cargarla.

## Opciones, vídeo y sonido
- `lista()` dibuja entera la lista del juego. `kOrden` es el orden de las opciones y `kLinea` la altura de
  cada una. BGM y SE (cursores 1 y 2) ya no salen: están en `Opciones de sonido`.
- Las pantallas leen y cambian ajustes con `video_get()`, `video_set()` y `video_label()` (`runtime.h`). El
  motor los aplica al empezar el fotograma siguiente y los guarda (`ScreenPrefs`, `VideoLink`).
- Se dibuja siempre a un múltiplo de 160 líneas, el primero que cubre la resolución elegida.
- `screen_filter_shader.h`: CRT, líneas y LCD. `hdr_output.cpp`: copia la imagen a una superficie de 16 bits
  de Direct3D 11. Si algo falla, avisa en la consola y sigue con la salida normal.
- `surround_output.h`: envolvente. Con `Estéreo` el sonido no pasa por ahí.
- Pruebas: `GBARECOMP_SCREEN_FILE` cambia el archivo de ajustes, `GBARECOMP_QA_HIDDEN=1` esconde la ventana
  y `GBARECOMP_AUDIO_CHANNELS` finge el número de altavoces.
- `Salir del juego` (`rotulos.cpp`): es el modo 7 de `0x030052E0`; el juego sólo cuenta de 0 a 6. `elegir_modo()`
  anota el salto, `pintar_modo()` dibuja el rótulo y, tras el fundido, `request_quit()` cierra el programa.
- Sin cable (`rotulos.cpp`): `sin_cable()` sustituye al estado `0x080284B5` y hace lo mismo que elegir "Batalla en
  solitario": carga las reglas guardadas, cierra el puerto y pasa a elegir personaje. `minijuegos()` corta los `MULTI`.
- Mine Hunt es un programa aparte (LZ77 en la ROM `0xF81D10`) que se descomprime en `0x02000000` y arranca con SoftReset. `src/minijuego.py` lo extrae, `minijuego.toml` lo traduce como segundo programa y `src/minijuego.cpp` cambia de uno a otro y añade la salida.
- Los textos de Mine Hunt son dibujos: `rotulos_mina` (`rotulos.cpp`) los repinta en su VRAM según el idioma. Inglés y japonés quedan como venían.
- Al destapar una casilla, Mine Hunt lee una entrada de más en una tabla y pide descomprimir desde `0x504`. La BIOS real rechaza orígenes en su propia zona; el motor ahora también (`bios_hle.cpp`).

## Dos jugadores

Todo en `src/dos_jugadores.cpp`; el modo de la rueda y los rótulos están en `rotulos.cpp`.

- **Aparatos:** el motor da los botones por aparato (`host_devices()`: 0 teclado, 1-4 mandos) y `set_key_router()` decide
  cuáles ve la consola. En la selección y los paneles sólo pasa el del jugador al que le toca; en los menús, todos.
- **Retraso de los botones:** el motor espera primero al siguiente fotograma y lee los aparatos después, justo antes de
  ejecutarlo (`runtime.cpp`, junto a `wait_for_next_frame`). Al revés, cada pulsación llegaba un fotograma tarde: 23 ms
  de media frente a 8 ms ahora, igual con mando que con teclado (medido con mando virtual, sin contar el Bluetooth).
- **Mandos que se van:** un mando desconectado deja su puesto libre y el siguiente que llega lo ocupa, para que los
  jugadores no se cambien el mando. `count` son los puestos y `connected` los aparatos enchufados.
- **Botones del 2:** el juego lee los de cada rival en `ficha+0xC8` (`0x080177B8`). Las casillas 3 y 4 van apagadas (cursor 10).
- **Paneles:** los dos usan el panel local. `0x03001380` (jugador local) cambia a quien elige y vuelve a 0 para el combate.
  Caído es estado `0xFE` o `0xFF` exacto: los de golpe empiezan en `0x100`.
- **Cámara:** `foco` apunta entre los dos, `distancia` ajusta `0x03001B04` (tope `0xF0`) y `sujetar` devuelve a su sitio a
  quien se saldría de la vista en ese tope.
- **Barra del 2:** `anadir` copia los sprites de la del 1 en espejo antes de que el juego los ordene (`0x08017F6C`). Usa las
  teselas `0x48`-`0x8F` y la paleta 2, que son de los luchadores 3 y 4. El cronómetro baja a la derecha.
- **Pruebas:** la repetición de entrada (`GBARECOMP_INPUT_REPLAY`) admite una tercera columna con el segundo aparato.

## Juego en red

- **Idea:** los dos aparatos ejecutan el mismo juego desde el arranque y solo se mandan los botones (`lockstep.cpp`, en el parche
  del motor; UDP 47617). Cada fotograma espera los de ambos, con 3 de margen (50 ms) que suben hasta 8 si la red llega tarde.
- **Buscar (`red.cpp`):** cada aparato pregunta por difusión (UDP 47616) con un número al azar; llama por TCP 47615 el del número
  menor. El PC lleva el 0 y nunca escucha, así que su cortafuegos no tiene que dejar entrar a nadie. Valen la partida, el
  idioma y los ajustes de quien recibe la llamada. Se juega sobre `saves/red.sav`.
- **`kSena`:** su número debe subir en las dos plataformas con cada cambio que afecte a la partida.
- **Volver a abrir:** los dos deben empezar de cero. En Windows el juego se abre otra vez con `LOCKSTEP`, `LOCKSTEP_LANG` y
  `SIN_SUPER_SONIC`; al cortarse, `de_vuelta()` avisa y abre el normal.
- **Que no se separen:** seno y coseno propios (`trigono.h`), `-ffp-contract=off` y 16:9 obligatorio. Cada 30 fotogramas se compara
  una huella; si difiere, se corta con un aviso.
- **Cámara de cada uno:** cada luchador guarda su orientación (ficha `+0x9F`). El juego decidía hacia dónde mira cada uno con la
  cámara, y eso cambia los golpes: en red la partida usa la orientación del luchador y la cámara propia solo al dibujar. La huella
  (`huella_partida`) mira entonces solo la partida, no la memoria de dibujo.
- **Pruebas en un PC:** `RED_PRUEBA="ip mía,ip del otro"` (por ejemplo `127.0.0.2,127.0.0.3`) hace que dos copias se busquen.

## Android

Usa el mismo código y el mismo motor. La app traduce la ROM y la compila en el teléfono con Clang 19, igual que el instalador de
Windows. El programa gráfico del motor se divide en partes (`PART` en `native_gpu_shader.h`), porque entero no cabía en los
registros de la GPU del teléfono e iba a 5 FPS. Windows 1.1.0 usa las partes de la beta 4 y la imagen es la misma.

### Beta 5: dibujos rotos en GPU Mali (issue 1)
- **Fallo:** en un Infinix Hot 60 Pro+ (Helio G200, Mali-G57) los fondos salían bien, pero los personajes, las letras y los
  marcadores faltaban o eran cuadritos sueltos. Las posiciones eran correctas; fallaba el cálculo de cada dibujo en la GPU
  (`object_pixel`). La instrucción exacta no se ha encontrado, porque no tenemos un Mali para probar.
- **Corrección:** en Android, `native_object_cpu.h` calcula en el procesador los dibujos y la ventana de dibujos, con las mismas
  cuentas que las partes 1 y 3 de `native_gpu_shader.h`. Si se cambia uno, hay que cambiar el otro.
- **Fondos:** la parte 5 los calcula a la resolución original y la 6 solo mezcla a la resolución final; antes se repetía el
  cálculo en cada punto ampliado (16 veces a 4x). Si el controlador rechaza una de esas partes, se usa la 4, como antes.
- **Adreno** no compila una elección entre dos estructuras (`a ? b : c`): se usa `if`.
- **Comprobado en PC:** fondos nuevos contra los anteriores, 2.900 cuadros sin un punto distinto. Dibujos del procesador contra los
  de la GPU, más de 14.000 cuadros con diferencias sueltas de redondeo (220 puntos de unos 2.360 millones).
- **Medido en un Galaxy S26 Ultra, en pelea:** GPU del 75-81 % al 13-34 %; procesador del 46 % al 57 % de un núcleo; 60 FPS en los
  dos casos. Son peleas distintas, así que es aproximado.
- **Sin probar:** un teléfono Mali, uno modesto, el gasto de batería, Super Sonic y el juego en red con esta beta.

## Super Sonic
- Entrenamiento: `entrenamiento()` añade la parada en las filas "Tú" (jugador 0) y "Rival" (jugador 3), y
  `fila_entrenamiento()` cambia la tabla de nombres `0x030053EC` mientras se escribe esa fila.
- Es Sonic (personaje 0) más la marca `super[jugador]`, que se borra al volver a Elegir modo.
- Se desbloquea con el bit 0 de `0x03002189`; el juego sólo lo pone en la escena final de la historia.
- Vida: el juego la guarda sobre 100 para todos, así que en vez de 150 recibe 2/3 del daño. Se ajusta
  en `08004382`, justo antes de restarla. Los golpes de 100 o más siguen siendo K.O. directo.
- Dibujos: `dibujos()` lee `supersonic.dat` de la carpeta del juego (formato en el comentario de esa función). Si falta o
  está dañado, `desbloqueado()` es falso y Super Sonic no aparece, aunque la partida lo tenga.
- `supersonic.dat` lo hace el instalador (`Hoja.cs`): `supersonic.receta` dice de qué píxel de la hoja de Joe T.E., o del
  cuadro de Sonic de la ROM, sale cada píxel. La hoja se reconoce por sus píxeles, así que vale en GIF o en PNG.
- El retrato es el de Sonic pasado por `dorado()`, que cambia los azules por oro. Cometa, anillo y destello son propios
  (`supersonic_efectos.h`).
- Golpes: los guiones de Sonic; `cambios()` sólo le da más velocidad. Habilidades: `propios()` tiene sus
  guiones completos (21/24 Shot, 27/30 Pow, 33/36 Set, tierra/aire), que se copian a RAM.
- Proyectiles: usa los efectos 57 y 63 (Tails), 40 (trampa de Sonic) y 36 (estela), pero `efecto()` cambia
  sus dibujos sólo si el dueño es Super Sonic. El anillo usa los colores 5-8 de la paleta 9, que están libres.
- Panel de habilidades: `panel_guion()` y `panel_figura()` ponen sus guiones, dibujos y paleta.
- Pantalla de resultados: usa la misma copia que el panel (`08020440`), pero sin jugador local (`0x03001380` = 0xFF).
  `panel_figura()` reconoce a Super Sonic por la paleta dorada de su puesto (paletas 8 a 11).
- El juego convierte en Phi a los personajes repetidos; `repetidos()` evita que Sonic y Super Sonic
  cuenten como el mismo.

## Super Sonic: guiones modificados

`cambios()` en `src/supersonic.cpp` cambia velocidad y tope de los guiones 1, 2 y 4. Una orden que el guión ya da en ese
instante se cambia **en su sitio**: el del impulso (4) empieza por `0xFF`, que borra velocidad y tope, y si la orden va
antes el impulso se queda en velocidad 0 y sin límite (tope 32767).

## Aspecto del instalador

`release/instalador/Estilo.cs` dibuja con GDI+ el marco dentado, la pared de bloques, los cuadros azules, los botones y las
letras con borde. Imita el estilo de los menús del juego sin usar ningún dibujo, logotipo ni letra suya; mantenerlo así.
`SonicBattle.exe --pagina <n> <imagen.png> [idioma] [segundo]` guarda una página en imagen para revisarla.

## Rendimiento

- El motor se compila con el perfil `release` (`GBARECOMP_BUILD_PROFILE`): `-O3` y sin registros de depuración. El código
  traducido sigue en `-O1` (`OPT_TRADUCIDO`), que es lo que usa el instalador.
- `fondo_tramo()` en `panoramico.cpp` dice cuántas columnas seguidas tienen la misma respuesta que `fondo_x()`, y así no se
  pregunta por píxel. Si se cambia `fondo_x()`, hay que revisarla.
- El motor graba repeticiones de diagnóstico en `diagnostics\` de serie; aquí va apagado. `GBARECOMP_DIAGNOSTICS=1` lo enciende.

## Release e instalador
- Idioma inicial: el instalador lo apunta en `instalacion.json`. Con una partida nueva o al borrar los datos, el juego pone los
  valores de fábrica (`080215A8`, inglés) y la guarda (`080217D0`); `guardar_nueva()` (`opciones.cpp`) cambia ahí el idioma.
- El ejecutable lleva código traducido de la ROM, así que no se publica: `release/` hace un kit con el motor ya compilado,
  el traductor y un Clang recortado, y el instalador traduce, compila y enlaza en el PC del jugador. Ver `release/README.md`.
- El traductor no abre rutas con letras fuera de ASCII: el instalador le da rutas relativas.
