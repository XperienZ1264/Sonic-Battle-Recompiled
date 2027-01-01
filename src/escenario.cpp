// Escenarios 3D de los combates. El juego coloca paredes, suelo y personajes 30
// veces por segundo y redondeando a pixeles de la GBA: aqui se repite su misma
// cuenta sin redondear, con pasos intermedios, y se entrega a la GPU. Tambien se amplia el recorte lateral al ancho 16:9 y se maneja con el
// stick derecho el giro que el juego ya hace alrededor del personaje.
#include "escenario.h"
#include "trigono.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include "gba_ppu.h"
#include "mod_function_hooks.h"
#include "dos_jugadores.h"
#include "rotulos.h"
#include "runtime_arm.h"

namespace {
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;

constexpr const char* id = "escenario";
u8* ram = nullptr;  // IWRAM
int izq = 0, der = 0;

int s16(u32 dir) { std::int16_t n; std::memcpy(&n, ram + (dir & 0x7FFF), 2); return n; }
int byte(u32 dir) { return ram[dir & 0x7FFF]; }

// ---- Colocacion exacta y movimiento intermedio --------------------------------

// Division entera como la de la BIOS.
int dividir(int n, int d) { return d ? n / d : 0; }

struct Camara {
    double ang = 0, x = 0, y = 0, z = 0, t = 0, c = 1, s = 0, alto = 0;
    void leer() {
        ang = s16(0x03001B08); x = s16(0x03001B2C); y = s16(0x030016C0);
        z = s16(0x03001B04); t = s16(0x030016C8);
        preparar();
    }
    void preparar() {
        const double a = ang * 3.14159265358979323846 / 4096;
        c = trigono::coseno(a); s = trigono::seno(a); alto = z * 42 / 512;
    }
    bool vale() const { return z > 0 && t > 0; }
    void proyectar(double px, double py, double* sx, double* sy) const {
        const double dx = px - x, dy = py - y;
        *sx = 120 + (dx * c - dy * s) * z / 8192;
        *sy = 80 + (dx * s + dy * c) * z / (32 * t);
    }
    // La misma cuenta con los redondeos del juego: donde ha puesto el sprite.
    void redondear(int px, int py, int* sx, int* sy) const {
        const int dx = px - int(x), dy = py - int(y);
        const int cs = int(std::lround(c * 8192)), sn = int(std::lround(s * 8192));
        const int rx = (dx * cs - dy * sn) >> 13, ry = (dx * sn + dy * cs) >> 13;
        *sx = (rx * int(z) >> 13) + 120;
        *sy = (ry * dividir(int(z) << 8, int(t)) >> 13) + 80;
    }
    // De pantalla a mapa: 32 unidades del juego por punto, centro en 256,256.
    void fondo(double cy, float* m) const {
        const double ax = 256 / z, ay = t / z;
        m[0] = float(c * ax); m[1] = float(s * ay);
        m[2] = float(-s * ax); m[3] = float(c * ay);
        m[4] = float(256 + x / 32 - c * ax * 120 - s * ay * cy);
        m[5] = float(256 + y / 32 + s * ax * 120 - c * ay * cy);
    }
    // Punto del suelo que se ve en una posicion de pantalla.
    void suelo(double sx, double sy, double* px, double* py) const {
        float m[6];
        fondo(80, m);
        *px = (m[0] * sx + m[1] * sy + m[4] - 256) * 32;
        *py = (m[2] * sx + m[3] * sy + m[5] - 256) * 32;
    }
};

struct Punto { int x = 0, y = 0, alto = 0; };
struct Pared {
    int x, y;             // posicion redondeada, como la vera el PPU
    std::int16_t giro[4]; // y su matriz
    Punto a, b;
    double ancho;
};
struct Figura {           // trozo de personaje, sombra u objeto
    int x, y, dibujo, quien;
    bool sombra;
};
constexpr int kObjetos = 4, kQuienes = 4 + 16;  // jugadores y objetos sueltos
struct Toma {
    std::uint64_t id = 0;
    int cuadro = 0;
    Camara cam;
    std::array<u8, 32> fondo{};  // registros BG2 y BG3 redondeados
    std::array<Punto, kQuienes> quien{};
    std::array<bool, kQuienes> hay{};
    std::vector<Pared> paredes;
    std::vector<Figura> figuras;
};
// El juego calcula unas 30 veces por segundo y el dibujo sale algo despues: cada
// toma se reconoce por sus valores redondeados. Lo que no se reconozca se dibuja
// como en la consola.
std::array<Toma, 8> tomas;
std::uint64_t ultima = 0;
int cuadros = 0;

Toma& toma(std::uint64_t id) { return tomas[id % tomas.size()]; }

struct Vista {
    const Toma* ahora = nullptr;
    const Toma* antes = nullptr;
    std::uint64_t id = 0;
    int edad = 0;
    double parte = 1;  // 0 = toma anterior, 1 = toma actual
    Camara cam;
};
Vista vista;

double entre(double a, double b) { return a + (b - a) * vista.parte; }

bool mismo(const Pared& p, const u8* o, const u8* oam) {
    if (o[0] != u8(p.y) || o[2] != u8(p.x) || (o[3] & 1) != (p.x >> 8 & 1)) return false;
    const int grupo = o[3] >> 1 & 31;
    for (int j = 0; j < 4; ++j)
        if (std::memcmp(oam + grupo * 32 + 6 + j * 8, &p.giro[j], 2)) return false;
    return true;
}
bool mismo(const Figura& f, const u8* o) {
    return o[0] == u8(f.y) && o[2] == u8(f.x) && (o[3] & 1) == (f.x >> 8 & 1) &&
           ((o[4] | o[5] << 8) & 1023) == f.dibujo;
}

// Que toma esta en pantalla y cuanto falta para alcanzarla.
void elegir(const u8* io, const u8* oam) {
    const Toma* mejor = nullptr;
    int puntos = -1;
    for (std::uint64_t id = ultima >= 6 ? ultima - 5 : 1; id <= ultima; ++id) {
        const Toma& t = toma(id);
        if (t.id != id || !t.cam.vale() || std::memcmp(t.fondo.data(), io + 0x20, 32)) continue;
        int n = 0;
        for (int k = 0; k < 128; ++k) {
            const u8* o = oam + k * 8;
            if ((o[1] & 3) == 2) continue;
            if (o[1] & 1) { for (const auto& p : t.paredes) if (mismo(p, o, oam)) { ++n; break; } }
            else for (const auto& f : t.figuras) if (mismo(f, o)) { ++n; break; }
        }
        if (n > puntos || (n == puntos && mejor->id < vista.id)) { mejor = &t; puntos = n; }
    }
    vista.ahora = mejor;
    if (!mejor) { vista.id = 0; return; }
    if (vista.id != mejor->id) { vista.id = mejor->id; vista.edad = 0; } else ++vista.edad;
    const Toma& previa = toma(mejor->id - 1);
    vista.antes = previa.id == mejor->id - 1 && previa.cam.vale() ? &previa : nullptr;
    vista.parte = 1;
    vista.cam = mejor->cam;
    if (!vista.antes) return;
    const Camara &a = previa.cam, &b = mejor->cam;
    const int pasos = mejor->cuadro - previa.cuadro;
    const double giro = std::remainder(b.ang - a.ang, 8192.0);
    // Un corte de camara no es un movimiento.
    if (pasos < 1 || pasos > 4 || std::abs(giro) > 700 || std::abs(b.x - a.x) + std::abs(b.y - a.y) > 1600) {
        vista.antes = nullptr;
        return;
    }
    vista.parte = std::min(1.0, double(vista.edad + 1) / pasos);
    vista.cam.ang = a.ang + giro * vista.parte;
    vista.cam.x = entre(a.x, b.x); vista.cam.y = entre(a.y, b.y);
    vista.cam.z = entre(a.z, b.z); vista.cam.t = entre(a.t, b.t);
    vista.cam.preparar();
}

void colocar_pared(const Pared& p, float* m) {
    const Camara& cam = vista.cam;
    double x1, y1, x2, y2;
    cam.proyectar(p.a.x, p.a.y, &x1, &y1);
    cam.proyectar(p.b.x, p.b.y, &x2, &y2);
    if (x2 - x1 < 0.02) {  // de canto o de espaldas en este instante
        const float fuera[6] = {1, 0, 0, 1, -9999, -9999};
        std::memcpy(m, fuera, sizeof fuera);
        return;
    }
    const double k = 32 / cam.alto, cae = (y2 - y1) / (x2 - x1);
    m[0] = float(p.ancho / (x2 - x1)); m[1] = 0; m[4] = float(-x1 * p.ancho / (x2 - x1));
    m[2] = float(-cae * k); m[3] = float(k); m[5] = float((cam.alto - y1 + cae * x1) * k);
}

constexpr u8 kTamano[12][2] = {{8, 8}, {16, 16}, {32, 32}, {64, 64}, {16, 8}, {32, 8},
                               {32, 16}, {64, 32}, {8, 16}, {8, 32}, {16, 32}, {32, 64}};

// Sprite recto desplazado una fraccion de punto.
void colocar_sprite(const u8* o, double dx, double dy, float* m) {
    const int forma = (o[1] >> 6) * 4 + (o[3] >> 6);
    int x = o[2] | (o[3] & 1) << 8, y = o[0];
    if (x >= 240 + der) x -= 512;
    if (y >= 160) y -= 256;
    const double ex = x + dx, ey = y + dy;
    const bool fx = o[3] & 0x10, fy = o[3] & 0x20;
    m[0] = fx ? -1.f : 1.f; m[1] = m[2] = 0; m[3] = fy ? -1.f : 1.f;
    m[4] = float(fx ? ex + kTamano[forma][0] : -ex);
    m[5] = float(fy ? ey + kTamano[forma][1] : -ey);
}

bool exacto(int n, const u8* io, const u8* oam, float* m) {
    static int visto = -1;
    static std::array<u8, 1024> copia{};
    if (visto != cuadros || std::memcmp(copia.data(), oam, copia.size())) {
        if (visto != cuadros) elegir(io, oam);
        visto = cuadros;
        std::memcpy(copia.data(), oam, copia.size());
    }
    if (!vista.ahora) return false;
    const Toma& t = *vista.ahora;
    if (n >= 130) {
        if (std::memcmp(t.fondo.data(), io + 0x20, 32)) return false;
        vista.cam.fondo(n == 130 ? 82 - vista.cam.alto : 80, m);  // tejados y suelo
        return true;
    }
    const u8* o = oam + n * 8;
    if (o[1] >> 6 == 3) return false;
    if (o[1] & 1) {
        for (const auto& p : t.paredes) if (mismo(p, o, oam)) { colocar_pared(p, m); return true; }
        return false;
    }
    for (const auto& f : t.figuras) {
        if (!mismo(f, o)) continue;
        const Punto& b = t.quien[f.quien];
        Punto a = b;
        if (vista.antes && vista.antes->hay[f.quien]) {
            const Punto& p = vista.antes->quien[f.quien];
            // Una reaparicion no es un movimiento.
            if (std::abs(p.x - b.x) + std::abs(p.y - b.y) < 1200 && std::abs(p.alto - b.alto) < 64) a = p;
        }
        double sx, sy;
        int ix, iy;
        vista.cam.proyectar(entre(a.x, b.x), entre(a.y, b.y), &sx, &sy);
        t.cam.redondear(b.x, b.y, &ix, &iy);
        const double sube = f.sombra ? 0 : entre(a.alto, b.alto) - b.alto;
        colocar_sprite(o, sx - ix, sy - iy - sube, m);
        return true;
    }
    if ((o[5] >> 2 & 3) != 3) return false;  // lo demas es marcador
    // Efectos y otros sprites del escenario: siguen al suelo que tienen debajo.
    double px, py, sx, sy;
    const int x = o[2] | (o[3] & 1) << 8, y = o[0];
    const double cx = x >= 240 + der ? x - 512 : x, cy = y >= 160 ? y - 256 : y;
    t.cam.suelo(cx, cy, &px, &py);
    vista.cam.proyectar(px, py, &sx, &sy);
    colocar_sprite(o, sx - cx, sy - cy, m);
    return true;
}

// ---- Ganchos en el codigo del juego -----------------------------------------

constexpr u32 kTope = 0x98u << 17;  // el juego descarta lo que pasa de 240

int seguir(ArmCpuState* cpu, u32 pc) { cpu->R[15] = pc; return 1; }
// Volver a quien llamo: como un "bx lr" del juego, retira tambien la llamada pendiente. Sin eso
// quedaria una por cada vuelta y, tras unas mil, el programa se cerraria.
int volver(ArmCpuState* cpu) {
    const u32 pc = cpu->R[14] & ~1u;
    runtime_call_should_return(pc);
    return seguir(cpu, pc);
}

// Calculo del suelo: empieza una toma nueva.
int suelo(u32, int, ArmCpuState*) {
    if (!ram) return 0;
    Toma& t = toma(++ultima);
    t.id = ultima; t.cuadro = cuadros;
    t.cam.leer();
    t.fondo.fill(0); t.hay.fill(false);
    t.paredes.clear(); t.figuras.clear();
    for (int j = 0; j < 4; ++j) {
        const u32 dir = 0x03001C40 + j * 0xFC;
        t.quien[j] = {s16(dir), s16(dir + 2), s16(dir + 4)};
        t.hay[j] = true;
    }
    return 0;
}

// Cada sprite que el juego anota en su lista: X e Y, altura, dibujo.
int figura(u32, int, ArmCpuState* cpu) {
    rotulos_combate();
    Toma& t = toma(ultima);
    if (!ram || t.id != ultima || !ultima || t.figuras.size() >= 96) return 0;
    const u32 vuelta = cpu->R[14] & ~1u;
    Figura f;
    f.sombra = vuelta == 0x08007342;
    if (vuelta > 0x08007078 && vuelta <= 0x08007342) f.quien = int(cpu->R[8] & 3);
    else if (vuelta == 0x0800FD32) {
        const int n = int(cpu->R[9] & 0xFF);
        if (n >= kQuienes - kObjetos) return 0;
        const u32 dir = 0x030017D0 + n * 0x44;
        f.quien = kObjetos + n;
        t.quien[f.quien] = {s16(dir + 0x3A), s16(dir + 0x3C), s16(dir + 0x3E)};
        t.hay[f.quien] = true;
    } else return 0;
    f.x = std::int16_t(cpu->R[0]) & 511;
    f.y = std::int16_t(cpu->R[0] >> 16) - std::int16_t(cpu->R[1]);
    f.dibujo = int(cpu->R[2] & 1023);
    t.figuras.push_back(f);
    return 0;
}

int matrices = 0;
// Entrada de las paredes: el suelo ya esta calculado y hay matrices de antes.
int paredes(u32, int, ArmCpuState*) {
    if (!ram) return 0;
    matrices = byte(0x03001388);
    Toma& t = toma(ultima);
    if (t.id == ultima && ultima)
        std::memcpy(t.fondo.data(), ram + 0x3380 + 32 * ((byte(0x03003140) ^ 1) & 1), 32);
    return 0;
}

// Final del bucle de paredes, tanto si la pieza se ha dibujado como si no.
int pared(u32, int, ArmCpuState* cpu) {
    if (!ram) return 0;
    const int i = int(cpu->R[9] & 0xFF), n = byte(0x03001388);
    const int centro = std::int16_t(cpu->R[8]);
    if (cpu->R[1] == kTope && cpu->R[0] > kTope && cpu->R[0] == u32(centro + 32) << 16 &&
        centro > -32 - izq && centro < 272 + der && n < 30 && byte(0x030017CC) < 100)
        return seguir(cpu, 0x08011D64);
    Toma& t = toma(ultima);
    // El juego anade una matriz a su lista por cada pieza dibujada.
    if (n > matrices && n <= 32 && t.id == ultima && ultima) {
        const u32 pila = cpu->R[7];
        const auto vertice = [](int k) {
            const u32 dir = 0x03002AD0 + byte(0x03002A80 + k) * 2;
            return Punto{s16(dir), s16(dir + 2), 0};
        };
        Pared p;
        p.x = s16(pila) & 511; p.y = s16(pila + 2);
        std::memcpy(p.giro, ram + 0x3190 + 8 * (n - 1), 8);
        p.a = vertice(i); p.b = vertice(i + 1);
        p.ancho = 32 >> (byte(pila + 13) & 3);
        t.paredes.push_back(p);
    }
    matrices = n;
    return 0;
}

// Personajes que asoman por la derecha.
int personaje(u32, int, ArmCpuState* cpu) {
    const int x = std::int16_t(cpu->R[2] >> 16) - 64;
    if (ram && cpu->R[0] == kTope && cpu->R[2] > kTope && !(cpu->R[2] & 0xFFFF) && x >= 240 && x < 240 + der)
        return seguir(cpu, 0x08007150);
    return 0;
}
// Lo mismo para sus sombras y para los objetos sueltos.
template <u32 Destino> int suelto(u32, int, ArmCpuState* cpu) {
    const int x = std::int16_t(cpu->R[0] >> 16) - 64;
    if (ram && cpu->R[1] == kTope && cpu->R[0] > kTope && !(cpu->R[0] & 0xFFFF) && x >= 240 && x < 240 + der)
        return seguir(cpu, Destino);
    return 0;
}

// ---- Giro de camara ----------------------------------------------------------

int pedido = 0;
u32 sujeto = 0;
int espera = 0;

// Orientacion de cada jugador, que el juego sigue con suavidad: 0, 180, 90 y 270.
int orientacion(u32, int, ArmCpuState* cpu) {
    const u32 jugador = cpu->R[0] & 0xFF;
    if (!ram || !pedido || jugador > 3 || dos_jugadores_camaras()) return 0;
    constexpr int vuelta[4] = {0, 2, 1, 3};
    u8& lado = ram[0x1C40 + jugador * 0xFC + 0x9F];
    if (lado < 4) lado = u8(vuelta[(vuelta[lado] + pedido) & 3]);
    pedido = 0;
    return 0;
}

// El juego gira de golpe y luego frena. Se sustituye por un giro que tambien
// arranca con suavidad y acaba en el mismo angulo.
int girar(u32, int, ArmCpuState* cpu) {
    if (!ram) return 0;
    static double ang = 0, vel = 0;
    static int escrito = -1, cuando = 0;
    const int real = s16(0x03001B08), pasado = cuadros - cuando;
    if (real != escrito || pasado < 1 || pasado > 6) { ang = real; vel = 0; }
    constexpr double fuerza = 7;
    const double dt = (pasado < 1 || pasado > 6 ? 2 : pasado) / 60.0;
    const double falta = std::remainder(std::int16_t(cpu->R[0]) - ang, 8192.0);
    vel += (fuerza * fuerza * falta - 2 * fuerza * vel) * dt;
    ang += vel * dt;
    ang -= 8192 * std::floor(ang / 8192);
    escrito = int(std::lround(ang)) & 8191; cuando = cuadros;
    const std::int16_t n = std::int16_t(escrito);
    std::memcpy(ram + 0x1B08, &n, 2);
    return volver(cpu);
}
}  // namespace

