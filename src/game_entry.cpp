#include "game_entry.h"
#include "red.h"
#include "panoramico.h"

namespace {
#ifdef PRUEBA_TECNICA
constexpr const char* kName = "Prueba tecnica";
constexpr const char* kSave = "saves/prueba.sav";
#else
constexpr const char* kName = "Sonic Battle";
constexpr const char* kSave = "saves/sonic_battle_usa.sav";
#endif

// Los fondos afines (el suelo de las arenas) admiten muestreo mas fino.
bool alta_resolucion(int, int) { return true; }

// Controles de serie. El juego los copia en controls.ini, que se puede editar.
constexpr const char* kControles = R"INI(; Controles de Sonic Battle. Cambia lo que quieras y vuelve a abrir el juego.
; Varias teclas o botones por accion, separados por comas; "none" la deja vacia.
; Borra este archivo para recuperar los controles de serie.
;
; a = saltar y aceptar     b = atacar y cancelar    r = ataque especial
; l = cubrirse; mantenido, recuperar vida           start = pausa

[keyboard]
; Mano izquierda en WASD y derecha en JKL, o flechas con ZXCV.
up = W, Up
down = S, Down
left = A, Left
right = D, Right
a = K, Space, X
b = J, Z
r = L, C
l = I, Left Ctrl, V
start = Return
select = Backspace
fast_forward = Tab
; Girar la camara alrededor de tu personaje en los combates.
camera_left = Q
camera_right = E
; Saltar la conversacion de la historia (se para si hay que elegir).
skip_dialogue = O

[gamepad]
; Nombres del mando de Xbox. LB/RB = leftshoulder/rightshoulder,
; LT/RT = lefttrigger+/righttrigger+, Ver = back, Menu = start.
up = dpup, lefty-
down = dpdown, lefty+
left = dpleft, leftx-
right = dpright, leftx+
a = a
b = x, b
r = y, rightshoulder, righttrigger+
l = leftshoulder, lefttrigger+
start = start
select = back
fast_forward = none
camera_left = rightx-
camera_right = rightx+
skip_dialogue = y
)INI";

void configure(gbarecomp::RunOptions& options, bool) {
    red_al_terminar();
    options.builtin_game_name = kName;
    options.builtin_rom_sha1 = GAME_ROM_SHA1;
    // Experimental: arranca con los servicios nativos del motor, sin archivo de BIOS.
    options.bios_free_supported = true;
    options.launcher_region = "USA";
    options.launcher_save_path = kSave;
    options.high_resolution_affine_provider = alta_resolucion;
    // Pantalla completa sin bordes y resolucion del monitor (parches/pantalla.patch).
    options.monitor_resolution = true;
    // Primero, imagen original 240x160. Las mejoras van despues.
    activar_panoramico(options);
    options.launcher_expose_adaptive_view = false;
    options.controls_file = kControles;
    // El motor graba de serie todas las partidas para depurar: varios MB por minuto en diagnostics.
    options.diagnostic_replay_default = false;
}
}  // namespace

gbarecomp::GameEntry gbarecomp::game_entry() {
    gbarecomp::GameEntry entry{};
    entry.configure = configure;
    return entry;
}
