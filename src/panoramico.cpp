// Vista 16:9 (284x160) de Sonic Battle. Solo cambia lo que se dibuja en los
// margenes; el juego y sus partidas siguen siendo los originales.
#include "minijuego.h"
#include "panoramico.h"
#include "escenario.h"
#include "opciones.h"
#include "dialogos.h"
#include "dos_jugadores.h"
#include "rotulos.h"
#include "supersonic.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "gba_ppu.h"

namespace {
using u8 = std::uint8_t;
using u16 = std::uint16_t;

struct Vista {
    const u8 *io = nullptr, *vram = nullptr, *oam = nullptr, *pal = nullptr;
    int izq = 0, der = 0;   // columnas extra a cada lado
    int modo = 0;
    bool ciudad = false;    // mapa de la historia: tres fondos de 512x512
    bool logos = false;     // SEGA y Sonic Team
    bool minijuegos = false;  // cartel de la lista de minijuegos
    bool carta = false;     // carta de tecnica capturada
    bool espera = false;    // la carta aguarda justo fuera de la pantalla original
    bool marcador = false;  // barra de vida en combate
    std::array<bool, 4> cuadro{};  // ilustracion a pantalla completa
};
Vista v;

int leer(const u8* p, int o) { return p[o] | p[o + 1] << 8; }
int reg(int o) { return leer(v.io, o); }

// ---- Fondos de texto -------------------------------------------------------

struct Fondo {
    int cnt, ancho, alto, dx, dy;
    explicit Fondo(int bg)
        : cnt(reg(8 + bg * 2)), ancho(cnt & 0x4000 ? 512 : 256), alto(cnt & 0x8000 ? 512 : 256),
          dx(reg(0x10 + bg * 4) & 511), dy(reg(0x12 + bg * 4) & 511) {}

