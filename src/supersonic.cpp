// Super Sonic no existe en el juego: es Sonic (personaje 0) con otras poses, otra paleta, otros
// guiones de ataque y otras cuentas de dano. En la seleccion ocupa una parada mas entre Sonic y
// Tails, y solo aparece cuando la partida tiene la marca que deja la escena final de la historia.
// La ROM no se toca: poses y guiones se escriben en memoria de trabajo que el combate no usa.
#include "supersonic.h"
#include "trigono.h"
#include <cstdlib>
#include "dos_jugadores.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

#include "mod_function_hooks.h"
#include "runtime_arm.h"
#include "supersonic_efectos.h"

namespace {
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
constexpr const char* id = "supersonic";
constexpr u32 kMarcas = 0x03002189, kCursor = 0x0300524C, kEnlace = 0x03005254, kSprites = 0x03003E20;
constexpr u32 kRetratos = 0x06013800, kTablaRetratos = 0x08EDBADC, kPaletaObj = 0x05000200;
constexpr u32 kLuchador = 0x03001C40, kFicha = 0xFC, kCuadrosSonic = 0x0847AFD8;
constexpr u32 kTablaGuiones = 0x08ED68A8;
constexpr u32 kPoses = 0x02030000, kGuiones = 0x02034000, kFinGuiones = 0x0203C000;
constexpr u32 kTamPose = 0x480, kTamRetrato = 0xA00;
constexpr int kBanco = 12;

std::array<bool, 4> super{};
u32 reloj = 0, visto_seleccion = 0;

// Si un gancho cede el paso, el motor deshace lo que haya tocado en los registros. Para cambiar un
// argumento hay que continuar la rutina a mano o volver a quien llamo.
int volver(ArmCpuState* cpu) {
    const u32 pc = cpu->R[14] & ~1u;
    runtime_call_should_return(pc);
    cpu->R[15] = pc;
    return 1;
}

// Los dibujos no van en el programa: el instalador los saca de la hoja que agrega el jugador y los deja en
// supersonic.dat. Sin ese archivo no hay Super Sonic. Contenido: "SBS1", paleta (16 colores), que pose usa cada
// uno de los 284 cuadros de Sonic (65535: la del juego), las poses e icono del marcador.
struct Dibujos {
    u16 paleta[16]{}, pose[284]{};
    u32 poses = 0;                  // cuantas; 0 si no hay archivo
    std::vector<u8> datos;          // poses y, detras, el icono
};
const Dibujos& dibujos() {
    static const Dibujos d = [] {
        Dibujos r;
        std::vector<u8> v;
        if (std::FILE* f = std::getenv("SIN_SUPER_SONIC") ? nullptr : std::fopen("supersonic.dat", "rb")) {
            v.resize(0x100000);
            v.resize(std::fread(v.data(), 1, v.size(), f));
            std::fclose(f);
        }
        constexpr size_t kCabeza = 4 + 32 + 284 * 2;
        if (v.size() < kCabeza + kTamPose + 0x80 || std::memcmp(v.data(), "SBS1", 4) || (v.size() - kCabeza - 0x80) % kTamPose) return r;
        const auto media = [&](size_t i) { return u16(v[i] | v[i + 1] << 8); };
        const u32 n = u32((v.size() - kCabeza - 0x80) / kTamPose);
        for (size_t i = 0; i < 16; ++i) r.paleta[i] = media(4 + i * 2);
        for (size_t i = 0; i < 284; ++i) {
            r.pose[i] = media(36 + i * 2);
            if (r.pose[i] != 65535 && r.pose[i] >= n) return r;
        }
        r.datos.assign(v.begin() + kCabeza, v.end());
        r.poses = n;
        return r;
    }();
    return d;
}
bool desbloqueado() {
    return dibujos().poses && bus_read_u8(kMarcas) & 1;
}

std::vector<u8> retrato_original();
u16 dorado(u16 c) {      // los azules pasan a oro con el mismo brillo; lo demas se queda igual
    const int r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31;
    if (b <= r + 3 || b < 6) return c;
    const float m = std::sqrt(std::min(1.f, float(b) / 31 * .85f + float(r + g) / 62 * .4f));
    return u16(int(31 * std::min(1.f, m * 1.08f)) | int(28 * m * m) << 5 | int(22 * std::max(0.f, m - .75f)) << 10);
}
// Poses, retrato (el de Sonic, que se pinta en dorado), icono y efectos.
const std::vector<u8>& graficos() {
    static std::vector<u8> v;
    if (!v.empty()) return v;
    const std::vector<u8>& d = dibujos().datos;
    const auto icono = d.end() - (d.empty() ? 0 : 0x80);
    v.assign(d.begin(), icono);
    const std::vector<u8> retrato = retrato_original();
    v.insert(v.end(), retrato.begin(), retrato.end());
    v.insert(v.end(), icono, d.end());
    for (const u32 w : supersonic_efectos::kEfectos) for (int k = 0; k < 32; k += 8) v.push_back(u8(w >> k));
    return v;
}
// Donde esta la pose de un cuadro de Sonic: 0 si vale la del juego, o su direccion.
u32 pose_en(u32 n, u32 hueco) {
    if (dibujos().pose[n] == 65535) return 0;
    const u8* p = graficos().data() + dibujos().pose[n] * kTamPose;
    for (u32 i = 0; i < kTamPose; i += 4) bus_write_u32(hueco + i, p[i] | p[i + 1] << 8 | p[i + 2] << 16 | u32(p[i + 3]) << 24);
    return hueco;
}
u32 palabra(const u8* p) { return p[0] | p[1] << 8 | p[2] << 16 | u32(p[3]) << 24; }

// ---- Seleccion de personaje ----------------------------------------------------------------

int casilla(ArmCpuState* cpu) { return int(bus_read_u16(bus_read_u32(cpu->R[0] + 0xC) + 2)); }

// La rutina se repite mientras dura la animacion de la flecha: solo cuenta la primera llamada.
int izquierda(u32, int, ArmCpuState* cpu) {
    if ((cpu->R[14] & ~1u) != 0x0802A622) return 0;
    const int s = casilla(cpu);
    if (s > 3 || bus_read_u32(kEnlace)) return 0;
    dos_jugadores_cursor(u32(s));
    const u32 cursor = kCursor + u32(s);
    if (super[s]) { super[s] = false; bus_write_u8(cursor, 0); }                          // Super -> Sonic
    else if (bus_read_u8(cursor) == 0 && desbloqueado()) super[s] = true;                 // Tails -> Super
    return 0;
}
int derecha(u32, int, ArmCpuState* cpu) {
    if ((cpu->R[14] & ~1u) != 0x0802A6BC) return 0;
    const int s = casilla(cpu);
    if (s > 3 || bus_read_u32(kEnlace)) return 0;
    dos_jugadores_cursor(u32(s));
    const u32 cursor = kCursor + u32(s);
    if (bus_read_u8(cursor) != 1) return 0;
    if (super[s]) super[s] = false;                                                       // Super -> Tails
    else if (desbloqueado()) { super[s] = true; bus_write_u8(cursor, 0); }                // Sonic -> Super
    return 0;
}

std::vector<u8> retrato_original() {
    u32 q = bus_read_u32(kTablaRetratos);
    std::vector<u8> b;
    const size_t total = bus_read_u32(q) >> 8;
    q += 4;
    while (b.size() < total) {
        const u8 marcas = bus_read_u8(q++);
        for (int k = 7; k >= 0 && b.size() < total; --k) {
            if (!(marcas >> k & 1)) { b.push_back(bus_read_u8(q++)); continue; }
            const u32 x = bus_read_u8(q), y = bus_read_u8(q + 1);
            q += 2;
            const size_t atras = ((x & 15) << 8 | y) + 1;
            for (u32 r = 0; r < (x >> 4) + 3 && b.size() < total; ++r) b.push_back(b[b.size() - atras]);
        }
    }
    b.resize(kTamRetrato);
    return b;
}
bool puesto(u32 destino, const u8* v) {
    for (u32 i = 0x204; i < kTamRetrato; i += 0x1FC) if (bus_read_u32(destino + i) != palabra(v + i)) return false;
    return true;
}
void copiar(u32 destino, const u8* v, u32 n) { for (u32 i = 0; i < n; i += 4) bus_write_u32(destino + i, palabra(v + i)); }

u16 color_retrato(int c) {
    return dorado(bus_read_u16(kPaletaObj + u32(c) * 2));
}
int seleccion(u32, int, ArmCpuState* cpu) {
    dos_jugadores_casillas(bus_read_u32(cpu->R[0] + 0xC));
    if (reloj == visto_seleccion) return 0;
    if (reloj - visto_seleccion > 30) super = {};      // se entra de nuevo en la pantalla
    visto_seleccion = reloj;
    if (bus_read_u32(kEnlace)) { super = {}; return 0; }
    static const std::vector<u8> normal = retrato_original();
    const u8* mio = graficos().data() + dibujos().poses * kTamPose;
    const u32 obj = bus_read_u32(cpu->R[0] + 0xC);
    for (int c = 0; c < 16; ++c) bus_write_u16(kPaletaObj + kBanco * 32 + u32(c) * 2, color_retrato(c));
    for (u32 s = 0; s < 4; ++s) {
        if (bus_read_u8(kCursor + s) != 0) { super[s] = false; }
        const u32 destino = kRetratos + s * kTamRetrato;
        if (super[s]) { if (puesto(destino, normal.data())) copiar(destino, mio, kTamRetrato); }
        else if (bus_read_u8(kCursor + s) == 0 && puesto(destino, mio)) copiar(destino, normal.data(), kTamRetrato);
        const u32 asa = bus_read_u8(obj + 8 + s);
        if (asa >= 128) continue;
        const u32 dibujo = bus_read_u32(kSprites + asa * 16 + 8);
        if (dibujo >> 24 != 3 && dibujo >> 24 != 2) continue;
        const u8 color = bus_read_u8(dibujo + 0xC);
        const bool listo = puesto(destino, mio);
        if (super[s] && listo) bus_write_u8(dibujo + 0xC, u8((color & 15) | kBanco << 4));
        else if (color >> 4 == kBanco) bus_write_u8(dibujo + 0xC, u8(color & 15));
    }
    return 0;
}

// ---- Entrenamiento -------------------------------------------------------------------------
// Aqui no hay retratos: es una lista con dos filas, "Tu" y "Rival", que son los jugadores 0 y 3.
constexpr u32 kFila[2] = {0x030053F8, 0x030053E8}, kLetreros = 0x030053EC, kCuantos = 0x030053FC;
constexpr u32 kTablaPropia = 0x0203F000;
constexpr int kDeFila[2] = {0, 3};

int entrenamiento(u32, int, ArmCpuState*) {
    const u32 fila = bus_read_u8(0x030052E0), teclas = bus_read_u16(0x030048E8);
    if (fila > 1) return 0;
    const u32 cursor = kFila[fila], n = bus_read_u8(kCuantos);
    bool& s = super[size_t(kDeFila[fila])];
    const u8 c = bus_read_u8(cursor);
    if (c != 0) s = false;
    // El juego movera el cursor a continuacion: se le deja donde tenga que acabar en Sonic.
    if (teclas & 0x20) {
        if (s) { s = false; bus_write_u8(cursor, 1); }                                 // Super -> Sonic
        else if (c == 1 && desbloqueado()) s = true;                                   // Tails -> Super
    } else if (teclas & 0x10) {
        if (s) s = false;                                                              // Super -> Tails
        else if (c == 0 && desbloqueado()) { s = true; bus_write_u8(cursor, u8(n - 1)); }  // Sonic -> Super
    }
    return 0;
}
// Las dos rutinas que escriben una fila sacan el nombre de una tabla: con Super Sonic se les da otra.
int fila_entrenamiento(u32, int, ArmCpuState* cpu) {
    static u32 original = 0;
    const u32 fila = cpu->R[0] & 0xFF, tabla = bus_read_u32(kLetreros);
    if (tabla != kTablaPropia) original = tabla;
    if (fila > 1 || !super[size_t(kDeFila[fila])]) { if (original) bus_write_u32(kLetreros, original); return 0; }
    constexpr u32 kNombre = kTablaPropia + 0x80;
    for (u32 i = 0; i < 0x80; i += 4) bus_write_u32(kTablaPropia + i, bus_read_u32(original + i));
    bus_write_u32(kTablaPropia, kNombre);
    u32 p = kNombre;
    for (const char* t = "SUPER SONIC"; *t; ++t, p += 2) bus_write_u16(p, u16(*t - 32));
    bus_write_u16(p, 0xFFFE);
    bus_write_u32(kLetreros, kTablaPropia);
    return 0;
}

// ---- Combate -------------------------------------------------------------------------------

u32 ficha(u32 j) { return kLuchador + j * kFicha; }
bool es_super(u32 j) { return j < 4 && super[j] && bus_read_u8(ficha(j) + 0xC4) == 0; }

// Al empezar, el juego convierte en robot (Phi) a los luchadores repetidos. Como Super Sonic lleva
// el numero de Sonic hay que rehacer ese reparto: solo se repite un Sonic normal con otro normal.
int repetidos(u32, int, ArmCpuState*) {
    constexpr u32 kPersonaje = 0x03001634, kRepetido = 0x03001638, kLocal = 0x03001380;
    if (std::none_of(super.begin(), super.end(), [](bool b) { return b; })) return 0;
    const u32 local = bus_read_u8(kLocal);
    const auto normal = [&](u32 j) { return bus_read_u8(kPersonaje + j) == 0 && !super[j]; };
    u32 titular = 4;
    for (u32 j = 4; j-- > 0;) if (normal(j)) titular = j;
    if (local < 4 && normal(local)) titular = local;
    for (u32 j = 0; j < 4; ++j)
        if (bus_read_u8(kPersonaje + j) == 0) bus_write_u8(kRepetido + j, normal(j) && j != titular);
    return 0;
}

int pose(u32, int, ArmCpuState* cpu) {
    const u32 j = cpu->R[1] & 0xFF, n = cpu->R[2] & 0xFFFF;
    if (cpu->R[0] != kCuadrosSonic || n >= 284 || !es_super(j)) return 0;
    // Dos huecos por jugador: la copia a video se hace despues, en el siguiente retrazado.
    static std::array<u8, 4> hueco{};
    const u32 destino = pose_en(n, kPoses + (j * 2 + (hueco[j] ^ 1)) * 0x800);
    if (!destino) return 0;
    hueco[j] ^= 1;
    // Lo mismo que hace la rutina: anotar la copia en la cola del retrazado (32 sitios como mucho).
    constexpr u32 kCuenta = 0x030048F0, kCola = 0x03004900;
    const u32 k = bus_read_u32(kCuenta);
    if (k < 32) {
        const u32 sitio = kCola + k * 16;
        bus_write_u32(sitio, destino);
        bus_write_u32(sitio + 8, 0);
        bus_write_u16(sitio + 12, u16(j));
        bus_write_u16(sitio + 14, 4);
        bus_write_u32(kCuenta, k + 1);
    }
    return volver(cpu);
}

void dorar(u32 j) {
    // El dorado late hacia el tono palido, como en Sonic Advance 3.
    static constexpr u16 palido[16] = {0, 0x7FFF, 0x6B5A, 0x56B5, 0x01DB, 0x4FFF, 0x3BFF, 0x2B7F, 0x1A7F,
                                       0x3BFF, 0x2EBF, 0x15DB, 0x319F, 0x18DF, 0x2B7F, 0x011F};
    const float k = .3f - .3f * float(trigono::coseno(float(reloj % 40) * 6.2831853f / 40));
    const bool destello = bus_read_u8(ficha(j) + 0x96);   // el juego esta tinendo al luchador
    for (int c = 1; c < 16; ++c) {
        u16 r = 0;
        for (int s = 0; s < 15; s += 5) {
            const float a = float(dibujos().paleta[c] >> s & 31), b = float(palido[c] >> s & 31);
            r = u16(r | int(a + (b - a) * k + .5f) << s);
        }
        bus_write_u16(ficha(j) + 0xCC + u32(c) * 2, r | 0x8000);
        if (!destello) bus_write_u16(kPaletaObj + j * 32 + u32(c) * 2, r);
    }
}

// Punto por el que pasa cada luchador justo antes de restarle el dano del fotograma.
// Con 100 puntos de vida como los demas, recibir 2/3 del dano equivale a tener 150.
int golpe(u32, int, ArmCpuState* cpu) {
    static std::array<int, 4> resto{};      // fracciones pendientes, en treintavos
    const u32 j = cpu->R[8] & 0xFF;
    if (j > 3) return 0;
    const u32 campo = ficha(j) + 0xF0, d = bus_read_u16(campo);
    if (d == 0 || d >= 100) return 0;      // los K.O. directos siguen siendolo
    const u32 rival = bus_read_u8(ficha(j) + 0x7C);
    int por = 30;
    if (es_super(j)) por = 20;
    if (rival != j && es_super(rival)) por = por * 11 / 10;
    if (por == 30) return 0;
    const int total = int(d) * por + resto[j], n = std::max(1, total / 30);
    resto[j] = std::max(0, total - n * 30);
    bus_write_u16(campo, u16(n));
    return 0;
}

// ---- Marcador ------------------------------------------------------------------------------
// El icono de Sonic se cambia por el suyo y "SONIC" pasa a "S.SONIC". Solo si el dibujo que hay es
// el original, que esa memoria sirve para otras cosas fuera del combate.
void marcador(u32 j) {
    constexpr u32 kObj = 0x06010000, kIcono = kObj + 0x3C0 * 32, kNombre = kObj + 0x364 * 32;
    const u32 icono = kIcono + j * 0x80;
    if (bus_read_u32(icono + 0x10) == 0x66688774 && bus_read_u32(icono + 0x34) == 0x44867311 && bus_read_u32(icono + 0x50) == 0xA7776400)
        copiar(icono, graficos().data() + dibujos().poses * kTamPose + kTamRetrato, 0x80);
    if (j != 0) return;
    constexpr int kAncho = 32, kCorre = 6;
    std::array<u8, 5 * kAncho> p{};
    for (int y = 0; y < 5; ++y)
        for (int x = 0; x < kAncho; x += 8) {
            const u32 w = bus_read_u32(kNombre + u32(x / 8 * 32 + y * 4));
            for (int k = 0; k < 8; ++k) p[size_t(y * kAncho + x + k)] = u8(w >> (4 * k) & 15);
        }
    static constexpr const char* kSonic[2] = {"22211121112122121112111222222222", "22211121212112122122122222222222"};
    for (int f = 0; f < 2; ++f)
        for (int x = 0; x < kAncho; ++x) if (p[size_t(f * 2 * kAncho + x)] != kSonic[f][x] - '0') return;
    for (int y = 0; y < 5; ++y)
        for (int x = 0; x < kAncho; x += 8) {
            u32 w = 0;
            for (int k = 0; k < 8; ++k) {
                const int c = x + k;
                u32 v = c < 6 ? p[size_t(y * kAncho + c)] : c < 9 ? 2 : p[size_t(y * kAncho + c - kCorre)];
                if (c == 7 && y == 4) v = 1;
                w |= v << (4 * k);
            }
            bus_write_u32(kNombre + u32(x / 8 * 32 + y * 4), w);
        }
}

// ---- Ataques -------------------------------------------------------------------------------
// Un guion es una lista de bloques: 0xFFF0tttt (instante) y ordenes de 32 bits (orden|valor).
// Los golpes son los de Sonic; las habilidades (Shot, Pow y Set) son suyas.
struct Cambio { int instante; u32 orden; int valor; };
constexpr u32 kTope = 0x1F, kVel = 1, kEfecto = 0x2300, kAccion = 0xF0;
const std::map<int, std::vector<Cambio>>& cambios() {
    static const std::map<int, std::vector<Cambio>> c = {
        {1, {{0, kTope, 2304}}}, {2, {{0, kTope, 2304}}},      // corre un poco mas que Sonic
        {4, {{0, kVel, 4352}, {0, kTope, 4352}}}};
    return c;
}
constexpr u32 T(int t) { return 0xFFF00000u | u32(t); }
constexpr u32 C(int n) { return 0x10000000u | u32(n); }
constexpr u32 O(u32 orden, int valor) { return orden << 16 | u32(valor & 0xFFFF); }
constexpr u32 kFrena = 0x11, kSube = 2, kCae = 0x12, kAlto = 0x10, kQuieto = 0x110, kLibre = 0x100, kSuma = 0x150;
constexpr u32 kEfX = 0x2000, kEfY = 0x2200, kSon = 0x2800, kGolpeZ = 0x24;
// Sus tres habilidades, en tierra y en el aire. Los cuadros 6, 7 y 9 son el vuelo con aura, 49 a 51
// el picado con aura y 55 y 63 el empuje con las dos manos.
const std::map<int, std::vector<u32>>& propios() {
    static const std::map<int, std::vector<u32>> p = [] {
        std::map<int, std::vector<u32>> m;
        const auto pega = [](std::vector<u32>& v, int radio, int zona, int dano) {
            for (const u32 o : {O(0x20, radio), O(0x21, 0), O(0x22, 0), O(0x23, zona), O(kGolpeZ, 352), O(0x27, dano), O(0x25, 10), O(0x26, 5), O(kSuma, 0)}) v.push_back(o);
        };
        const auto estela = [](std::vector<u32>& v) { for (const u32 o : {O(kEfX, 0), O(kEfY, 0), O(kEfecto, 36)}) v.push_back(o); };
        // Shot: cometa dorado
        m[21] = {T(0), O(kAlto, 0), O(kFrena, 160), O(kQuieto, 0), C(180), T(2), C(181), T(4), C(182), T(6), C(183), T(8), C(55),
                 O(kEfX, -256), O(kEfY, 8), O(kEfecto, 57), O(kSuma, 0), O(kSon, 281), T(10), C(63), T(12), C(55), T(14), C(63), T(17), C(187),
                 T(20), O(kLibre, 0), O(kAccion, 0)};
        m[24] = {T(0), O(kAlto, 0), O(kFrena, 64), O(kSube, 96), O(kCae, 10), O(kQuieto, 0), C(208), T(2), C(209), T(5), C(55),
                 O(kEfX, -64), O(kEfY, 12), O(kEfecto, 63), O(kSuma, 0), O(kSon, 281), O(kVel, -384), T(7), C(63), T(9), C(55), T(11), C(63), T(14), C(210),
                 T(17), C(214), T(19), O(kLibre, 0), O(kAccion, 6)};
        // Pow: embestida solar en tierra y meteoro en el aire
        std::vector<u32> v = {T(0), O(kAlto, 0), O(kFrena, 160), O(kQuieto, 0), C(180), T(3), C(182), T(6), C(24), O(kEfX, 0), O(kEfY, 0), O(kEfecto, 31), O(kSon, 809),
                              T(9), O(kVel, 3584), O(kTope, 3584), O(kFrena, 48), O(kCae, 16)};
        pega(v, 128, 28, 35);
        for (int t = 9, k = 0; t < 27; t += 2, ++k) {
            if (k) v.push_back(T(t));
            if (t == 15) v.push_back(O(0x27, 25));
            v.push_back(C(k % 3 == 0 ? 6 : k % 3 == 1 ? 7 : 9));
            estela(v);
        }
        for (const u32 o : {T(27), O(kGolpeZ, 0), O(kFrena, 256), C(8), T(30), C(20), T(33), C(23), T(35), O(kLibre, 0), O(kAccion, 0)}) v.push_back(o);
        m[27] = v;
        v = {T(0), O(kAlto, 0), O(kFrena, 64), O(kSube, 112), O(kCae, 10), O(kQuieto, 0), C(10), O(kSon, 809), T(2), C(11), T(4), C(31), T(6), C(136), T(7), C(137),
             T(8), O(kVel, 1536), O(kTope, 2048), O(kFrena, 0), O(kSube, -96), O(kCae, 16)};
        pega(v, 0, 28, 25);
        for (int t = 8, k = 0; t < 30; t += 2, ++k) {
            if (k) v.push_back(T(t));
            v.push_back(C(49 + k % 3));
            estela(v);
        }
        for (const u32 o : {T(30), O(kGolpeZ, 0), O(kTope, 1408), C(143), T(32), O(kLibre, 0), O(kAccion, 6)}) v.push_back(o);
        m[30] = v;
        // Set: anillo trampa
        m[33] = {T(0), O(kAlto, 0), O(kFrena, 160), O(kQuieto, 0), C(200), T(2), C(201), O(kEfX, 0), O(kEfY, 0), O(kEfecto, 36), O(kSon, 298), T(4), C(202), T(6), C(203), T(8), C(204),
                 O(kEfX, -256), O(kEfY, 0), O(kEfecto, 40), O(kSuma, 0), T(11), C(205), T(14), C(206), T(16), O(kLibre, 0), O(kAccion, 0)};
        m[36] = {T(0), O(kAlto, 0), O(kFrena, 160), O(kSube, 96), O(kCae, 9), O(kQuieto, 0), C(208), T(2), C(209), O(kEfX, 0), O(kEfY, 0), O(kEfecto, 36), O(kSon, 298), T(4), C(210),
                 T(6), C(211), T(7), C(212), O(kEfX, 80), O(kEfY, -16), O(kEfecto, 40), O(kSuma, 0), T(10), C(213), T(14), C(214), T(16), O(kLibre, 0), O(kAccion, 6)};
        return m;
    }();
    return p;
}
u32 copia_de(u32 rom);
int guion(u32, int, ArmCpuState* cpu) {
    const u32 j = cpu->R[1] & 0xFF;
    if (!es_super(j)) return 0;
    dorar(j);
    marcador(j);
    const u32 copia = copia_de(cpu->R[0]);
    if (!copia) return 0;
    // Se entra con "push {r4-r7, lr}" ya hecho y el guion cambiado.
    cpu->R[13] -= 20;
    for (u32 r = 0; r < 4; ++r) bus_write_u32(cpu->R[13] + r * 4, cpu->R[4 + r]);
    bus_write_u32(cpu->R[13] + 16, cpu->R[14]);
    cpu->R[0] = copia;
    cpu->R[15] = 0x0800290E;
    return 1;
}
// Devuelve la direccion del guion cambiado, o 0 si ese guion es igual que el de Sonic.
u32 copia_de(u32 rom) {
    static std::map<u32, u32> hechos;     // guion de la ROM -> copia
    static u32 libre = kGuiones;
    static std::map<u32, int> cual;
    if (cual.empty())
        for (int n = 0; n < 70; ++n)
            if (cambios().count(n) || propios().count(n)) cual[bus_read_u32(kTablaGuiones + u32(n) * 4)] = n;
    const auto it = cual.find(rom);
    if (it == cual.end()) return 0;
    static std::map<u32, std::vector<u32>> texto;
    auto& t = texto[rom];
    if (t.empty()) {
        static const std::vector<Cambio> nada;
        const auto propio = propios().find(it->second);
        const auto& lista = propio == propios().end() ? cambios().at(it->second) : nada;
        if (propio != propios().end()) t = propio->second;
        int ahora = -1;
        for (u32 q = rom, i = 0; propio == propios().end() && i < 400; ++i, q += 4) {
            const u32 v = bus_read_u32(q), o = v >> 16;
            if (o == 0xFFF0) {
                ahora = int(v & 0xFFFF);
                t.push_back(v);
                // Las ordenes que el guion ya da en este instante se cambian en su sitio, mas abajo: el del
                // impulso empieza por 0xFF, que borra la velocidad y su tope, y si van antes no sirven.
                const auto ya = [&](u32 orden) {
                    for (u32 d = q + 4, k = 0; k < 40; ++k, d += 4) {
                        const u32 w = bus_read_u32(d) >> 16;
                        if (w == orden) return true;
                        if (w == 0xFFF0 || w == 0xFFFE || w == kAccion) break;
                    }
                    return false;
                };
                for (const auto& c : lista)
                    if (c.instante == ahora && c.orden != kAccion && !ya(c.orden)) {
                        if (c.orden == kEfecto) { t.push_back(0x20000000); t.push_back(0x22000000); }
                        t.push_back(c.orden << 16 | u32(c.valor & 0xFFFF));
                    }
                continue;
            }
            const auto c = std::find_if(lista.begin(), lista.end(), [&](const Cambio& x) { return x.instante == ahora && x.orden == o; });
            if (c == lista.end()) t.push_back(v);
            else t.push_back(o << 16 | u32(c->valor & 0xFFFF));
            if (o == 0xFFFE || o == kAccion) break;
        }
        hechos[rom] = libre;
        libre += u32(t.size()) * 4;
        if (libre > kFinGuiones) { libre -= u32(t.size()) * 4; hechos[rom] = 0; }
    }
    const u32 copia = hechos[rom];
    if (!copia) return 0;
    // La memoria de trabajo se limpia entre pantallas: se repone cuando hace falta.
    if (bus_read_u32(copia) != t[0] || bus_read_u32(copia + u32(t.size()) * 4 - 4) != t.back())
        for (u32 i = 0; i < t.size(); ++i) bus_write_u32(copia + i * 4, t[i]);
    return copia;
}

// ---- Graficos de sus proyectiles -----------------------------------------------------------
void anotar(u32 origen, u32 tam, u32 indice, u32 destino, u32 clase) {
    constexpr u32 kCuenta = 0x030048F0, kCola = 0x03004900;
    const u32 k = bus_read_u32(kCuenta);
    if (k > 31) return;
    const u32 sitio = kCola + k * 16;
    bus_write_u32(sitio, origen);
    if (tam) bus_write_u32(sitio + 4, tam);
    bus_write_u32(sitio + 8, indice);
    bus_write_u16(sitio + 12, u16(destino));
    bus_write_u16(sitio + 14, u16(clase));
    bus_write_u32(kCuenta, k + 1);
}
int efecto(u32, int, ArmCpuState* cpu) {
    const u32 lr = cpu->R[14] & ~1u;
    if ((lr != 0x0800F532 && lr != 0x0800F55A) || cpu->R[7] > 11) return 0;
    const u32 e = 0x030017D0 + cpu->R[7] * 68, clase = bus_read_u16(e + 0x38), quien = bus_read_u8(e + 0x35), n = cpu->R[3] & 0xFFFF;
    if (!es_super(quien)) return 0;
    u32 pos;
    if ((clase == 57 || clase == 63) && n >= 8624 && n < 8864) pos = (n - 8624) / 16 % 5 * 0x200;
    else if (clase == 40 && n >= 8160 && n < 8176) pos = 5 * 0x200 + (n - 8160) / 4 * 0x80;
    else if (clase == 36 && (n == 3648 || n == 3664)) pos = 5 * 0x200 + 4 * 0x80 + (n == 3664 ? 0x200 : 0);
    else return 0;
    if (clase == 40) {      // la paleta de las trampas es gris: el anillo usa cuatro colores que nadie ocupa
        static constexpr u16 oro[4] = {0x2BFF, 0x133F, 0x023F, 0x0D56};
        for (u32 c = 0; c < 4; ++c) bus_write_u16(kPaletaObj + 9 * 32 + (5 + c) * 2, oro[c]);
    }
    constexpr u32 kSitio = 0x02038000, kTam = 7 * 0x200 + 4 * 0x80;
    const u8* mio = graficos().data() + dibujos().poses * kTamPose + kTamRetrato + 0x80;
    bool bien = true;
    for (u32 i = 0x68; i < kTam && bien; i += 0x80) bien = bus_read_u32(kSitio + i) == palabra(mio + i);
    if (!bien) copiar(kSitio, mio, kTam);
    anotar(kSitio, cpu->R[1] & 0xFFFF, pos / 32, cpu->R[2] & 0xFF, 5);
    return volver(cpu);
}

// ---- Panel donde se eligen las habilidades -------------------------------------------------
bool panel_super() { const u32 l = bus_read_u32(0x03001380); return l < 4 && super[l]; }
int panel_guion(u32, int, ArmCpuState* cpu) {
    if (!panel_super()) return 0;
    const u32 c = copia_de(cpu->R[0]);
    if (!c) return 0;
    cpu->R[10] = c;
    cpu->R[15] = 0x080159AE;
    return 1;
}
int panel_figura(u32, int, ArmCpuState* cpu) {
    const u32 n = cpu->R[2] & 0xFFFF;
    if ((cpu->R[14] & ~1u) != 0x08015DA0 || cpu->R[0] != kCuadrosSonic || n >= 284) return 0;
    const bool panel = panel_super();
    if (!panel) {
        // Pantalla de resultados: cada puesto tiene 0x24 baldosas y su paleta (8 a 11), copiada de la ficha.
        const u32 t = (cpu->R[1] & 0xFFFF) - 0x2D0;
        if (bus_read_u32(0x03001380) < 4 || t % 0x24 || t / 0x24 > 3) return 0;
        const u32 p = kPaletaObj + (8 + t / 0x24) * 32, c = bus_read_u16(p + 12);
        if ((c & 31) < 24 || (c >> 10 & 31) > 15) return 0;      // azul: es Sonic
        for (u32 k = 1; k < 16; ++k) bus_write_u16(p + k * 2, dibujos().paleta[k]);
    }
    for (u32 b = 0; panel && b < 16; ++b) {
        if (b < 4 && !super[b]) continue;      // la del rival, que puede ser un Sonic normal
        const u32 p = kPaletaObj + b * 32;
        if ((bus_read_u16(p + 12) & 0x7FFF) == 0x7500 && (bus_read_u16(p + 14) & 0x7FFF) == 0x5480)
            for (u32 c = 1; c < 16; ++c) bus_write_u16(p + c * 2, dibujos().paleta[c]);
    }
    static u32 hueco = 0;
    const u32 destino = pose_en(n, kPoses + (hueco ^= 1) * 0x800);
    if (!destino) return 0;
    anotar(destino, 0, 0, cpu->R[1] & 0xFFFF, 3);
    return volver(cpu);
}
}  // namespace

