#include "dialogos.h"

#include <cstring>

#include "mod_function_hooks.h"
#include "runtime.h"
#include "runtime_arm.h"

// El modo historia ejecuta un guion por ordenes: cada caja de texto (08046BC4) es una orden que
// espera a que el jugador la cierre, y cada eleccion es otra orden distinta. Al pulsar el boton se
// cierran solas todas las cajas de la escena y el resto (gestos, entradas, fundidos) se acelera,
// hasta que la escena termina o hasta el texto que precede a una eleccion, que se muestra entero.
namespace {
using u8 = std::uint8_t; using u16 = std::uint16_t; using u32 = std::uint32_t;
constexpr u32 kPrincipal = 0x03002030, kHistoria = 0x08041459, kFundido = 0x080412DD;
constexpr u32 kEstado = 0x03005448;     // marcas de la escena
constexpr u16 kEscena = 2;              // hay un guion en marcha
constexpr u32 kGuion = 0x03000248, kPosicion = 0x0300024C;
constexpr u8 kEleccion = 0x9C;
constexpr const char* id = "dialogos";
bool saltando = false, antes = false;

bool en_escena(const u8* ram) {
    u32 f; u16 marcas;
    std::memcpy(&f, ram + (kPrincipal & 0x7FFF), 4);
    std::memcpy(&marcas, ram + (kEstado & 0x7FFF), 2);
    return (f == kHistoria || f == kFundido) && (marcas & kEscena);
}
int caja(u32, int, ArmCpuState* cpu) {
    if (!saltando) return 0;
    const u8 siguiente = bus_read_u8(bus_read_u32(kGuion) + bus_read_u16(kPosicion));
    if ((siguiente & 0xFE) == kEleccion) { saltando = false; return 0; }
    const u32 c = cpu->R[0];
    bus_write_u8(c + 0x1B, 0xFF);                       // texto terminado
    bus_write_u16(c + 0x28, 0);                         // sin espera
    bus_write_u8(c + 3, bus_read_u8(c + 3) | 0x80);     // se cierra sola
    return 0;
}
}  // namespace

void dialogos_cuadro(u32 acciones, const u8* ram) {
    if (!gba_mod_function_hook_enabled(id)) gba_mod_set_function_hook_enabled(id, 1);
    const bool ahora = acciones & 4;
    if (!ram || !en_escena(ram)) saltando = false;
    else if (ahora && !antes) saltando = true;
    antes = ahora;
    gbarecomp::request_fast_forward(saltando);
}
void activar_dialogos() { gba_mod_register_function_entry_plugin(id, 0x08046BC4, 1, caja); }
