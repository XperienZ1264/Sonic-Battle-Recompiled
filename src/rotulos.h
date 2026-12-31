#pragma once
#include <cstdint>
#include <vector>
// Rotulos dibujados de los menus, recreados en el idioma elegido.
void activar_rotulos();
void rotulos_cuadro();
void rotulos_combate();   // una vez por fotograma de combate
void rotulos_mina(int idioma);    // rehace los dibujos con letras de Mine Hunt, recien cargado
void rotulos_mina_cuadro();
std::vector<std::uint8_t> rotulo_jugador(int cual);   // "JUGADOR 1" o "2": 64x32, colores 1 a 5