void escenario_cuadro(const gbarecomp::ExtendedViewFrameInfo& f) {
    ram = f.iwram;
    izq = int(f.extra_left); der = int(f.extra_right);
    static std::uint64_t epoca = 0;
    if (f.state_epoch != epoca) { epoca = f.state_epoch; tomas = {}; vista = {}; }
    ++cuadros;
    gba::g_ws_exact_affine_provider = exacto;
    if (!gba_mod_function_hook_enabled(id)) gba_mod_set_function_hook_enabled(id, 1);
    // Un toque gira un cuarto de vuelta; mantenerlo sigue girando.
    const u32 mando = f.host_actions & 3;
    if (mando != sujeto) { sujeto = mando; espera = 0; }
    pedido = 0;
    if (mando == 1 || mando == 2) {
        if (espera == 0) { pedido = mando == 2 ? 1 : -1; espera = 26; }
        else --espera;
    }
}

void activar_escenario() {
    gba_mod_register_function_entry_plugin(id, 0x08016684, 1, suelo);
    gba_mod_register_function_entry_plugin(id, 0x08017F00, 1, figura);
    gba_mod_register_function_entry_plugin(id, 0x080176E4, 1, girar);
    gba_mod_register_function_entry_plugin(id, 0x08011C7C, 1, paredes);
    gba_mod_register_function_entry_plugin(id, 0x08011EE6, 1, pared);
    gba_mod_register_function_entry_plugin(id, 0x0800729C, 1, personaje);
    gba_mod_register_function_entry_plugin(id, 0x08007342, 1, suelto<0x080072AC>);
    gba_mod_register_function_entry_plugin(id, 0x0800FD56, 1, suelto<0x0800FB0A>);
    gba_mod_register_function_entry_plugin(id, 0x0800673C, 1, orientacion);
}
