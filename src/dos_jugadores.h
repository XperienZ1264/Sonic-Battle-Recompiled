#pragma once
#include <cstdint>
// Dos jugadores en la misma pantalla: cada uno con su teclado o su mando.
void activar_dos_jugadores();
void dos_jugadores_cuadro(const std::uint8_t* iwram, int extra);

bool dos_jugadores();               // el modo esta elegido
bool dos_jugadores_en_red();        // el otro juega desde otro telefono
bool dos_jugadores_camaras();       // dos telefonos: cada uno ve con su propia camara
bool dos_jugadores_hay_mandos();    // hay al menos dos aparatos
void dos_jugadores_elegir(bool si); // al pulsar A en la rueda de modos
// Seleccion de personaje: solo dos casillas y sin "OFF".
void dos_jugadores_casillas(std::uint32_t objeto);
void dos_jugadores_cursor(std::uint32_t casilla);