bool supersonic_es(unsigned casilla) { return es_super(casilla); }

void supersonic_olvidar() { super = {}; }
void supersonic_cuadro() {
    ++reloj;
    if (!gba_mod_function_hook_enabled(id)) gba_mod_set_function_hook_enabled(id, 1);
}
void activar_supersonic() {
    gba_mod_register_function_entry_plugin(id, 0x0802A34C, 1, izquierda);
    gba_mod_register_function_entry_plugin(id, 0x0802A3F4, 1, derecha);
    gba_mod_register_function_entry_plugin(id, 0x08029D74, 1, seleccion);
    gba_mod_register_function_entry_plugin(id, 0x0803B82C, 1, entrenamiento);
    gba_mod_register_function_entry_plugin(id, 0x0803A4BC, 1, fila_entrenamiento);
    gba_mod_register_function_entry_plugin(id, 0x0803A9DC, 1, fila_entrenamiento);
    gba_mod_register_function_entry_plugin(id, 0x0802047C, 1, pose);
    gba_mod_register_function_entry_plugin(id, 0x08019D02, 1, repetidos);
    gba_mod_register_function_entry_plugin(id, 0x08004382, 1, golpe);
    gba_mod_register_function_entry_plugin(id, 0x0800290C, 1, guion);
    gba_mod_register_function_entry_plugin(id, 0x080204B8, 1, efecto);
    gba_mod_register_function_entry_plugin(id, 0x080159AC, 1, panel_guion);
    gba_mod_register_function_entry_plugin(id, 0x08020440, 1, panel_figura);
}
