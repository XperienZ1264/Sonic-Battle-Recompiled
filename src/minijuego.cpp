// Mine Hunt no es parte del programa principal: el cartucho lo descomprime en 0x02000000 y reinicia
// la consola para arrancarlo. Aqui se cambia a su version traducida (mine_*, generada al compilar)
// y, al volver a la ROM, se recupera la del cartucho.
// El original no tenia salida (se apagaba la consola): se sale con EXIT, que ocupa el sitio de COPY
// (enviar el juego a otra GBA por cable), con B en el titulo o con START+SELECT en cualquier momento.
#include "minijuego.h"
#include "rotulos.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "sha1.h"
#include "bios_hle.h"
#include "gba_ppu.h"
#include "mod_function_hooks.h"
#include "multiboot_client.h"
#include "native_program.h"
#include "runtime_arm.h"

extern "C" const RuntimeNativeProgram mine_kNativeProgram;

namespace {
constexpr std::uint32_t kBase = 0x02000000, kTam = 0x29C0C;
bool g_activo = false;

void reinicio(std::uint32_t entrada) {
    g_activo = false;
    if (entrada == kBase) {
        std::vector<std::uint8_t> imagen(kTam);
        for (std::uint32_t i = 0; i < kTam; ++i) imagen[i] = bus_read_u8(kBase + i);
        // El cartucho deja aqui el idioma, la semilla y dos marcas; lo demas debe ser identico al traducido.
        for (std::uint32_t i = 0xC8; i < 0xE4; ++i) imagen[i] = 0;
        const std::string sha = gba::sha1(imagen.data(), imagen.size()).hex();
        if (const auto cliente = runtime_prepare_multiboot_client(&mine_kNativeProgram, std::move(imagen), sha.c_str())) {
            runtime_select_multiboot_client(cliente);
            g_activo = true;
            rotulos_mina(bus_read_u8(kBase + 0xC8));
            return;
        }
        std::fprintf(stderr, "[minijuego] programa desconocido en EWRAM\n");
    }
    runtime_select_cartridge_program();
}

constexpr const char* id = "minijuego";
constexpr std::uint32_t kEstado = 0x03002030;    // rutina de la pantalla actual del cartucho
bool g_volver = false;

int volver(ArmCpuState* cpu) {
    cpu->R[15] = cpu->R[14] & ~1u;
    runtime_call_should_return(cpu->R[15]);
    return 1;
}
int salir() {
    g_volver = true;
    gba::bios_hle_restart_cartridge();
    gba::g_ws_forced_blank_level = 0;            // en negro mientras arranca, no en blanco
    return 1;
}
int por_cuadro(std::uint32_t, int, ArmCpuState* cpu) {
    rotulos_mina_cuadro();
    const int teclas = bus_read_u16(0x03004D40);
    if ((teclas & 0xC) == 0xC) return salir();
    if (teclas != 0x304) return 0;               // L+R+SELECT dormia la consola: aqui no tiene sentido
    cpu->R[0] = 0;
    return volver(cpu);
}
int copiar(std::uint32_t, int, ArmCpuState*) { return salir(); }

// "EXIT" en el hueco de "COPY". La T y los adornos de los lados se toman de "START".
void pintar_salir() {
    constexpr std::uint32_t kStart = 0x06011000, kCopy = 0x06011400;
    std::uint32_t suma = 0;
    for (std::uint32_t i = 0; i < 1024; i += 4) suma = suma * 31 + bus_read_u32(kCopy + i);
    if (suma != 0x9A35DCF6u) return;
    static constexpr const char* kLetras[12] = {
        "44444444444444.4444444444", "41111111411114.4111141114", "4111111141111444111141114",
        "4111111144111141111441114", "4111444444411111114441114", "422222224.442222244.42224",
        "411111114.441111144.41114", "4222444444422222224442224", "4222222244222242222442224",
        "4222222242222444222242224", "42222222422224.4222242224", "44444444444444.4444444444"};
    std::uint8_t p[32][64] = {};
    const auto lugar = [](int x, int y) { return std::uint32_t((y / 8 * 8 + x / 8) * 32 + y % 8 * 4 + x % 8 / 2); };
    const auto leer = [&](int x, int y) { return std::uint8_t(bus_read_u8(kStart + lugar(x, y)) >> (x % 2 * 4) & 15); };
    for (int y = 0; y < 32; ++y) for (int x = 46; x < 64; ++x) p[y][x - 4] = leer(x, y);
    for (int y = 4; y < 13; ++y)
        for (int x = 16 - y; x < 18; ++x) p[y][x] = y == 12 ? 4 : x == 16 - y || x == 17 ? 6 : 5;
    for (int y = 0; y < 12; ++y)
        for (int x = 0; x < 25; ++x)
            if (kLetras[y][x] != '.') p[y + 2][x + 18] = std::uint8_t(kLetras[y][x] - '0');
    for (int y = 0; y < 32; ++y)
        for (int x = 0; x < 64; x += 4)
            bus_write_u16(kCopy + lugar(x, y), std::uint16_t(p[y][x] | p[y][x + 1] << 4 | p[y][x + 2] << 8 | p[y][x + 3] << 12));
}
int titulo_entra(std::uint32_t, int, ArmCpuState*) { pintar_salir(); return 0; }
int titulo(std::uint32_t, int, ArmCpuState*) {
    pintar_salir();
    return bus_read_u16(0x03004D44) & 2 ? salir() : 0;
}
// De vuelta en el cartucho: en vez de los logotipos, directo al menu de modos con Minijuegos elegido.
int arranque(std::uint32_t, int, ArmCpuState* cpu) {
    if (!g_volver) return 0;
    for (std::uint32_t i = 0; i < 0x400; i += 4) bus_write_u32(0x05000000 + i, 0);   // el fondo blanco de los logotipos
    bus_write_u32(kEstado, 0x0803E6E9);
    return volver(cpu);
}
int modos(std::uint32_t, int, ArmCpuState*) {
    if (g_volver) bus_write_u32(0x03005264, 4);
    g_volver = false;
    gba::g_ws_forced_blank_level = 0xFF;
    return 0;
}
}  // namespace

bool en_minijuego() { return g_activo; }
void minijuego_cuadro() {
    if (!gba_mod_function_hook_enabled(id)) gba_mod_set_function_hook_enabled(id, 1);
}
void activar_minijuego() {
    g_runtime_soft_reset_hook = reinicio;
    gba_mod_register_function_entry_plugin(id, 0x02000470, 1, por_cuadro);
    gba_mod_register_function_entry_plugin(id, 0x020005E8, 1, titulo_entra);
    gba_mod_register_function_entry_plugin(id, 0x0200053C, 1, titulo);
    gba_mod_register_function_entry_plugin(id, 0x0200166C, 1, copiar);
    gba_mod_register_function_entry_plugin(id, 0x080006EC, 1, arranque);
    gba_mod_register_function_entry_plugin(id, 0x08039E20, 1, modos);
}