    // Color RGB555 en una columna de pantalla, o -1 si es transparente.
    int color(int x, int y) const {
        const int tx = (x + dx) & (ancho - 1), ty = (y + dy) & (alto - 1);
        const int bloque = (tx >> 8) + (ty >> 8) * (ancho >> 8);
        const int m = (cnt >> 8 & 31) * 0x800 + bloque * 0x800 +
                      ((ty >> 3 & 31) * 32 + (tx >> 3 & 31)) * 2;
        // Un mapa que se sale de la zona de fondos lee dibujos de sprites: no es imagen.
        if (m + 1 >= 0x10000) return -1;
        const int e = leer(v.vram, m), base = (cnt >> 2 & 3) * 0x4000;
        const int px = e & 0x400 ? 7 - (tx & 7) : tx & 7, py = e & 0x800 ? 7 - (ty & 7) : ty & 7;
        int i;
        if (cnt & 0x80) {
            const int o = base + (e & 1023) * 64 + py * 8 + px;
            i = o < 0x10000 ? v.vram[o] : 0;
        } else {
            const int o = base + (e & 1023) * 32 + py * 4 + (px >> 1);
            i = o < 0x10000 ? v.vram[o] >> (4 * (px & 1)) & 15 : 0;
            if (i) i += (e >> 12) * 16;
        }
        return i ? leer(v.pal, i * 2) & 0x7FFF : -1;
    }
    bool lleno(int x, int y) const { return color(x, y) >= 0; }
    // Pixeles opacos seguidos desde x, avanzando de paso en paso.
    int tramo(int x, int paso, int y, int tope) const {
        int n = 0;
        while (n < tope && lleno(x + n * paso, y)) ++n;
        return n;
    }
};

int distancia(int a, int b) {
    int d = 0;
    for (int s = 0; s < 15; s += 5) d += std::abs((a >> s & 31) - (b >> s & 31));
    return d;
}

// Una ilustracion de 240 columnas que no continua por los lados. Los fondos que
// se repiten sin costura (los ladrillos de los menus) no lo son.
bool es_cuadro(const Fondo& f) {
    if (f.ancho != 256) return false;
    int costura = 0, interior = 0;
    bool cortado = false;
    for (int y = 0; y < 160; y += 2) {
        for (int x = 0; x < 240; x += 24) if (!f.lleno(x, y)) return false;
        if (!f.lleno(239, y)) return false;
        if (!f.lleno(240, y) || !f.lleno(255, y)) { cortado = true; continue; }
        const int borde = 255 - f.dx;  // ultima columna del mapa
        costura += distancia(f.color(borde, y), f.color(borde + 1, y));
        for (int k : {40, 90, 140, 190})
            interior += distancia(f.color(borde + k, y), f.color(borde + k + 1, y));
    }
    return cortado || costura > interior + 240;
}

// Filas de cada fondo que son barra o panel pegado al borde: alguna fila larga y
// las contiguas, para que un remate ondulado o en diagonal no quede escalonado.
std::array<std::array<std::array<bool, 160>, 2>, 4> barra;

void buscar_barras(const Fondo& f, int bg) {
    for (int l = 0; l < 2; ++l) {
        const int larga = l ? 120 : 64, corta = l ? 24 : 8;
        std::array<int, 160> n{};
        for (int y = 0; y < 160; ++y) {
            n[y] = f.tramo(l ? 239 : 0, l ? -1 : 1, y, larga);
            // Llega hasta el final del mapa: es una forma que sigue, aunque sea su punta.
            if (l && n[y] && f.tramo(240, 1, y, 16) == 16) n[y] = std::max(n[y], corta);
        }
        auto& fila = barra[bg][l];
        for (int y = 0; y < 160; ++y) fila[y] = n[y] >= larga;
        for (int y = 1; y < 160; ++y) fila[y] = fila[y] || (fila[y - 1] && n[y] >= corta);
        for (int y = 158; y >= 0; --y) fila[y] = fila[y] || (fila[y + 1] && n[y] >= corta);
    }
}

struct Margen { int real = 0; int modo = 0; };  // modo: 0 vacio, 1 prolongar, 2 espejo, 3 libre
struct Fila { std::uint64_t clave = ~0ull; Margen lado[2]; };
std::array<Fila, 4> filas;
std::uint64_t cuadro_actual = 0;

Margen medir(const Fondo& f, int bg, int y, bool derecha) {
    Margen m;
    const int extra = derecha ? v.der : v.izq;
    const int borde = derecha ? 239 : 0, fuera = derecha ? 1 : -1;
    if (v.cuadro[bg]) { m.modo = 2; return m; }
    if (!f.lleno(borde, y)) return m;
    // Un dibujo suelto solo ensena la parte que el mapa ya tenia fuera de pantalla.
    m.real = f.tramo(borde + fuera, fuera, y, extra);
    if (m.real >= extra) { m.modo = 3; return m; }
    if (!barra[bg][derecha][y]) return m;
    if (!derecha) m.real = 0;
    if (m.real == 0 || m.real >= 255 - 239) m.modo = 1;
    return m;
}

int fondo_x(int bg, int salida, int y, int* x) {
    const int hx = salida - v.izq;
    if (v.ciudad && bg) return 0;
    const Fondo f(bg);
    // El marco y el circuito ya siguen por los lados; el texto solo existe en la primera mitad.
    if (v.carta) return bg == 0 && ((hx + f.dx) & 511) >= 256 ? -1 : 0;
    // Capa del personaje en las pantallas de seleccion: esta recortada a la
    // derecha, asi que se lleva entera al borde nuevo.
    if (f.ancho == 512) { *x = hx - v.der; return 1; }
    if (hx >= 0 && hx < 240) return 0;
    Fila& fila = filas[bg];
    const std::uint64_t clave = cuadro_actual << 20 | std::uint64_t(y & 255) << 9 | unsigned(f.dx);
    if (fila.clave != clave) {
        fila.clave = clave;
        fila.lado[0] = medir(f, bg, y, false);
        fila.lado[1] = medir(f, bg, y, true);
    }
    const bool derecha = hx >= 240;
    const Margen& m = fila.lado[derecha];
    const int lejos = derecha ? hx - 239 : -hx;
    if (m.modo == 3 || lejos <= m.real) return 0;
    if (m.modo == 1) { *x = derecha ? 239 + m.real : 0; return 1; }
    if (m.modo == 2) { *x = derecha ? 240 - lejos : lejos - 1; return 1; }
    return -1;
}

// Columnas seguidas con la misma respuesta de fondo_x: lo que ya se veia en 240 no cambia, y asi se
// pregunta una vez por linea y no por pixel.
int fondo_tramo(int bg, int hx, int, int* columnas, int* renglones) {
    *renglones = 1;
    if (v.ciudad && bg) *columnas = 240 + v.izq + v.der;
    else if (!v.carta && hx >= 0 && hx < 240 && !(reg(8 + bg * 2) & 0x4000)) *columnas = 240 - hx;
    else return 0;
    return 1;
}

// ---- Sprites ---------------------------------------------------------------

struct Sprite {
    int x, y, w, h, tile, pri, pal; bool hf, vf, vale;
    explicit Sprite(int n) {
        static constexpr u8 W[3][4] = {{8,16,32,64},{16,32,32,64},{8,8,16,32}};
        static constexpr u8 H[3][4] = {{8,16,32,64},{8,8,16,32},{16,32,32,64}};
        const int a = leer(v.oam, n * 8), b = leer(v.oam, n * 8 + 2), c = leer(v.oam, n * 8 + 4);
        const int forma = a >> 14;
        vale = !(a & 0x2300) && !(a & 0x0C00) && forma != 3;  // sin escala, 16 colores, normal
        w = vale ? W[forma][b >> 14] : 0; h = vale ? H[forma][b >> 14] : 0;
        x = b & 511; if (x >= 256) x -= 512;
        y = a & 255; if (y >= 160) y -= 256;
        hf = b & 0x1000; vf = b & 0x2000;
        tile = c & 1023; pri = c >> 10 & 3; pal = c >> 12;
    }
    int color(int hx, int hy) const {
        if (!vale || hx < x || hx >= x + w || hy < y || hy >= y + h) return -1;
        int px = hx - x, py = hy - y;
        if (hf) px = w - 1 - px;
        if (vf) py = h - 1 - py;
        const int fila = reg(0) & 0x40 ? w / 8 : 32;
        const int t = (tile + (py >> 3) * fila + (px >> 3)) & 1023;
        const int i = v.vram[0x10000 + t * 32 + (py & 7) * 4 + ((px & 7) >> 1)] >> (4 * (px & 1)) & 15;
        return i ? leer(v.pal, 0x200 + (pal * 16 + i) * 2) & 0x7FFF : -1;
    }
};

// Rotulos de combate: bandas negras y panel de ataques (paleta 14, delante).
bool es_rotulo(const Sprite& s) { return s.vale && s.pri == 0 && s.pal == 14; }
// Al reaparecer entra desde arriba: ahi se reconoce por su dibujo.
bool es_vida(const Sprite& s) { return es_rotulo(s) && s.y + s.h <= 24 && (s.y >= -8 || (s.y >= -40 && s.tile >= 0x340 && s.tile < 0x394)); }

// La barra de vida se pega al borde nuevo. Asi las piezas que el juego esconde a
// la izquierda siguen fuera de la pantalla.
int sprite_x(int n, u16 attr0, u16 attr1, u16 attr2, int* x) {
    // Justo a la derecha del borde: el campo de 9 bits lo leeria como negativo.
    const bool segunda = v.marcador && dos_jugadores() && (attr2 >> 12) == 2 && !(attr2 & 0xC00) && ((attr0 + 48) & 255) < 72;
    if (const int bruto = attr1 & 511; !segunda && bruto >= 256 && bruto < 240 + v.der) {
        *x = v.espera ? 300 : bruto;
        return 1;
    }
    if (!v.marcador) return 0;
    // La barra del jugador 2 lleva otra paleta y se pega al borde derecho.
    if (segunda) { const int bruto = attr1 & 511; *x = (bruto >= 448 ? bruto - 512 : bruto) + v.der; return 1; }
    if ((attr2 & 0xFC00) != 0xE000) return 0;   // paleta 14 y delante, como pide es_rotulo()
    const Sprite s(n);
    if (!es_vida(s)) return 0;
    *x = s.x - v.izq;
    return 1;
}

const gba::WsMarginObjPixel* sprite_margen(int y, int* izquierda, int* ancho) {
    static std::array<gba::WsMarginObjPixel, 512> linea;
    if ((v.modo != 2 && !(v.minijuegos && y < 34)) || v.logos || y < 0 || y >= 160) return nullptr;
    int c[2] = {-1, -1}, orden[2] = {127, 127}, pri[2] = {0, 0};
    for (int n = 0; n < 128 && (c[0] < 0 || c[1] < 0); ++n) {
        // Se llama en cada linea: se descarta antes de mirar lo demas del sprite.
        if (!v.minijuegos && (v.oam[n * 8 + 5] & 0xFC) != 0xE0) continue;
        const Sprite s(n);
        if (!v.minijuegos && (!es_rotulo(s) || (v.marcador && es_vida(s)))) continue;
        for (int l = 0; l < (v.minijuegos ? 1 : 2); ++l)
            if (c[l] < 0 && (c[l] = s.color(l ? 255 : 0, y)) >= 0) { orden[l] = n; pri[l] = s.pri; }
    }
    if (c[0] < 0 && c[1] < 0) return nullptr;
    *izquierda = -v.izq; *ancho = 240 + v.izq + v.der;
    for (int i = 0; i < *ancho; ++i) {
        auto& p = linea[i];
        p = {};
        const int hx = i - v.izq, l = hx >= 240;
        if ((hx < 0 || hx >= 256) && c[l] >= 0) {
            p.color = u16(c[l]); p.priority = u8(pri[l]); p.order = u8(orden[l]);
        }
    }
    return linea.data();
}

// Los logos usan un fondo de 256 columnas: se continua su color liso.
int logo_pixel(int x, int, u16* color) {
    if (!v.logos || (x >= 0 && x < 256)) return 0;
    int c = leer(v.pal, v.vram[(reg(0x0C) >> 2 & 3) * 0x4000 +
                               v.vram[(reg(0x0C) >> 8 & 31) * 0x800] * 64] * 2);
    const int efecto = reg(0x50) >> 6 & 3, k = std::min(reg(0x54) & 31, 16);
    if (efecto >= 2 && reg(0x50) & 8) {
        int r = 0;
        for (int s = 0; s < 15; s += 5) {
            int p = c >> s & 31;
            p += efecto == 2 ? (31 - p) * k / 16 : -(p * k / 16);
            r |= p << s;
        }
        c = r;
    }
    *color = u16(c & 0x7FFF);
    return 1;
}

void cada_cuadro(const gbarecomp::ExtendedViewFrameInfo* i) {
    ++cuadro_actual;
    minijuego_cuadro();
    if (!en_minijuego()) {   // Mine Hunt usa la misma memoria para otras cosas
        escenario_cuadro(*i);
        opciones_cuadro();
        rotulos_cuadro();
        dos_jugadores_cuadro(i->iwram, int(std::min(i->extra_left, i->extra_right)));
        supersonic_cuadro();
        dialogos_cuadro(i->host_actions, i->iwram);
    }
    gba::g_ws_pillarbox = gba::g_ws_pillarbox_left = gba::g_ws_pillarbox_right = 0;
    gba::g_ws_native_view_left = -1;
    const bool ancha = i->view_width > 240 && i->io && i->vram && i->oam && i->pal;
    gba::g_ws_bg_x_provider = ancha ? fondo_x : nullptr;
    gba::g_ws_bg_span_provider = ancha ? fondo_tramo : nullptr;
    gba::g_ws_obj_attr_x_provider = ancha ? sprite_x : nullptr;
    gba::g_ws_obj_margin_provider = ancha ? sprite_margen : nullptr;
    gba::g_ws_ui_pixel_provider = nullptr;
    if (!ancha) return;
    v = {};
    v.io = i->io; v.vram = i->vram; v.oam = i->oam; v.pal = i->pal;
    v.izq = int(i->extra_left); v.der = int(i->extra_right);
    const int lcd = reg(0);
    v.modo = lcd & 7;
    if (v.modo <= 1) {
        v.ciudad = v.modo == 0 && (lcd & 0x0E00) == 0x0E00 && (reg(0x0A) & reg(0x0C) & reg(0x0E) & 0xC000) == 0xC000;
        if (v.ciudad) {
            // Al llegar al limite del mapa se descentra la vista, no se da la vuelta.
            const int total = v.izq + v.der, dx = reg(0x1C) & 511;
            const int izq = std::clamp(v.izq, std::max(0, total - (512 - 240 - dx)), std::max(0, std::min(total, dx)));
            gba::g_ws_native_view_left = v.izq = izq;
            v.der = total - izq;
        }
        v.minijuegos = v.modo == 0 && reg(8) == 0x1F00 && reg(0x0A) == 0x1E00 && reg(0x0C) == 0x1D02 && reg(0x0E) == 0x1C03;
        v.carta = v.modo == 0 && reg(8) == 0x5F02 && reg(0x0A) == 0x5D02 && reg(0x0C) == 0x1C03 && reg(0x0E) == 0x1B03;
        for (int n = 0; v.carta && n < 128; ++n)
            v.espera |= (leer(v.oam, n * 8) & 0xC300) == 0 && (leer(v.oam, n * 8 + 2) & 0xC1FF) == 0xC100;
        for (int bg = 0; bg < (v.modo ? 2 : 4); ++bg)
            if (lcd >> (8 + bg) & 1) {
                const Fondo f(bg);
                v.cuadro[bg] = es_cuadro(f);
                if (f.ancho == 256 && !v.cuadro[bg]) buscar_barras(f, bg);
            }
    } else if (v.modo == 2) {
        v.logos = reg(0x0C) == 0x4E80 && reg(0x0E) == 0x5E8A;
        if (v.logos) gba::g_ws_ui_pixel_provider = logo_pixel;   // por pixel: solo cuando hace falta
        const Sprite s(0);
        v.marcador = es_vida(s) && s.w == 64 && s.h == 32;
    }
}
}  // namespace

void activar_panoramico(gbarecomp::RunOptions& options) {
    activar_escenario();
    activar_opciones();
    activar_dialogos();
    activar_rotulos();
    activar_dos_jugadores();
    activar_supersonic();
    activar_minijuego();
    options.max_view_width = 284;
    options.launcher_expose_widescreen = true;
    options.widescreen_view_width = 284;
    options.extended_view_frame = cada_cuadro;
}
