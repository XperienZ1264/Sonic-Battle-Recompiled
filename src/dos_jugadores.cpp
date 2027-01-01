// Dos jugadores en la misma pantalla.
//
// El juego solo sabe de un jugador local; el otro humano ocupa la casilla 1, sin inteligencia
// artificial, y sus botones entran por el campo donde la maquina escribe los suyos. Los paneles de
// habilidades siempre son del jugador local, asi que ese papel se presta al segundo mientras elige.
#include "dos_jugadores.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "mod_function_hooks.h"
#include "runtime.h"
#include "runtime_arm.h"
#include "trigono.h"
#include "rotulos.h"
#include "supersonic.h"

namespace {
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;

constexpr const char* id = "dos_jugadores";
constexpr u32 kEstado = 0x03002030, kLocal = 0x03001380, kLuchador = 0x03001C40, kFicha = 0xFC;
constexpr u32 kCursor = 0x0300524C, kPanel = 0x030030D0;
constexpr u32 kPanelInicio = 0x0801A899, kCombate = 0x0801B395, kPausa = 0x0801BCAD, kAPausa = 0x0801C8F1,
              kDePausa = 0x0801C911, kSeleccion = 0x08029BA1;
constexpr u16 kStart = 8, kSelect = 4;

bool doble = false;
const u8* ram = nullptr;
int primero = 0;          // aparato del jugador 1; los demas son del 2
int aparatos = 0;         // cuantos habia al empezar
int casilla = 0;
u16 teclas[2] = {}, toques = 0;   // botones de cada jugador, 1 = pulsado; los del 2 desde la ultima vuelta
int perdido = 0;          // se ha desconectado un mando en pleno combate: cuadros con START pulsado

u32 dato32(u32 dir) { u32 v = 0; for (int i = 3; i >= 0; --i) v = v << 8 | ram[(dir & 0x7FFF) + u32(i)]; return v; }

int volver(ArmCpuState* cpu) {
    const u32 pc = cpu->R[14] & ~1u;
    runtime_call_should_return(pc);
    cpu->R[15] = pc;
    return 1;
}
// Llama a una rutina del juego y sigue despues en `luego`, que tiene que tener gancho.
int llamar(ArmCpuState* cpu, u32 rutina, u32 argumento, u32 luego) {
    cpu->R[0] = argumento;
    cpu->R[14] = luego | 1;
    cpu->R[15] = rutina;
    return 1;
}
u32 ficha(u32 j) { return kLuchador + j * kFicha; }
int con_signo(u32 dir) { return std::int16_t(bus_read_u16(dir)); }
bool caido(u32 j) { return (bus_read_u16(ficha(j) + 0x14) | 1) == 0xFF; }

// ---- Reparto de teclado y mandos ---------------------------------------------------------------

std::uint16_t repartir(const gbarecomp::HostDevices& d, std::uint16_t juntas) {
    if (!doble || !ram) return juntas;
    u16 uno = primero < d.count ? d.keys[primero] : 0x3FF, dos = 0x3FF;
    for (int i = 0; i < d.count; ++i) if (i != primero) dos &= d.keys[i];
    teclas[0] = u16(~uno & 0x3FF);
    teclas[1] = u16(~dos & 0x3FF);
    toques |= teclas[1];
    const u32 estado = dato32(kEstado);
    if (estado == kSeleccion) return casilla == 1 ? dos : uno;
    if (estado != kPanelInicio && estado != kCombate) return juntas;
    if (d.connected < aparatos) perdido = 4;
    aparatos = d.connected;
    u16 local = dato32(kLocal) == 1 ? dos : uno;
    if (estado == kCombate) {
        // Cualquiera de los dos puede parar el combate, y perder un mando tambien lo para.
        local &= u16(~((teclas[0] | teclas[1]) & kStart));
        if (perdido) { local &= u16(~kStart); --perdido; }
    }
    return local;
}

// Botones del que no es el local, justo antes de que el juego los reparta entre los luchadores.
int botones(u32, int, ArmCpuState* cpu) {
    if (!doble) return 0;
    const u32 local = cpu->R[0] & 0xFF;
    if (local > 1) return 0;
    const u16 suyas = local == 0 ? u16(teclas[1] | toques) : teclas[0];
    toques = 0;
    bus_write_u16(ficha(1 - local) + 0xC8, suyas & u16(~(kStart | kSelect)));
    return 0;
}

// ---- Paneles de habilidades --------------------------------------------------------------------

// Panel del principio: elige el 1, se vuelve a abrir para el 2 y entonces sigue el juego.
int panel_inicio(u32, int, ArmCpuState* cpu) {
    static bool abriendo = false;
    if (!doble) return 0;
    if (abriendo) {
        abriendo = false;
        cpu->R[0] = 0;
        cpu->R[15] = 0x0801A8B6;
        // La instruccion que se salta es "lsls r0, r0, #0x18", con cero en los dos casos.
        return 1;
    }
    if (!(cpu->R[0] & 0xFF)) return 0;
    if (bus_read_u8(0x03003D98)) return 0;                  // ya se esta cerrando
    if (bus_read_u32(kLocal) == 0) {
        bus_write_u32(kLocal, 1);
        abriendo = true;
        return llamar(cpu, 0x08012B98, 0x0A, 0x0801A8B4);
    }
    bus_write_u32(kLocal, 0);
    return 0;
}

// Al empezar cada vuelta del combate se decide quien es el local: el que ha caido, para que elija.
int turno(u32, int, ArmCpuState*) {
    if (!doble) return 0;
    const u32 local = bus_read_u32(kLocal);
    if (local > 1 || caido(local)) return 0;
    const u32 nuevo = caido(1) && !caido(0) ? 1 : 0;
    if (nuevo != local) bus_write_u32(kLocal, nuevo);
    if (caido(nuevo) && nuevo != local) bus_write_u16(0x03001620 + 0x82, 0);
    return 0;
}
// El panel solo se prepara al caer el luchador; si entonces elegia el otro, se prepara ahora.
int panel_caido(u32, int, ArmCpuState* cpu) {
    static bool abriendo = false;
    if (!doble) return 0;
    if (abriendo) { abriendo = false; return 0; }
    if (bus_read_u8(kPanel) == 0x0B) return 0;
    abriendo = true;
    return llamar(cpu, 0x08012B98, 0x0B, 0x0801BAB2);
}
// El marcador se carga con el personaje del local: siempre es el jugador 1.
int marcador(u32, int, ArmCpuState* cpu) {
    if (doble && (cpu->R[0] & 0xFF) == 0x1E) bus_write_u32(kLocal, 0);
    return 0;
}

// ---- Marcador del jugador 2 y rotulo de quien elige --------------------------------------------
// Las casillas 2 y 3 estan vacias, asi que sus 72 teselas y su paleta quedan libres.
constexpr u32 kObj = 0x06010000, kMias = 0x48, kPaletaObj = 0x05000200, kBanco = 2;
constexpr u32 kLista = 0x030033E0, kCuantos = 0x030017CC;
constexpr u32 kPlaca = 0x08322054, kPlacaDos = 0x08324854;

struct Dibujo {
    int w, h;
    std::vector<u8> p;
    Dibujo(int ancho, int alto) : w(ancho), h(alto), p(size_t(ancho * alto)) {}
    u8& en(int x, int y) { return p[size_t(y * w + x)]; }
    // `x0` y `w0` recortan una pieza de sprite: teselas seguidas, por filas.
    void leer(u32 dir, int x0, int w0) {
        for (int y = 0; y < h; ++y) for (int x = 0; x < w0; ++x)
            en(x0 + x, y) = bus_read_u8(dir + u32((y / 8 * (w0 / 8) + x / 8) * 32 + y % 8 * 4 + x % 8 / 2)) >> (x % 2 * 4) & 15;
    }
    void escribir(u32 dir, int x0, int w0) {
        for (int t = 0; t < w0 / 8 * (h / 8); ++t) for (int y = 0; y < 8; ++y) {
            u32 f = 0;
            for (int x = 0; x < 8; ++x) f |= u32(en(x0 + t % (w0 / 8) * 8 + x, t / (w0 / 8) * 8 + y)) << (x * 4);
            bus_write_u32(dir + u32(t * 32 + y * 4), f);
        }
    }
    void espejo() { for (int y = 0; y < h; ++y) std::reverse(p.begin() + y * w, p.begin() + (y + 1) * w); }
};

// La placa del 1 vista en un espejo, con el nombre del 2 puesto otra vez del derecho.
void preparar_placa(bool super) {
    constexpr int kFila = 16, kAlto = 5, kCaja = 38;
    Dibujo d(128, 32), punta(32, 16);
    d.leer(kPlaca + bus_read_u8(ficha(1) + 0xC4) * 0x400, 0, 64);
    d.leer(kPlacaDos, 64, 64);
    std::vector<std::array<bool, kAlto>> nombre;
    for (int x = 3; x < kCaja; ++x) {
        std::array<bool, kAlto> c{};
        for (int y = 0; y < kAlto; ++y) { c[size_t(y)] = d.en(x, kFila + y) == 1; if (c[size_t(y)]) d.en(x, kFila + y) = 2; }
        nombre.push_back(c);
    }
    const std::array<bool, kAlto> vacia{}, punto{false, false, false, false, true};
    if (super) {   // "SONIC" -> "S.SONIC"
        std::vector<std::array<bool, kAlto>> delante(nombre.begin(), nombre.begin() + 4);
        delante.push_back(punto); delante.push_back(vacia);
        nombre.insert(nombre.begin(), delante.begin(), delante.end());
    }
    while (!nombre.empty() && nombre.back() == vacia) nombre.pop_back();
    d.espejo();
    const int x0 = 128 - 3 - int(nombre.size());
    for (size_t x = 0; x < nombre.size(); ++x) for (int y = 0; y < kAlto; ++y) if (nombre[x][size_t(y)]) d.en(x0 + int(x), kFila + y) = 1;
    d.escribir(kObj + kMias * 32, 0, 64);
    d.escribir(kObj + (kMias + 32) * 32, 64, 64);
    punta.leer(kObj + 0x340 * 32, 0, 32);
    punta.espejo();
    punta.escribir(kObj + (kMias + 64) * 32, 0, 32);
}

enum class Puesto { Nada, Placa, Rotulo1, Rotulo2 };
Puesto puesto = Puesto::Nada;
u32 clave = 0;      // con que se hizo el dibujo que hay
u32 huella() { u32 h = 0; for (u32 t : {8u, 17u, 26u, 40u, 49u}) for (u32 f : {4u, 16u}) h = h * 31 + bus_read_u32(kObj + (kMias + t) * 32 + f); return h; }

void anotar(int x, int y, u32 tesela, const u8* resto) {
    const u32 n = bus_read_u8(kCuantos), sitio = kLista + n * 16;
    if (n >= 100) return;
    bus_write_u16(sitio, u16(x)); bus_write_u16(sitio + 2, u16(y)); bus_write_u16(sitio + 4, 0); bus_write_u16(sitio + 6, 0xC8);
    bus_write_u16(sitio + 8, u16(tesela)); bus_write_u16(sitio + 10, 0);
    bus_write_u8(sitio + 12, kBanco); bus_write_u8(sitio + 13, resto[1]); bus_write_u16(sitio + 14, 0);
    bus_write_u8(kCuantos, u8(n + 1));
}

// Justo antes de que el juego ordene los sprites de la vuelta, con el marcador ya anotado.
int anadir(u32, int, ArmCpuState*) {
    if (!doble) return 0;
    const u32 estado = bus_read_u32(kEstado), modo = bus_read_u8(kPanel);
    const u32 local = bus_read_u32(kLocal) & 1;
    const bool lucha = estado == kCombate && modo == 0x1E, panel = (estado == kPanelInicio && modo == 0x0A) || (estado == kCombate && modo == 0x0B);
    if (!lucha && !panel) { puesto = Puesto::Nada; return 0; }
    const Puesto quiero = lucha ? Puesto::Placa : local ? Puesto::Rotulo2 : Puesto::Rotulo1;
    if (puesto != quiero || clave != huella()) {
        if (lucha) preparar_placa(supersonic_es(1));
        else {
            const auto t = rotulo_jugador(int(local));
            for (u32 b = 0; b < t.size(); b += 4) bus_write_u32(kObj + kMias * 32 + b, t[b] | t[b + 1] << 8 | t[b + 2] << 16 | u32(t[b + 3]) << 24);
        }
        puesto = quiero; clave = huella();
    }
    if (panel) {
        // Azul para el 1 y rojo para el 2.
        static constexpr u16 kTonos[2][6] = {{0, 0x7FFF, 0x7F9A, 0x7E8C, 0x0000, 0x5D03}, {0, 0x7FFF, 0x6F7F, 0x25BF, 0x0000, 0x14D6}};
        for (u32 c = 0; c < 6; ++c) bus_write_u16(kPaletaObj + kBanco * 32 + c * 2, kTonos[local][c]);
        const u8 resto[2] = {0, 0x75};
        anotar(0, 31, kMias, resto);
        return 0;
    }
    for (u32 c = 0; c < 32; c += 4) bus_write_u32(kPaletaObj + kBanco * 32 + c, bus_read_u32(kPaletaObj + 14 * 32 + c));
    const u32 n = bus_read_u8(kCuantos);
    const int vida = con_signo(ficha(1) + 0xC2) - con_signo(ficha(0) + 0xC2), carga = int(bus_read_u8(ficha(1) + 0x94)) - int(bus_read_u8(ficha(0) + 0x94));
    for (u32 i = 0; i < n; ++i) {
        const u32 sitio = kLista + i * 16, tesela = bus_read_u16(sitio + 8);
        const int y = con_signo(sitio + 2);
        // El cronometro iba donde ahora esta la barra: baja al hueco de los marcadores 3 y 4.
        if (y < 40 && y > -40 && tesela >= 0x394 && tesela < 0x400) { bus_write_u16(sitio + 2, u16(y + 136)); continue; }
        if (bus_read_u8(sitio + 12) != 14 || tesela < 0x340 || tesela >= 0x394 || y > 24) continue;
        const u8 resto[2] = {14, bus_read_u8(sitio + 13)};
        const bool ancha = tesela == 0x354 || tesela == 0x374;
        int x = con_signo(sitio);
        if (tesela == 0x340 || tesela == 0x344) x += vida;
        else if (tesela == 0x348) x += carga;
        anotar(240 - x - (ancha ? 64 : 32), y, tesela == 0x354 ? kMias + 32 : tesela == 0x374 ? kMias : tesela == 0x340 ? kMias + 64 : tesela, resto);
    }
    return 0;
}

// Nombres de las casillas en la seleccion: "J1" y "J2" en vez del nombre de la partida y "COM".
int nombres(u32, int, ArmCpuState*) {
    if (!doble) return 0;
    static constexpr char kLetra[6] = {'P', 'P', 'J', 'S', 'J', 'G'};
    const u32 idioma = bus_read_u8(0x03002187);
    for (u32 j = 0; j < 4; ++j) {
        const u32 p = 0x03005200 + j * 16;
        bus_write_u16(p, j < 2 ? u16(0x8A + kLetra[idioma < 6 ? idioma : 1] - 'A') : u16(0xFFFE));
        if (j < 2) { bus_write_u16(p + 2, u16(0x80 + j + 1)); bus_write_u16(p + 4, 0xFFFE); }
    }
    return 0;
}

// ---- Camara ------------------------------------------------------------------------------------

constexpr double kLejos = 0xF0;   // lo mas que se aleja la vista
int margen = 95;                  // pixeles utiles a cada lado del centro

// Separacion entre los dos, a lo ancho y a lo hondo de la vista.
struct Separacion { double ancho, hondo; };
Separacion separacion(const int (&p)[2][2]) {
    const double ang = con_signo(0x03001B08) * 3.14159265358979 / 4096, dx = p[1][0] - p[0][0], dy = p[1][1] - p[0][1];
    return {std::abs(dx * trigono::coseno(ang) - dy * trigono::seno(ang)), std::abs(dx * trigono::seno(ang) + dy * trigono::coseno(ang))};
}

// Quien se iria de la pantalla con la vista ya en su tope se queda donde estaba.
void sujetar() {
    static int antes[2][2];
    static bool valen = false;
    int p[2][2];
    for (u32 j = 0; j < 2; ++j) for (u32 c = 0; c < 2; ++c) p[j][c] = con_signo(ficha(j) + c * 2);
    bool salto = !valen || caido(0) || caido(1);
    for (int j = 0; j < 2; ++j) salto |= (p[j][0] - antes[j][0]) * (p[j][0] - antes[j][0]) + (p[j][1] - antes[j][1]) * (p[j][1] - antes[j][1]) > 600 * 600;
    if (!salto) {
        const double tope_ancho = 2 * 8192 * (margen + 8) / kLejos, tope_hondo = 2 * 16384 * 40 / kLejos;
        for (int j = 0; j < 2; ++j) {
            int sin_el[2][2];
            std::memcpy(sin_el, p, sizeof p);
            std::memcpy(sin_el[j], antes[j], sizeof p[j]);
            const Separacion con = separacion(p), sin = separacion(sin_el);
            if ((con.ancho > tope_ancho && con.ancho > sin.ancho) || (con.hondo > tope_hondo && con.hondo > sin.hondo)) {
                std::memcpy(p[j], antes[j], sizeof p[j]);
                for (u32 c = 0; c < 2; ++c) bus_write_u16(ficha(u32(j)) + c * 2, u16(p[j][c]));
            }
        }
    }
    std::memcpy(antes, p, sizeof p);
    valen = !caido(0) && !caido(1);
}

// Dos telefonos: cada uno con su camara. El juego ya lo sabe hacer, porque por cable cada consola tenia la
// suya: guarda una orientacion por luchador, que es la que da sentido a sus direcciones, y esta rutina
// coloca la vista del que se le pida. Las orientaciones son parte de la partida y cambian igual en los dos
// telefonos; la vista es solo de cada uno.
int giros[2] = {};
bool separadas = false;   // ya hubo camaras distintas: la memoria de dibujo deja de ser igual

// Huella que se compara entre los dos telefonos. Con camaras distintas solo cuenta la partida: los dos
// luchadores, sin su sitio en la pantalla (0xC a 0xF) ni su dibujo (0xA0 a 0xA5), y el estado del juego.
u32 huella_partida(const u8* iwram, const u8* ewram) {
    u32 h = 2166136261u;
    const auto suma = [&h](const u8* p, u32 n) { for (u32 i = 0; i + 4 <= n; i += 4) { u32 w; std::memcpy(&w, p + i, 4); h = (h ^ w) * 16777619u; h ^= h >> 15; } };
    if (!separadas) { suma(iwram, 0x8000); suma(ewram, 0x40000); return h; }
    for (u32 j = 0; j < 2; ++j) {
        const u8* f = iwram + (ficha(j) & 0x7FFF);
        suma(f, 0xC); suma(f + 0x10, 0x90); suma(f + 0xA8, kFicha - 0xA8);
    }
    suma(iwram + (kEstado & 0x7FFF), 4); suma(iwram + (kLocal & 0x7FFF), 4);
    return h;
}
int camara_propia(u32, int, ArmCpuState* cpu) {
    static bool otra_vez = false;
    if (!dos_jugadores_camaras() || (cpu->R[0] & 0xFF) > 1) return 0;
    if (otra_vez) { otra_vez = false; return 0; }
    constexpr int vuelta[4] = {0, 2, 1, 3};   // 0, 180, 90 y 270 grados
    for (u32 j = 0; j < 2; ++j) {
        const u8 lado = bus_read_u8(ficha(j) + 0x9F);
        if (giros[j] && lado < 4) bus_write_u8(ficha(j) + 0x9F, u8(vuelta[(vuelta[lado] + giros[j]) & 3]));
        giros[j] = 0;
    }
    otra_vez = separadas = true;
    cpu->R[0] = gbarecomp::host_devices().self == primero ? 0 : 1;   // el dueno de este telefono
    cpu->R[15] = 0x0801A04C;
    return 1;
}
// Hacia donde mira cada luchador (0 izquierda, 1 derecha) sale del cuadrante de la camara, pero tambien cuenta
// para los golpes. La partida usa la orientacion de cada uno, igual en los dos telefonos, y solo mientras se
// dibuja se cambia por lo que se ve desde la camara de este.
int mia() { return gbarecomp::host_devices().self == primero ? 0 : 1; }
template <int Donde> int cuadrante(u32 pc, int, ArmCpuState* cpu) {
    if (!dos_jugadores_camaras()) return 0;
    if constexpr (Donde == 0) cpu->R[0] = bus_read_u8(ficha(cpu->R[8] & 3) + 0x9F);        // ldrb r0, [r0]
    else if constexpr (Donde == 1) cpu->R[0] = bus_read_u8(cpu->R[2] + 0x9F);
    else cpu->R[1] = bus_read_u8(cpu->R[2] - 0x24 + 0x9F);                                  // ldrb r1, [r0]
    cpu->R[15] = (pc & ~1u) + 2;
    return 1;
}
bool cambiadas = false;
u8 miran[2], ven[2] = {};
int antes_de_dibujar(u32, int, ArmCpuState*) {
    if (!dos_jugadores_camaras()) return 0;
    const u32 yo = u32(mia());
    const u8 vista = bus_read_u8(ficha(yo) + 0x9F);
    for (u32 j = 0; j < 2; ++j) {
        const u8 suya = bus_read_u8(ficha(j) + 0x9F), rumbo = bus_read_u8(ficha(j) + 0x24);   // rumbo: teclado numerico
        miran[j] = bus_read_u8(ficha(j) + 0x10);
        if (suya == vista) ven[j] = miran[j];
        else if ((suya ^ vista) == 1) ven[j] = miran[j] ^ 1;   // de frente
        else if (rumbo >= 1 && rumbo <= 9) {                   // de lado
            const int x = (rumbo - 1) % 3 - 1, y = (rumbo - 1) / 3 - 1;
            const int lado = vista == 0 ? x : vista == 1 ? -x : vista == 2 ? y : -y;
            if (lado) ven[j] = lado > 0;
        }
        bus_write_u8(ficha(j) + 0x10, ven[j]);
    }
    cambiadas = true;
    return 0;
}
int ya_dibujado(u32, int, ArmCpuState* cpu) {
    const u32 j = cpu->R[8];
    if (cambiadas && j < 2) bus_write_u8(ficha(j) + 0x10, miran[j]);
    if (j >= 1) cambiadas = false;
    return 0;
}

// Un toque gira un cuarto de vuelta; mantenerlo sigue girando.
void pedir_giros() {
    static u8 antes[2] = {};
    static int espera[2] = {};
    const auto& d = gbarecomp::host_devices();
    for (int j = 0; j < 2; ++j) {
        const u8 mando = d.camera[j == 0 ? primero : 1 - primero];
        if (mando != antes[j]) { antes[j] = mando; espera[j] = 0; }
        if (mando != 1 && mando != 2) continue;
        if (espera[j] == 0) { giros[j] = mando == 2 ? 1 : -1; espera[j] = 26; } else --espera[j];
    }
}

int foco(u32, int, ArmCpuState*) {
    if (dos_jugadores_camaras()) return 0;   // cada uno sigue a su luchador
    if (!doble || bus_read_u32(kEstado) != kCombate) return 0;
    const u32 local = bus_read_u32(kLocal) & 1;
    // Las direcciones del mando dependen de la orientacion de cada uno: con una sola vista, la misma.
    bus_write_u8(ficha(1 - local) + 0x9F, bus_read_u8(ficha(local) + 0x9F));
    sujetar();
    const bool vivo[2] = {!caido(0), !caido(1)};
    const u32 a = vivo[0] || !vivo[1] ? 0 : 1, b = vivo[1] || !vivo[0] ? 1 : 0;
    const auto medio = [&](u32 campo) { return (con_signo(ficha(a) + campo) + con_signo(ficha(b) + campo)) / 2; };
    // Algo mas cerca del que esta al fondo, que si no lo tapan las barras de vida.
    const double ang = con_signo(0x03001B08) * 3.14159265358979 / 4096, se = trigono::seno(ang), co = trigono::coseno(ang);
    const double fondo = std::abs((con_signo(ficha(1)) - con_signo(ficha(0))) * se + (con_signo(ficha(1) + 2) - con_signo(ficha(0) + 2)) * co) * (a == b ? 0 : .12);
    bus_write_u16(0x03001374, u16(medio(0) - int(fondo * se)));
    bus_write_u16(0x03001B24, u16(medio(2) - int(fondo * co)));
    bus_write_u16(0x03002100, u16(medio(4) * 2));
    return 0;
}
// La vista se aleja lo justo para que quepan los dos.
int distancia(u32, int, ArmCpuState* cpu) {
    if (!doble || dos_jugadores_camaras() || bus_read_u32(kEstado) != kCombate || (cpu->R[0] & 0xFFFF) != 0x200) return 0;
    constexpr u32 kZoom = 0x03001B04;
    double meta = 0x200;
    if (!caido(0) && !caido(1)) {
        const int p[2][2] = {{con_signo(ficha(0)), con_signo(ficha(0) + 2)}, {con_signo(ficha(1)), con_signo(ficha(1) + 2)}};
        const Separacion s = separacion(p);
        meta = std::min({meta, 8192 * margen / std::max(s.ancho / 2, 1.0), 16384 * 34 / std::max(s.hondo / 2, 1.0)});
        meta = std::max(meta, kLejos);
    }
    const int z = con_signo(kZoom);
    bus_write_u16(kZoom, u16(z - ((z - int(meta)) >> (meta < z ? 2 : 3))));   // se aleja mas deprisa que se acerca
    return volver(cpu);
}
}  // namespace

