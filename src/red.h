#pragma once
// Jugar contra otro aparato de la misma red, buscandolo desde la rueda de modos. Los dos que buscan se encuentran
// solos; uno pone su partida guardada y sus ajustes, y los dos abren otra vez el juego ya conectados (lockstep.h del
// motor). Un telefono encuentra telefonos y PC; un PC, solo telefonos.
enum class Red { Parada, Buscando, Lista, OtraVersion, SinRed };
Red red_estado();
void red_buscar(int idioma);   // el del juego: 0 japones, 1 ingles, 2 frances, 3 aleman, 4 espanol, 5 italiano
void red_parar();
bool red_entrar();             // con la partida lista: prepara el juego conectado. Despues hay que cerrar este
void red_al_terminar();        // Windows, al arrancar conectado: cuando acabe, aviso y vuelta al juego normal