bool dos_jugadores() { return doble; }
bool dos_jugadores_en_red() { static const bool si = std::getenv("LOCKSTEP") != nullptr; return si; }
bool dos_jugadores_camaras() { return doble && dos_jugadores_en_red() && gbarecomp::host_devices().self >= 0; }
bool dos_jugadores_hay_mandos() { return gbarecomp::host_devices().connected > 1; }
void dos_jugadores_elegir(bool si) {
    doble = si;
    if (!si) return;
    const auto& d = gbarecomp::host_devices();
    primero = 0;
    for (int i = 0; i < d.count; ++i) if (!(d.keys[i] & 1)) { primero = i; break; }
    aparatos = d.connected;
    casilla = 0; toques = 0; perdido = 0;
}
void dos_jugadores_casillas(u32 objeto) {
    if (!doble) return;
    bus_write_u8(objeto + 0x16, 0xFF);
    casilla = bus_read_u16(objeto + 2) == 1;
}
void dos_jugadores_cursor(u32 cual) {
    if (doble && bus_read_u8(kCursor + cual) == 10) bus_write_u8(kCursor + cual, bus_read_u16(0x030048E8) & 0x20 ? 9 : 0);
}

void dos_jugadores_cuadro(const u8* iwram, int extra) {
    margen = 95 + extra;
    ram = iwram;
    if (!gba_mod_function_hook_enabled(id)) gba_mod_set_function_hook_enabled(id, 1);
    if (!doble || !ram) return;
    if (dos_jugadores_camaras()) pedir_giros();
    // Fuera del combate el jugador local vuelve a ser siempre el primero.
    const u32 e = dato32(kEstado);
    if (e != kPanelInicio && e != kCombate && e != kPausa && e != kAPausa && e != kDePausa)
        const_cast<u8*>(ram)[kLocal & 0x7FFF] = 0;
}

void activar_dos_jugadores() {
    gbarecomp::set_key_router(repartir);
    gbarecomp::set_lockstep_hash(huella_partida);
    gba_mod_register_function_entry_plugin(id, 0x080177B8, 1, botones);
    gba_mod_register_function_entry_plugin(id, 0x0801A8B4, 1, panel_inicio);
    gba_mod_register_function_entry_plugin(id, 0x0801B394, 1, turno);
    gba_mod_register_function_entry_plugin(id, 0x0801BAB2, 1, panel_caido);
    gba_mod_register_function_entry_plugin(id, 0x08012B98, 1, marcador);
    gba_mod_register_function_entry_plugin(id, 0x0801A04C, 1, camara_propia);
    gba_mod_register_function_entry_plugin(id, 0x08006FF4, 1, antes_de_dibujar);
    gba_mod_register_function_entry_plugin(id, 0x08007344, 1, ya_dibujado);
    gba_mod_register_function_entry_plugin(id, 0x08007384, 1, cuadrante<0>);
    gba_mod_register_function_entry_plugin(id, 0x08006224, 1, cuadrante<1>);
    gba_mod_register_function_entry_plugin(id, 0x0800629C, 1, cuadrante<1>);
    gba_mod_register_function_entry_plugin(id, 0x08002FDE, 1, cuadrante<2>);
    gba_mod_register_function_entry_plugin(id, 0x08006924, 1, foco);
    gba_mod_register_function_entry_plugin(id, 0x08017F6C, 1, anadir);
    gba_mod_register_function_entry_plugin(id, 0x080290E8, 1, nombres);
    gba_mod_register_function_entry_plugin(id, 0x080182E4, 1, distancia);
}
