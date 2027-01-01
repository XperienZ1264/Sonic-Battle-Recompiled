// Los titulos de los menus son dibujos, y el juego solo los trae en japones y en ingles. Aqui se
// recrean en frances, aleman, espanol e italiano: un alfabeto propio de trazo grueso se inclina,
// se sombrea y se perfila con los colores del dibujo original y se escribe en su mismo hueco de la
// memoria de video. Cada titulo se reconoce comparando esa memoria con el dibujo de la ROM, asi que
// da igual quien lo cargue, y al cambiar de idioma se rehace al momento.
#include "rotulos.h"
#include "red.h"
#include "trigono.h"
#include "dos_jugadores.h"
#include "supersonic.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "mod_function_hooks.h"
#include "runtime.h"
#include "runtime_arm.h"

namespace {
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;

constexpr u32 kIdioma = 0x03002187;
constexpr const char* id = "rotulos";

// ---- Alfabeto ------------------------------------------------------------------------------
// Poligonos en una casilla de 10 de alto; los siguientes al primero son huecos ('+' = trazo mas).

struct P { float x, y; };
struct Trazo { std::vector<P> p; bool hueco; };
struct Letra { float ancho; std::vector<Trazo> t; };

const std::map<char, Letra>& alfabeto() {
    static const std::map<char, Letra> a = [] {
        std::map<char, Letra> m;
        const auto l = [&](char c, float ancho, std::initializer_list<Trazo> t) { m[c] = {ancho, t}; };
        const Trazo panza{{{3.6f, 2.7f}, {5.2f, 2.7f}, {5.2f, 4.2f}, {3.6f, 4.2f}}, true};
        const Trazo ojo{{{4.1f, 3}, {5.3f, 3}, {5.9f, 4}, {5.9f, 6}, {5.3f, 7}, {4.1f, 7}, {3.5f, 6}, {3.5f, 4}}, true};
        const Trazo rueda{{{2.4f, 0}, {7, 0}, {9.4f, 2.4f}, {9.4f, 7.6f}, {7, 10}, {2.4f, 10}, {0, 7.6f}, {0, 2.4f}}, false};
        l('A', 9.8f, {{{{0, 10}, {2.3f, 0}, {7.3f, 0}, {9.8f, 10}, {6.3f, 10}, {5.9f, 8.1f}, {3.8f, 8.1f}, {3.4f, 10}}, false},
                      {{{4.1f, 5.9f}, {4.8f, 2.7f}, {5.6f, 5.9f}}, true}});
        l('B', 9, {{{{0, 0}, {6.6f, 0}, {8.4f, 1.4f}, {8.4f, 3.8f}, {7.4f, 4.9f}, {9, 6.2f}, {9, 8.6f}, {7.2f, 10}, {0, 10}}, false},
                   {{{3.4f, 2.3f}, {5.2f, 2.3f}, {5.2f, 3.6f}, {3.4f, 3.6f}}, true},
                   {{{3.4f, 6.2f}, {5.5f, 6.2f}, {5.5f, 7.6f}, {3.4f, 7.6f}}, true}});
        l('C', 8.8f, {{{{2, 0}, {8.4f, 0}, {8.6f, 3.1f}, {5, 3.1f}, {3.9f, 4.2f}, {3.9f, 5.9f}, {5, 6.9f}, {8.8f, 6.9f}, {8.6f, 10}, {2, 10}, {0, 8}, {0, 2}}, false}});
        l('D', 9, {{{{0, 0}, {6.2f, 0}, {9, 2.6f}, {9, 7.4f}, {6.2f, 10}, {0, 10}}, false},
                   {{{3.5f, 3}, {5, 3}, {5.6f, 4}, {5.6f, 6}, {5, 7}, {3.5f, 7}}, true}});
        l('E', 8.2f, {{{{0, 0}, {8, 0}, {8, 2.8f}, {3.7f, 2.8f}, {3.7f, 3.8f}, {7.2f, 3.8f}, {7.2f, 6.1f}, {3.7f, 6.1f}, {3.7f, 7.1f}, {8.2f, 7.1f}, {8.2f, 10}, {0, 10}}, false}});
        l('F', 8, {{{{0, 0}, {8, 0}, {8, 2.9f}, {3.7f, 2.9f}, {3.7f, 4}, {7.2f, 4}, {7.2f, 6.7f}, {3.7f, 6.7f}, {3.7f, 10}, {0, 10}}, false}});
        l('G', 9.2f, {{{{2, 0}, {8.4f, 0}, {8.6f, 2.9f}, {5, 2.9f}, {3.8f, 4}, {3.8f, 6}, {4.8f, 7.2f}, {5.8f, 7.2f}, {5.8f, 6.4f}, {4.9f, 6.4f}, {4.9f, 4.2f}, {9.2f, 4.2f}, {9.2f, 10}, {2, 10}, {0, 8}, {0, 2}}, false}});
        l('H', 9.2f, {{{{0, 0}, {3.6f, 0}, {3.6f, 3.4f}, {5.6f, 3.4f}, {5.6f, 0}, {9.2f, 0}, {9.2f, 10}, {5.6f, 10}, {5.6f, 6.6f}, {3.6f, 6.6f}, {3.6f, 10}, {0, 10}}, false}});
        l('I', 5.6f, {{{{0, 0}, {5.6f, 0}, {5.6f, 2.7f}, {4.6f, 2.9f}, {4.6f, 7.1f}, {5.6f, 7.3f}, {5.6f, 10}, {0, 10}, {0, 7.3f}, {1, 7.1f}, {1, 2.9f}, {0, 2.7f}}, false}});
        l('J', 8.2f, {{{{3, 0}, {8.2f, 0}, {8.2f, 7.6f}, {6, 10}, {1.8f, 10}, {0, 8.2f}, {0, 5.8f}, {3.2f, 5.8f}, {3.5f, 7}, {4.6f, 7}, {4.6f, 2.8f}, {3, 2.8f}}, false}});
        l('K', 9.6f, {{{{0, 0}, {3.5f, 0}, {3.5f, 3.4f}, {5.4f, 0}, {9.2f, 0}, {6.7f, 4.6f}, {9.6f, 10}, {5.7f, 10}, {3.5f, 6.2f}, {3.5f, 10}, {0, 10}}, false}});
        l('L', 8, {{{{0, 0}, {3.7f, 0}, {3.7f, 6.9f}, {8, 6.9f}, {8, 10}, {0, 10}}, false}});
        l('M', 12, {{{{0, 10}, {0.8f, 0}, {4.4f, 0}, {6, 3.8f}, {7.6f, 0}, {11.2f, 0}, {12, 10}, {8.6f, 10}, {8.3f, 5}, {6.9f, 8.4f}, {5.1f, 8.4f}, {3.7f, 5}, {3.4f, 10}}, false}});
        l('N', 9.4f, {{{{0, 0}, {3.6f, 0}, {6, 4.4f}, {6, 0}, {9.4f, 0}, {9.4f, 10}, {6, 10}, {3.4f, 5.4f}, {3.4f, 10}, {0, 10}}, false}});
        l('O', 9.4f, {rueda, ojo});
        l('P', 8.8f, {{{{0, 0}, {6.6f, 0}, {8.8f, 2}, {8.8f, 5}, {6.8f, 7}, {3.6f, 7}, {3.6f, 10}, {0, 10}}, false}, panza});
        l('Q', 10, {rueda, ojo, {{{5, 6.8f}, {7.6f, 6}, {10, 9.4f}, {8, 11}}, false}});
        l('R', 9.4f, {{{{0, 0}, {6.6f, 0}, {8.8f, 2}, {8.8f, 4.6f}, {7.4f, 6}, {9.4f, 10}, {5.6f, 10}, {4.2f, 7}, {3.6f, 7}, {3.6f, 10}, {0, 10}}, false}, panza});
        l('S', 8.6f, {{{{1.8f, 0}, {8.1f, 0}, {8.1f, 2.9f}, {4.4f, 2.9f}, {4.1f, 3.5f}, {7, 3.8f}, {8.6f, 5.4f}, {8.6f, 8.2f}, {6.8f, 10}, {0.2f, 10}, {0.2f, 7.1f}, {4.4f, 7.1f}, {4.7f, 6.5f}, {1.6f, 6.1f}, {0, 4.6f}, {0, 1.8f}}, false}});
        l('T', 9, {{{{0, 0}, {9, 0}, {9, 3}, {6.4f, 3}, {6.4f, 10}, {2.7f, 10}, {2.7f, 3}, {0, 3}}, false}});
        l('U', 9.2f, {{{{0, 0}, {3.5f, 0}, {3.5f, 6.2f}, {4.2f, 7}, {5.1f, 7}, {5.8f, 6.2f}, {5.8f, 0}, {9.2f, 0}, {9.2f, 7.6f}, {7, 10}, {2.3f, 10}, {0, 7.6f}}, false}});
        l('V', 9.7f, {{{{0, 0}, {3.7f, 0}, {4.9f, 5.6f}, {6.1f, 0}, {9.7f, 0}, {6.9f, 10}, {2.9f, 10}}, false}});
        l('W', 12.4f, {{{{0, 0}, {3.4f, 0}, {4.1f, 5}, {5.2f, 1.5f}, {7.2f, 1.5f}, {8.3f, 5}, {9, 0}, {12.4f, 0}, {10.6f, 10}, {7.5f, 10}, {6.2f, 6.4f}, {4.9f, 10}, {1.8f, 10}}, false}});
        l('X', 9.8f, {{{{0, 0}, {3.9f, 0}, {4.8f, 2.6f}, {5.8f, 0}, {9.6f, 0}, {7, 5}, {9.8f, 10}, {5.8f, 10}, {4.8f, 7.4f}, {3.8f, 10}, {0, 10}, {2.7f, 5}}, false}});
        l('Y', 9.4f, {{{{0, 0}, {3.7f, 0}, {4.7f, 2.8f}, {5.8f, 0}, {9.4f, 0}, {6.5f, 6}, {6.5f, 10}, {2.9f, 10}, {2.9f, 6}}, false}});
        l('Z', 8.6f, {{{{0, 0}, {8.4f, 0}, {8.4f, 3}, {4.9f, 7}, {8.6f, 7}, {8.6f, 10}, {0, 10}, {0, 7.1f}, {3.6f, 3}, {0, 3}}, false}});
        l('-', 5, {{{{0, 3.7f}, {5, 3.7f}, {5, 6.6f}, {0, 6.6f}}, false}});
        l('!', 4.4f, {{{{0.4f, 0}, {4.4f, 0}, {3.6f, 6.4f}, {0.8f, 6.4f}}, false}, {{{0.4f, 7.4f}, {3.6f, 7.4f}, {3.6f, 10}, {0.4f, 10}}, false}});
        l('1', 6.4f, {{{{1.6f, 0}, {5, 0}, {5, 7.2f}, {6.4f, 7.2f}, {6.4f, 10}, {0, 10}, {0, 7.2f}, {1.5f, 7.2f}, {1.5f, 3.4f}, {0, 3.4f}, {0, 1.2f}}, false}});
        l('2', 8.8f, {{{{1.8f, 0}, {6.8f, 0}, {8.6f, 1.8f}, {8.6f, 4.4f}, {5, 7.1f}, {8.8f, 7.1f}, {8.8f, 10}, {0, 10}, {0, 6.9f}, {5.2f, 3.6f}, {5.2f, 2.8f}, {3.6f, 2.8f}, {3.6f, 3.6f}, {0, 3.6f}, {0, 1.8f}}, false}});
        l('?', 8, {{{{1.8f, 0}, {6, 0}, {8, 1.9f}, {8, 4}, {5.8f, 5.6f}, {5.8f, 6.6f}, {2.7f, 6.6f}, {2.7f, 4.6f}, {4.6f, 3.6f}, {4.6f, 2.7f}, {3.4f, 2.7f}, {3.4f, 3.4f}, {0, 3.4f}, {0, 1.7f}}, false},
                    {{{2.7f, 7.4f}, {5.8f, 7.4f}, {5.8f, 10}, {2.7f, 10}}, false}});
        l('q', 8, {{{{6.2f, 10}, {2, 10}, {0, 8.1f}, {0, 6}, {2.2f, 4.4f}, {2.2f, 3.4f}, {5.3f, 3.4f}, {5.3f, 5.4f}, {3.4f, 6.4f}, {3.4f, 7.3f}, {4.6f, 7.3f}, {4.6f, 6.6f}, {8, 6.6f}, {8, 8.3f}}, false},
                    {{{5.3f, 2.6f}, {2.2f, 2.6f}, {2.2f, 0}, {5.3f, 0}}, false}});
        l('i', 4.4f, {{{{0.4f, 10}, {4.4f, 10}, {3.6f, 3.6f}, {0.8f, 3.6f}}, false}, {{{0.8f, 0}, {4, 0}, {4, 2.6f}, {0.8f, 2.6f}}, false}});
        l('.', 3.4f, {{{{0, 6.8f}, {3.4f, 6.8f}, {3.2f, 10}, {0.2f, 10}}, false}});
        l('o', 6.4f, {{{{1.8f, 0}, {4.6f, 0}, {6.4f, 1.8f}, {6.4f, 4.4f}, {4.6f, 6.2f}, {1.8f, 6.2f}, {0, 4.4f}, {0, 1.8f}}, false},
                      {{{2.4f, 2}, {4, 2}, {4, 4.2f}, {2.4f, 4.2f}}, true}});
        l('\'', 3, {{{{0, 0}, {3, 0}, {2, 4}, {0, 4}}, false}});
        // Tildes: se dibujan sobre una letra mas baja, dentro de la misma altura.
        l(1, 0, {{{{-0.6f, 2.4f}, {0.8f, 0}, {4, 0}, {1.6f, 2.4f}}, false}});                                       // aguda
        l(2, 0, {{{{-1.6f, 2.4f}, {-4, 0}, {-0.8f, 0}, {0.6f, 2.4f}}, false}});                                     // grave
        l(3, 0, {{{{-3, 2.4f}, {-1.2f, 0}, {1.2f, 0}, {3, 2.4f}, {0.9f, 2.4f}, {0, 1.4f}, {-0.9f, 2.4f}}, false}}); // circunfleja
        l(4, 0, {{{{-3.2f, 0}, {-0.7f, 0}, {-0.7f, 2.3f}, {-3.2f, 2.3f}}, false}, {{{0.7f, 0}, {3.2f, 0}, {3.2f, 2.3f}, {0.7f, 2.3f}}, false}}); // dieresis
        l(5, 0, {{{{-3.4f, 2.3f}, {-3.4f, 0.8f}, {-1.6f, 0}, {1.2f, 0.7f}, {3.4f, 0}, {3.4f, 1.5f}, {1.4f, 2.3f}, {-1.2f, 1.6f}}, false}});      // ene
        return m;
    }();
    return a;
}

struct Signo { char letra; char tilde; };
std::vector<Signo> signos(const char* s) {
    static const std::map<std::string, Signo> esp = {
        {"Á", {'A', 1}}, {"É", {'E', 1}}, {"Í", {'I', 1}}, {"Ó", {'O', 1}}, {"Ú", {'U', 1}}, {"À", {'A', 2}},
        {"È", {'E', 2}}, {"Î", {'I', 3}}, {"Ê", {'E', 3}}, {"Ä", {'A', 4}}, {"Ö", {'O', 4}}, {"Ü", {'U', 4}},
        {"Ñ", {'N', 5}}, {"¡", {'i', 0}}, {"¿", {'q', 0}}, {"º", {'o', 0}}};
    std::vector<Signo> r;
    for (; *s; ++s) {
        if (u8(*s) < 0x80) { r.push_back({*s, 0}); continue; }
        const auto f = esp.find(std::string(s, 2));
        if (f != esp.end()) r.push_back(f->second);
        ++s;
    }
    return r;
}

// ---- Pintura -------------------------------------------------------------------------------

struct Estilo {
    std::array<P, 4> tonos;     // (altura relativa a la que empieza, color)
    u8 borde, suave, fuera;     // canto en sombra, pixeles a medias, contorno
    int grueso, sombra;         // ancho del contorno y caida hacia abajo
    float baile;                // cuanto se inclinan las letras
    // Solo en los carteles de combate:
    u8 filo = 0, orla = 0;      // linea fina pegada a la letra y otra por fuera del contorno
    int canto = 1, caida = 0;   // ancho del canto y sombra negra (color 1) hacia la derecha
    float trama = 0;            // mezcla de tonos en damero
};
struct Lienzo {
    int w, h;
    std::vector<u8> p;
    u8 get(int x, int y) const { return x < 0 || y < 0 || x >= w || y >= h ? 0 : p[size_t(y * w + x)]; }
    void set(int x, int y, u8 c) { if (x >= 0 && y >= 0 && x < w && y < h) p[size_t(y * w + x)] = c; }
};
struct Caja { float x0, y0, x1, y1; int ajuste; };   // ajuste: -1 izquierda, 0 centro, 1 derecha

bool dentro(const std::vector<P>& p, float x, float y) {
    bool d = false;
    for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++)
        if ((p[i].y > y) != (p[j].y > y) && x < (p[j].x - p[i].x) * (y - p[i].y) / (p[j].y - p[i].y) + p[i].x) d = !d;
    return d;
}

void pintar(Lienzo& l, const char* texto, const Caja& caja, const Estilo& e) {
    const auto s = signos(texto);
    const float alto = caja.y1 - caja.y0, sep = std::max(1.f, float(e.grueso) * .6f);
    float suma = 0, huecos = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i].letra == ' ') { suma += 4; continue; }
        suma += alfabeto().at(s[i].letra).ancho;
        huecos += i ? sep : 0;
    }
    const float ex = std::min(alto / 10 * 1.04f, (caja.x1 - caja.x0 - huecos) / suma), ey = alto / 10;
    const float total = suma * ex + huecos;
    float x = caja.ajuste < 0 ? caja.x0 : caja.ajuste > 0 ? caja.x1 - total : (caja.x0 + caja.x1 - total) / 2;

    constexpr int M = 6;
    std::vector<float> cubre(size_t(l.w * l.h), 0.f), altura(size_t(l.w * l.h), 0.f);
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i].letra == ' ') { x += 4 * ex; continue; }
        const Letra& letra = alfabeto().at(s[i].letra);
        // Baile fijo por posicion: siempre sale el mismo dibujo.
        const float giro = e.baile * (float((i * 7 + 3) % 5) - 2) * .02f, sube = e.baile * (float((i * 5 + 1) % 3) - 1) * .35f;
        const float cx = x + letra.ancho * ex / 2, cy = (caja.y0 + caja.y1) / 2 + sube, baja = s[i].tilde ? 2.9f : 0.f;
        const float co = float(trigono::coseno(giro)), si = float(trigono::seno(giro));
        for (int py = int(caja.y0) - 3; py < int(caja.y1) + 4; ++py)
            for (int px = int(x) - 3; px < int(x + letra.ancho * ex) + 4; ++px) {
                if (px < 0 || py < 0 || px >= l.w || py >= l.h) continue;
                int n = 0;
                float v = 0;
                for (int k = 0; k < M * M; ++k) {
                    const float dx = float(px) + (float(k % M) + .5f) / M - cx, dy = float(py) + (float(k / M) + .5f) / M - cy;
                    const float gx = (dx * co + dy * si) / ex + letra.ancho / 2, gy = (dy * co - dx * si) / ey + 5;
                    bool si_ = false;
                    const float ly = baja > 0 ? (gy - baja) * 10 / (10 - baja) : gy;
                    for (const auto& t : letra.t) if (dentro(t.p, gx, ly)) si_ = !t.hueco;
                    if (!si_ && s[i].tilde)
                        for (const auto& t : alfabeto().at(s[i].tilde).t) if (dentro(t.p, gx - letra.ancho / 2, gy)) si_ = true;
                    if (si_) { ++n; v += gy / 10; }
                }
                const size_t q = size_t(py * l.w + px);
                const float c = float(n) / (M * M);
                if (n && c > cubre[q]) { cubre[q] = c; altura[q] = v / float(n); }
            }
        x += letra.ancho * ex + sep;
    }
    const auto c = [&](int px, int py) { return px < 0 || py < 0 || px >= l.w || py >= l.h ? 0.f : cubre[size_t(py * l.w + px)]; };
    constexpr float kLleno = .62f, kMedio = .36f;
    // Contornos, de fuera adentro. El principal cae tambien por debajo, como sombra.
    const auto contorno = [&](int grueso, int sombra, int dx, int dy, u8 color) {
        if (!color) return;
        for (int y = 0; y < l.h; ++y)
            for (int px = 0; px < l.w; ++px) {
                bool f = false;
                for (int j = -grueso - sombra; j <= grueso && !f; ++j)
                    for (int i = -grueso; i <= grueso && !f; ++i) {
                        const int jj = j < 0 ? std::min(0, j + sombra) : j;
                        f = i * i + jj * jj <= grueso * grueso + 1 && c(px + i - dx, y + j - dy) >= kMedio;
                    }
                if (f) l.set(px, y, color);
            }
    };
    if (e.caida) contorno(e.grueso, 0, e.caida, e.caida / 2, 1);
    contorno(e.grueso + 1, e.sombra, 0, 0, e.orla);
    contorno(e.grueso, e.sombra, 0, 0, e.fuera);
    contorno(1, 0, 0, 0, e.filo);
    for (int y = 0; y < l.h; ++y)
        for (int px = 0; px < l.w; ++px) {
            const float k = c(px, y);
            if (k < kMedio) continue;
            if (k < kLleno) { if (e.suave) l.set(px, y, e.suave); continue; }
            u8 tono = 0;
            const float a = altura[size_t(y * l.w + px)] + ((px + y) & 1 ? e.trama : -e.trama);
            for (const P& t : e.tonos) if (a >= t.x || &t == &e.tonos[0]) tono = u8(t.y);
            for (int q = 1; e.borde && q <= e.canto; ++q)
                if (c(px, y + q) < kMedio || c(px + q, y) < kMedio) tono = e.borde;
            l.set(px, y, tono);
        }
}

// Letra de 3x5 pixeles de las cartas: dos renglones, como en el dibujo original.
void menuda(Lienzo& l, const std::string& texto) {
    static const std::map<char, std::array<u8, 5>> letra = {
        {'A', {7, 5, 7, 5, 5}}, {'C', {7, 4, 4, 4, 7}}, {'D', {6, 5, 5, 5, 6}}, {'E', {7, 4, 7, 4, 7}}, {'F', {7, 4, 7, 4, 4}},
        {'K', {5, 5, 6, 5, 5}}, {'L', {4, 4, 4, 4, 7}}, {'M', {5, 7, 7, 5, 5}}, {'O', {7, 5, 5, 5, 7}}, {'P', {7, 5, 7, 4, 4}},
        {'R', {7, 5, 6, 5, 5}}, {'S', {7, 4, 7, 1, 7}}, {'T', {7, 2, 2, 2, 2}}, {'U', {5, 5, 5, 5, 7}}, {'V', {5, 5, 5, 5, 2}},
        {'Z', {7, 1, 2, 4, 7}}, {'I', {1, 1, 1, 1, 1}}, {'.', {0, 0, 0, 0, 1}}, {':', {0, 1, 0, 1, 0}}};
    int x = 5, y = 7;
    for (char k : texto) {
        if (k == '|') { x = 5; y = 14; continue; }
        const int w = k == 'I' || k == '.' || k == ':' ? 1 : 3;
        for (int j = 0; j < 5; ++j) for (int i = 0; i < w; ++i) if (letra.at(k)[size_t(j)] >> (w - 1 - i) & 1) l.set(x + i, y + j, 15);
        x += w + 1;
    }
}

// ---- Titulos -------------------------------------------------------------------------------

struct Pieza { int tile, w, h, x, y = 0; };
struct Titulo {
    u32 rom; bool comprimido; u32 desde, destino;   // `desde`: byte del dibujo dentro del bloque
    std::vector<Pieza> piezas; int alto;
    int estilo; Caja caja;
    std::array<const char*, 4> texto;               // fr, de, es, it; '|' separa dos renglones
    void (*fondo)(Lienzo&);
};

void vacio(Lienzo& l) { std::fill(l.p.begin(), l.p.end(), u8(0)); }
// Etiquetas L/R: se conserva el boton y se borra solo la palabra de debajo.
void etiqueta(Lienzo& l) { for (int y = 21; y < l.h; ++y) for (int x = 0; x < l.w; ++x) l.set(x, y, 0); }
// La cinta naranja de los minijuegos se rehace con su primera columna, que no tapa ninguna letra.
void cinta(Lienzo& l) {
    std::array<u8, 32> col{};
    for (int y = 0; y < 32; ++y) col[size_t(y)] = l.get(0, y);
    for (int y = 2; y < l.h; ++y)
        for (int x = 1; x < 99; ++x)
            if (l.get(x, y)) l.set(x, y, col[size_t(std::clamp(y - x * 2 / 100, 0, 31))]);
}

// Puestos: se conserva la cifra (hasta la columna N) y se cambia solo la terminacion.
template <int N> void cifra(Lienzo& l) { for (int y = 0; y < l.h; ++y) for (int x = N; x < l.w; ++x) l.set(x, y, 0); }
// "STAGE": en la ultima columna empieza la cifra (colores 1 a 8), que no se toca.
void presentacion(Lienzo& l) {
    for (int y = 0; y < l.h; ++y) for (int x = 0; x < l.w; ++x) if (x < 96 || l.get(x, y) > 8) l.set(x, y, 0);
}
// Cabecera del panel de combate: la columna 126 es fondo limpio.
void panel(Lienzo& l) { for (int y = 0; y < l.h; ++y) for (int x = 0; x < 126; ++x) l.set(x, y, l.get(126, y)); }

// Etiquetas sobre los tres iconos: columna 18, limpia, para borrar las letras de dentro del marco.
void ficha(Lienzo& l) {
    for (int y = 1; y < 6; ++y) for (int x = 16; x < 45; ++x) l.set(x, y, y < 4 ? 14 : 6);
}

// Carta de tecnica: se borran las dos etiquetas y queda el fondo liso del recuadro.
void carta(Lienzo& l) { for (int y = 7; y < 20; ++y) for (int x = 5; x < 31; ++x) l.set(x, y, 13); }

constexpr int kMenuda = -1, kGrande = 20;   // estilos de las cartas y de GO

const std::vector<Titulo>& titulos() {
    static const std::vector<Titulo> v = [] {
        std::vector<Titulo> t;
        const auto fila = [](int tile, int w, int h, int n) {
            std::vector<Pieza> p;
            for (int i = 0; i < n; ++i) p.push_back({tile + i * w * h / 64, w, h, i * w});
            return p;
        };
        const auto obj = [&](u32 rom, u32 bloque, int tile, int w, int h, int n, int estilo, Caja c,
                             std::array<const char*, 4> s, void (*f)(Lienzo&) = vacio) {
            t.push_back({rom, true, u32(tile * 32), bloque + u32(tile * 32), fila(0, w, h, n), h, estilo, c, s, f});
        };
        obj(0x08160244, 0x06010000, 0x80, 64, 32, 2, 0, {5, 8, 116, 22, -1},
            {"CHOIX DU MODE", "MODUS WÄHLEN", "ELEGIR MODO", "SCEGLI MODO"});
        static constexpr std::array<const char*, 4> kModos[7] = {
            {"MODE|HISTOIRE", "STORY-|MODUS", "MODO|HISTORIA", "MODALITÀ|STORIA"},
            {"MODE|BATAILLE", "KAMPF-|MODUS", "MODO|BATALLA", "MODALITÀ|BATTAGLIA"},
            {"MODE|DÉFI", "HERAUS-|FORDERUNG", "MODO|DESAFÍO", "MODALITÀ|SFIDA"},
            {"ENTRAÎNEMENT", "TRAINING", "ENTRENAMIENTO", "ALLENAMENTO"},
            {"MINI|JEUX", "MINI|SPIELE", "MINI|JUEGOS", "MINI|GIOCHI"},
            {"BILAN DES|BATAILLES", "KAMPF|REKORDE", "REGISTRO|DE BATALLA", "ARCHIVIO|BATTAGLIE"},
            {"OPTIONS", "OPTIONEN", "OPCIONES", "OPZIONI"}};
        for (int k = 0; k < 7; ++k)
            t.push_back({0x081679E4 + u32(k) * 0x1000, false, 0, 0x06007000, fila(0, 64, 64, 2), 64, k & 1 ? 8 : 1,
                         {13, 10, 111, 54, 0}, kModos[k], vacio});
        const Caja cab{6, 9, 124, 20.5f, -1};
        obj(0x08159314, 0x06010C80, 0, 64, 32, 2, 2, cab, kModos[6]);
        obj(0x0816F4E4, 0x06010C20, 0, 64, 32, 2, 9, cab, kModos[3]);
        obj(0x0815A860, 0x06010100, 0, 64, 32, 2, 9, {4, 9, 125, 20.5f, -1},
            {"BILAN BATAILLES", "KAMPFREKORDE", "REGISTRO BATALLAS", "ARCHIVIO BATTAGLIE"});
        obj(0x0811E5C4, 0x06010000, 0xE8, 32, 16, 5, 3, {3, 2, 156, 12.2f, -1},
            {"CHOIX DE L'ÉPISODE", "EPISODE WÄHLEN", "ELEGIR EPISODIO", "SCEGLI EPISODIO"});
        obj(0x0811E5C4, 0x06010000, 0x30, 32, 16, 5, 3, {3, 2, 156, 12.2f, -1},
            {"CHOIX PERSONNAGE", "FIGUR WÄHLEN", "ELEGIR PERSONAJE", "SCEGLI PERSONAGGIO"});
        obj(0x0811E5C4, 0x06010000, 0x58, 32, 16, 2, 4, {2, 3, 36, 11, 0}, {"NIVEAU", "LEVEL", "NIVEL", "LIVELLO"});
        obj(0x0811E5C4, 0x06010000, 0x68, 32, 16, 2, 4, {2, 3, 61, 12, -1}, {"RECORD", "REKORD", "RÉCORD", "RECORD"});
        obj(0x081334D8, 0x06012420, 0, 64, 32, 2, 1, {5, 7, 98, 21, 0},
            {"MINI JEUX", "MINISPIELE", "MINIJUEGOS", "MINIGIOCHI"}, cinta);
        static constexpr std::array<const char*, 4> kMapa = {"CARTE", "KARTE", "MAPA", "MAPPA"},
            kRegla = {"RÈGLES", "REGELN", "REGLAS", "REGOLE"}, kVolver = {"RETOUR", "ZURÜCK", "VOLVER", "INDIETRO"};
        const Caja izq{2, 23.5f, 35, 30.5f, -1}, der{27, 23.5f, 61, 30.5f, 1};
        obj(0x0810DF04, 0x06010000, 0x180, 64, 32, 1, 6, izq, kMapa, etiqueta);
        obj(0x0810DF04, 0x06010000, 0x1A0, 64, 32, 1, 6, der, kRegla, etiqueta);
        obj(0x0812F89C, 0x06010000, 0xF0, 64, 32, 1, 6, izq, kMapa, etiqueta);
        obj(0x0812F89C, 0x06010000, 0x110, 64, 32, 1, 6, der, kVolver, etiqueta);
        obj(0x08154AA0, 0x06010000, 0x40, 64, 32, 1, 6, izq, kVolver, etiqueta);
        obj(0x08154AA0, 0x06010000, 0x60, 64, 32, 1, 6, der, kRegla, etiqueta);
        obj(0x0812F89C, 0x06010000, 0xC0, 32, 32, 3, 5, {5, 5, 91, 20, 0}, kRegla);
        obj(0x08154AA0, 0x06010000, 0x20, 64, 32, 1, 5, {4, 6, 60, 20, 0}, kMapa);
        obj(0x0810D928, 0x06010E00, 0, 64, 32, 1, 7, {3, 10, 61, 21, 0},
            {"ATTENDS!", "WARTEN!", "¡ESPERA!", "ATTENDI!"});
        // Reglas del combate: la cifra va en otro dibujo, justo a la izquierda.
        const auto regla = [&](u32 rom, std::array<const char*, 4> s) {
            t.push_back({rom, false, 0, 0x06016200, fila(0, 64, 32, 2), 32, 10, {3, 5, 80, 19, -1}, s, vacio});
        };
        regla(0x08117368, {"K.O.", "K.O.", "K.O.", "K.O."});
        regla(0x08117B68, {"VIES", "LEBEN", "VIDAS", "VITE"});
        regla(0x08118368, {"MINUTES", "MINUTEN", "MINUTOS", "MINUTI"});
        // Presentacion del modo desafio: son fondos, con las casillas vacias sin repetir.
        const auto tramo = [](std::vector<Pieza>& p, int tile, int columna, int n, int y) {
            for (int i = 0; i < n; ++i) p.push_back({tile + i, 8, 8, (columna + i) * 8, y * 8});
        };
        std::vector<Pieza> fase, lucha;
        tramo(fase, 0x00, 1, 11, 0); tramo(fase, 0x0D, 1, 11, 1); tramo(fase, 0x1A, 0, 13, 2);
        tramo(fase, 0x29, 0, 8, 3); tramo(fase, 0x31, 9, 4, 3);
        t.push_back({0x081305C4, true, 0xF6 * 32, 0x06000000 + 0xF6 * 32, fase, 32, 11, {11, 4, 91, 21, 1},
                     {"NIVEAU", "RUNDE", "FASE", "FASE"}, presentacion});
        tramo(lucha, 0x00, 0, 10, 0); tramo(lucha, 0x0A, 11, 5, 0); tramo(lucha, 0x0F, 0, 16, 1);
        tramo(lucha, 0x1F, 1, 15, 2); tramo(lucha, 0x2E, 1, 15, 3);
        t.push_back({0x081305C4, true, 0xB9 * 32, 0x06000000 + 0xB9 * 32, lucha, 32, 12, {12, 10, 116, 26, 0},
                     {"COMBAT!", "KAMPF!", "¡LUCHA!", "LOTTA!"}, vacio});
        obj(0x0811C3A4, 0x06010000, 0x180, 64, 32, 1, 13, {38, 12, 61, 24, -1}, {"ER", ".", "º", "º"}, cifra<36>);
        obj(0x0811C3A4, 0x06010000, 0x1A0, 64, 32, 1, 13, {40, 13, 61, 25, -1}, {"E", ".", "º", "º"}, cifra<38>);
        obj(0x0811C3A4, 0x06010000, 0x1C0, 64, 32, 1, 14, {40, 13, 61, 25, -1}, {"E", ".", "º", "º"}, cifra<38>);
        obj(0x0811C3A4, 0x06010000, 0x1E0, 64, 32, 1, 14, {42, 13, 61, 25, -1}, {"E", ".", "º", "º"}, cifra<40>);
        // Panel de combate.
        const auto combate = [&](u32 rom, u32 destino, int w, int h, int n, int estilo, Caja c,
                                 std::array<const char*, 4> s, void (*f)(Lienzo&)) {
            t.push_back({rom, false, 0, destino, fila(0, w, h, n), h, estilo, c, s, f});
        };
        const Caja cabecera{3, 3, 127, 12, -1}, modo{1, 0, 63, 7, 0};
        combate(0x083E1174, 0x06016300, 32, 16, 5, 15, cabecera,
                {"ATTAQUE AU SOL", "BODENANGRIFF", "ATAQUE TERRESTRE", "ATTACCO TERRESTRE"}, panel);
        combate(0x083E1774, 0x06016300, 32, 16, 5, 15, cabecera,
                {"ATTAQUE AÉRIENNE", "LUFTANGRIFF", "ATAQUE AÉREO", "ATTACCO AEREO"}, panel);
        combate(0x083E1D74, 0x06016300, 32, 16, 5, 15, cabecera, {"DÉFENSE", "ABWEHR", "DEFENSA", "DIFESA"}, panel);
        // Lo ya elegido para tierra, aire y defensa, encima de cada icono (cada una en tres sitios posibles).
        static constexpr std::array<const char*, 4> kFicha[3] = {
            {"SOL", "BODEN", "TIERRA", "TERRA"}, {"AIR", "LUFT", "AIRE", "ARIA"}, {"GARDE", "ABWEHR", "DEFENSA", "DIFESA"}};
        for (u32 k = 0; k < 3; ++k)
            for (u32 d = 0; d < 3; ++d)
                combate(0x083E2974 + k * 0x100, 0x06017A00 + d * 0x100, 32, 8, 2, 17, {17, 1, 45, 6, 0}, kFicha[k], ficha);
        combate(0x083E3274, 0x06016800, 32, 8, 1, 16, {0, 0, 32, 7, 0}, {"TEMPS", "ZEIT", "TIEMPO", "TEMPO"}, vacio);
        combate(0x083E3374, 0x06016100, 32, 16, 2, 16, modo, {"COMBAT K.O.", "K.O.-KAMPF", "LUCHA K.O.", "LOTTA K.O."}, vacio);
        combate(0x083E3574, 0x06016100, 32, 16, 2, 16, modo, {"CHRONO", "ZEITKAMPF", "CRONO", "A TEMPO"}, vacio);
        combate(0x083E3774, 0x06016100, 32, 16, 2, 16, modo, {"SURVIE", "SURVIVAL", "SUPERVIV.", "SURVIVAL"}, vacio);
        // Carteles de combate. READY lleva debajo su silueta; GO y GAME SET entran por los dos lados,
        // asi que cada mitad es un dibujo.
        constexpr u32 kCartel = 0x06016800;
        static constexpr std::array<const char*, 4> kListos = {"PRÊTS", "FERTIG", "¡LISTOS!", "PRONTI"};
        const Caja listos{4, 6, 91, 24, 0};
        combate(0x0831FD34, kCartel, 32, 32, 3, 18, listos, kListos, vacio);
        combate(0x08320334, kCartel + 0x600, 32, 32, 3, 19, listos, kListos, vacio);
        combate(0x0831ED34, kCartel, 64, 64, 1, kGrande, {5, 9, 55, 53, 1}, {"PAR", "LO", "¡Y", "VI"}, vacio);
        combate(0x0831F534, kCartel + 0x800, 64, 64, 1, kGrande, {5, 9, 55, 53, -1}, {"TEZ!", "S!", "A!", "A!"}, vacio);
        combate(0x08320F54, kCartel, 32, 32, 3, 21, {6, 6, 91, 25, 1}, {"FIN DU", "KAMPF", "FIN DEL", "LOTTA"}, vacio);
        combate(0x08321554, kCartel + 0x600, 32, 32, 3, 21, {5, 6, 90, 25, -1}, {"COMBAT", "ENDE", "COMBATE", "FINITA"}, vacio);
        for (u32 d : {0x06010000u, kCartel})   // en el titulo y en los combates de demostracion
            combate(0x08422738, d, 64, 32, 1, 22, {1, 1, 48, 9.6f, 1}, {"PRESSEZ", "DRÜCKE", "PULSA", "PREMI"}, vacio);
        obj(0x080BAE18, 0x06014000, 0x40, 64, 32, 1, kMenuda, {},
            {"FORCE|VITESSE", "KRAFT:|TEMPO:", "FUERZA|RAPIDEZ", "FORZA:|VELOC.:"}, carta);
        return t;
    }();
    return v;
}

const Estilo kEstilos[] = {
    {{{{0, 1}, {9, 1}, {9, 1}, {9, 1}}}, 4, 6, 15, 2, 3, 1.1f},                 // blanco de MODE SELECT
    {{{{0, 1}, {.13f, 2}, {.2f, 3}, {9, 3}}}, 5, 7, 15, 3, 2, 1.f},             // nombres de los modos
    {{{{0, 1}, {.14f, 2}, {.22f, 3}, {9, 3}}}, 5, 7, 15, 2, 1, 1.f},            // cabeceras
    {{{{0, 9}, {.75f, 10}, {9, 9}, {9, 9}}}, 11, 13, 15, 1, 1, .9f},            // naranja de seleccion
    {{{{0, 1}, {9, 1}, {9, 1}, {9, 1}}}, 4, 4, 5, 1, 1, .5f},                   // blanco pequeno
    {{{{0, 1}, {.5f, 2}, {.72f, 3}, {.92f, 4}}}, 4, 4, 15, 3, 1, 1.1f},         // titulos REGLAS y MAPA
    {{{{0, 1}, {.45f, 2}, {.65f, 3}, {.9f, 4}}}, 4, 4, 15, 1, 0, .4f},          // etiquetas L y R
    {{{{0, 8}, {.12f, 1}, {.24f, 9}, {9, 9}}}, 11, 13, 15, 2, 1, 1.2f},         // aviso rojo
    {{{{0, 1}, {.13f, 8}, {.2f, 9}, {9, 9}}}, 11, 13, 15, 3, 2, 1.f},           // nombres, segunda gama
    {{{{0, 1}, {.14f, 8}, {.22f, 9}, {9, 9}}}, 11, 13, 15, 2, 1, 1.f},          // cabeceras, segunda gama
    {{{{0, 1}, {9, 1}, {9, 1}, {9, 1}}}, 1, 1, 15, 1, 1, 1.4f},                 // regla del combate
    {{{{0, 15}, {.38f, 14}, {.55f, 13}, {.72f, 12}}}, 0, 11, 9, 2, 0, 1.3f},    // STAGE
    {{{{0, 9}, {.36f, 8}, {.6f, 6}, {.8f, 4}}}, 0, 2, 1, 2, 0, 1.3f},           // BATTLE!
    {{{{0, 1}, {.2f, 9}, {.5f, 8}, {.75f, 7}}}, 0, 12, 15, 2, 0, 0},            // puestos 1 y 2
    {{{{0, 1}, {.2f, 4}, {.5f, 3}, {.75f, 2}}}, 0, 5, 15, 2, 0, 0},             // puestos 3 y 4
    {{{{0, 7}, {9, 7}, {9, 7}, {9, 7}}}, 0, 0, 0, 0, 0, 0},                     // cabecera del panel
    {{{{0, 7}, {9, 7}, {9, 7}, {9, 7}}}, 0, 0, 1, 0, 1, 0},                     // letra menuda del panel
    {{{{0, 1}, {9, 1}, {9, 1}, {9, 1}}}, 0, 0, 0, 0, 0, 0},                     // etiquetas de los iconos
    {{{{0, 13}, {.3f, 2}, {.55f, 13}, {.84f, 10}}}, 10, 8, 1, 2, 1, 1.3f},      // READY
    {{{{0, 1}, {9, 1}, {9, 1}, {9, 1}}}, 0, 1, 1, 2, 1, 1.3f},                  // silueta de READY
    {{{{0, 13}, {.32f, 12}, {.5f, 10}, {.7f, 15}}}, 2, 4, 6, 3, 0, 1.4f, 0, 0, 3, 5, .05f},   // GO
    {{{{0, 3}, {.3f, 2}, {.62f, 8}, {9, 8}}}, 0, 4, 1, 2, 0, 1.3f, 6, 6},       // GAME SET
    {{{{0, 3}, {9, 3}, {9, 3}, {9, 3}}}, 0, 2, 1, 1, 0, 0}};                    // PRESS START

// ---- Memoria de video ----------------------------------------------------------------------

std::vector<u8> leer(const Titulo& t) {
    std::vector<u8> o;
    size_t n = 0;
    for (const auto& p : t.piezas) n = std::max(n, size_t(p.tile * 32 + p.w * p.h / 2));
    if (!t.comprimido) {
        for (size_t i = 0; i < n; ++i) o.push_back(bus_read_u8(t.rom + u32(i)));
        return o;
    }
    // Los titulos de un mismo bloque comparten la descompresion.
    static std::map<u32, std::vector<u8>> hechos;
    auto& b = hechos[t.rom];
    if (b.empty()) {
        const size_t total = bus_read_u32(t.rom) >> 8;
        u32 q = t.rom + 4;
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
    }
    return {b.begin() + std::ptrdiff_t(t.desde), b.begin() + std::ptrdiff_t(t.desde + n)};
}
size_t sitio(const Pieza& p, int x, int y) { return size_t((p.tile + y / 8 * (p.w / 8) + x / 8) * 32 + y % 8 * 4 + x % 8 / 2); }

std::vector<u8> recrear(const Titulo& t, const std::vector<u8>& original, int cual) {
    Lienzo l{0, t.alto, {}};
    for (const auto& p : t.piezas) l.w = std::max(l.w, p.x + p.w);
    l.p.resize(size_t(l.w * l.h));
    for (const auto& p : t.piezas)
        for (int y = 0; y < p.h; ++y)
            for (int x = 0; x < p.w; ++x) l.set(p.x + x, p.y + y, original[sitio(p, x, y)] >> (4 * (x & 1)) & 15);
    t.fondo(l);
    const std::string s = t.texto[size_t(cual)];
    if (t.estilo == kMenuda) menuda(l, s);
    else {
    const Estilo& e = kEstilos[t.estilo];
    const size_t corte = s.find('|');
    if (corte != std::string::npos) {
        const float medio = (t.caja.y0 + t.caja.y1) / 2;
        pintar(l, s.substr(0, corte).c_str(), {t.caja.x0, t.caja.y0, t.caja.x1, medio - 3.5f, t.caja.ajuste}, e);
        pintar(l, s.substr(corte + 1).c_str(), {t.caja.x0, medio + 1.5f, t.caja.x1, t.caja.y1 - 2, t.caja.ajuste}, e);
    } else {
        Caja c = t.caja;
        if (c.y1 - c.y0 > 30 && t.estilo != kGrande) { const float medio = (c.y0 + c.y1) / 2; c.y0 = medio - 8; c.y1 = medio + 8; c.x0 -= 5; c.x1 += 8; }
        pintar(l, s.c_str(), c, e);
    }
    }
    std::vector<u8> o = original;
    for (const auto& p : t.piezas)
        for (int y = 0; y < p.h; ++y)
            for (int x = 0; x < p.w; ++x) {
                u8& b = o[sitio(p, x, y)];
                b = u8((b & (x & 1 ? 0x0F : 0xF0)) | l.get(p.x + x, p.y + y) << (4 * (x & 1)));
            }
    return o;
}

struct Ficha { std::vector<u8> original; std::array<std::vector<u8>, 4> hecho; std::array<u32, 3> donde{}; };
u32 palabra(const std::vector<u8>& v, u32 i) { u32 r; std::memcpy(&r, v.data() + i, 4); return r; }

bool esta(const std::vector<u8>& v, u32 destino, const std::array<u32, 3>& donde) {
    for (u32 d : donde) if (bus_read_u32(destino + d) != palabra(v, d)) return false;
    for (u32 i = 0; i < v.size(); i += 4) if (bus_read_u32(destino + i) != palabra(v, i)) return false;
    return true;
}

bool g_pendiente = false;   // en combate el gancho salta muchas veces; basta una por fotograma

int revisar(u32, int, ArmCpuState*) {
    const u32 pantalla = bus_read_u32(0x03002030);
    if (pantalla == 0x08039FD1 || pantalla == 0x0803E1B1) supersonic_olvidar();   // elegir modo y titulo
    static std::vector<Ficha> fichas;
    const auto& t = titulos();
    if (fichas.empty()) {
        fichas.resize(t.size());
        for (size_t i = 0; i < t.size(); ++i) {
            fichas[i].original = leer(t[i]);
            // Tres palabras con dibujo, para descartar deprisa lo que no esta en pantalla.
            const auto& o = fichas[i].original;
            u32 k = 0;
            for (u32 d = u32(o.size() / 3) & ~3u; d + 4 <= o.size() && k < 3; d += 4) {
                const u32 w = palabra(o, d);
                if (w && w != 0xFFFFFFFF && w != 0x11111111 && w != 0x33333333) { fichas[i].donde[k++] = d; d += 32; }
            }
        }
    }
    const int idioma = bus_read_u8(kIdioma), quiere = idioma >= 2 && idioma <= 5 ? idioma - 2 : -1;
    for (size_t i = 0; i < t.size(); ++i) {
        Ficha& f = fichas[i];
        const auto version = [&](int v) -> const std::vector<u8>& { return v < 0 ? f.original : f.hecho[size_t(v)]; };
        for (int v = -1; v < 4; ++v) {
            if (v == quiere || version(v).empty() || !esta(version(v), t[i].destino, f.donde)) continue;
            if (quiere >= 0 && f.hecho[size_t(quiere)].empty()) f.hecho[size_t(quiere)] = recrear(t[i], f.original, quiere);
            const auto& n = version(quiere);
            for (u32 b = 0; b < n.size(); b += 4) bus_write_u32(t[i].destino + b, palabra(n, b));
            break;
        }
    }
    return 0;
}


// ---- Modos nuevos --------------------------------------------------------------------------
// Dos modos mas en la rueda: el 8, "2 JUGADORES", tras BATALLA, y el 7, salir del juego, al final.
// El juego solo cuenta hasta 6: el salto se anota al pulsar y se aplica cuando el rotulo anterior ya
// se ha desvanecido.
constexpr u32 kModo = 0x030052E0;
// El 8 es el de dos mandos en un PC y el 9 busca otro aparato en la red: en el telefono es el unico de dos, y se
// llama 2 JUGADORES. Ya conectados, la rueda es la misma en los dos.
const std::vector<int>& rueda() {
    static const std::vector<int> v = dos_jugadores_en_red() ? std::vector<int>{0, 1, 8, 2, 3, 4, 5, 6, 7}
#if defined(_WIN32)
        : std::vector<int>{0, 1, 8, 9, 2, 3, 4, 5, 6, 7};
#elif defined(__ANDROID__)
        : std::vector<int>{0, 1, 9, 2, 3, 4, 5, 6, 7};
#else
        : std::vector<int>{0, 1, 8, 2, 3, 4, 5, 6, 7};
#endif
    return v;
}
int g_destino = -1, g_cierre = 0, g_aviso = 0;

// Los rotulos propios se pintan con el color del modo que les deja la gama, cambiando el relleno.
struct Modo { const char* texto[5]; std::pair<u32, u16> color[5]; };
const Modo kSalir = {{"EXIT|GAME", "QUITTER|LE JEU", "SPIEL|BEENDEN", "SALIR|DEL JUEGO", "ESCI|DAL GIOCO"},
                     {{1, 0x4B7F}, {2, 0x2AFF}, {3, 0x1A3F}, {5, 0x0D56}, {7, 0x0D99}}};
const Modo kDosJugadores = {{"2|PLAYERS", "2|JOUEURS", "2|SPIELER", "2|JUGADORES", "2|GIOCATORI"},
                            {{1, 0x7F9A}, {2, 0x7F0E}, {3, 0x7E66}, {5, 0x5D43}, {7, 0x6DC4}}};
const Modo kFaltaMando = {{"CONNECT A|GAMEPAD", "BRANCHEZ|UN PAD", "GAMEPAD|FEHLT", "CONECTA|UN MANDO", "COLLEGA|UN PAD"},
                          {{1, 0x7F9A}, {2, 0x7F0E}, {3, 0x7E66}, {5, 0x5D43}, {7, 0x6DC4}}};
#if defined(__ANDROID__)
const Modo kCelular = kDosJugadores;
const Modo kBuscando = {{"FINDING|PLAYER", "RECHERCHE|JOUEUR", "SUCHE|SPIELER", "BUSCANDO|JUGADOR", "CERCO|GIOCATORE"}, 
                        {{1, 0x5BF8}, {2, 0x33CC}, {3, 0x2348}, {5, 0x15E4}, {7, 0x1A65}}};
#else
const Modo kCelular = {{"VS|PHONE", "CONTRE|MOBILE", "GEGEN|HANDY", "CONTRA|CELULAR", "CONTRO|TELEFONO"},
                       {{1, 0x5BF8}, {2, 0x33CC}, {3, 0x2348}, {5, 0x15E4}, {7, 0x1A65}}};
const Modo kBuscando = {{"LOOKING|FOR PHONE", "RECHERCHE|MOBILE", "SUCHE|HANDY", "BUSCANDO|CELULAR", "CERCO IL|TELEFONO"},
                        {{1, 0x5BF8}, {2, 0x33CC}, {3, 0x2348}, {5, 0x15E4}, {7, 0x1A65}}};
#endif
// Mientras busca, el rotulo alterna con tres puntos que van saliendo; al encontrarlo lo dice antes de conectar.
const Modo kPuntos[3] = {{{"FINDING|.", "RECHERCHE|.", "SUCHE|.", "BUSCANDO|.", "CERCO|."}, {{1, 0x5BF8}, {2, 0x33CC}, {3, 0x2348}, {5, 0x15E4}, {7, 0x1A65}}},
                          {{"FINDING|. .", "RECHERCHE|. .", "SUCHE|. .", "BUSCANDO|. .", "CERCO|. ."}, {{1, 0x6FFF}, {2, 0x4FF6}, {3, 0x33EE}, {5, 0x1A68}, {7, 0x26EA}}},
                          {{"FINDING|. . .", "RECHERCHE|. . .", "SUCHE|. . .", "BUSCANDO|. . .", "CERCO|. . ."}, {{1, 0x5BF8}, {2, 0x33CC}, {3, 0x2348}, {5, 0x15E4}, {7, 0x1A65}}}};
const Modo kEncontrado = {{"PLAYER|FOUND", "JOUEUR|TROUVE", "SPIELER|GEFUNDEN", "JUGADOR|ENCONTRADO", "GIOCATORE|TROVATO"}, {{1, 0x6BFF}, {2, 0x2BFF}, {3, 0x1B3F}, {5, 0x0DD6}, {7, 0x0E59}}};
const Modo kSinRed = {{"CONNECT|TO WI-FI", "ACTIVEZ|LE WI-FI", "WLAN|FEHLT", "CONECTA|EL WI-FI", "COLLEGA|IL WI-FI"},
                      {{1, 0x5BF8}, {2, 0x33CC}, {3, 0x2348}, {5, 0x15E4}, {7, 0x1A65}}};
const Modo kOtraVersion = {{"OTHER|VERSION", "AUTRE|VERSION", "ANDERE|VERSION", "OTRA|VERSION", "ALTRA|VERSIONE"},
                           {{1, 0x5BF8}, {2, 0x33CC}, {3, 0x2348}, {5, 0x15E4}, {7, 0x1A65}}};
void pintar_propio(const Modo& modo);

int elegir_modo(u32, int, ArmCpuState*) {
    u32 teclas = bus_read_u16(0x030048E4);
    const u32 modo = bus_read_u8(kModo);
    if (g_aviso && --g_aviso == 0 && modo >= 8) pintar_propio(modo == 8 ? kDosJugadores : kCelular);
    // Mientras busca otro aparato solo se puede cancelar (B) o pasar a otro modo.
    if (const Red red = red_estado(); red != Red::Parada) {
        static int cuenta = 0, hallado = 0;
        if (red == Red::Lista) {
            if (!hallado) { pintar_propio(kEncontrado); hallado = 60; }
            else if (--hallado == 1) { hallado = 0; if (!g_cierre && red_entrar()) g_cierre = 1; else red_parar(); }
            bus_write_u16(0x030048E4, 0);
            return 0;
        }
        hallado = 0;
        if (red == Red::OtraVersion || red == Red::SinRed) { red_parar(); pintar_propio(red == Red::SinRed ? kSinRed : kOtraVersion); g_aviso = 150; }
        else if (teclas & 0x30) red_parar();
        else if (teclas & 2) { red_parar(); pintar_propio(kCelular); }
        else if (++cuenta % 20 == 0) { const int c = cuenta / 20 % 5; pintar_propio(c < 2 ? kBuscando : kPuntos[c - 2]); }
        if (!(teclas & 0x30)) { bus_write_u16(0x030048E4, 0); return 0; }
    }
    // Entre dos telefonos solo hay un modo: los demas son de un jugador.
    // La rueda va sola hasta el, y ahi se queda.
    if (dos_jugadores_en_red()) {
        static int paso = 0;
        teclas = modo == 8 ? teclas & ~0x32u : ++paso % 20 == 0 ? 0x10u : 0u;
        bus_write_u16(0x030048E4, u16(teclas));
    }
    if (teclas & 1) {
        if (modo == 7 && !g_cierre) g_cierre = 45;                      // lo que tarda el fundido
        if (modo == 8 && !dos_jugadores_hay_mandos()) {
            // Sin mando no hay segundo jugador: se avisa en el propio rotulo y no se entra.
            pintar_propio(kFaltaMando);
            g_aviso = 150;
            bus_write_u16(0x030048E4, u16(teclas & ~1u));
            return 0;
        }
        if (modo == 9) {
            g_aviso = 0;
            red_buscar(bus_read_u8(kIdioma));
            pintar_propio(kBuscando);
            bus_write_u16(0x030048E4, u16(teclas & ~1u));
            return 0;
        }
        dos_jugadores_elegir(modo == 8);
        if (modo == 8) bus_write_u8(kModo, 1);                          // sigue como BATALLA
        return 0;
    }
    if (!(teclas & 0x30)) return 0;
    const auto& v = rueda();
    const std::size_t sitio = std::size_t(std::find(v.begin(), v.end(), int(modo)) - v.begin());
    g_destino = sitio == v.size() ? -1 : v[(sitio + (teclas & 0x20 ? v.size() - 1 : 1)) % v.size()];
    g_aviso = 0;
    return 0;
}
void pintar_propio(const Modo& modo) {
    static std::map<const char*, std::vector<u8>> hechos;
    const int idioma = bus_read_u8(kIdioma), n = idioma >= 2 && idioma <= 5 ? idioma - 1 : 0;   // en japones van en ingles
    auto& d = hechos[modo.texto[n]];
    if (d.empty()) {
        const Titulo t{0x081679E4, false, 0, 0x06007000, {{0, 64, 64, 0}, {64, 64, 64, 64}}, 64, 1, {13, 10, 111, 54, 0},
                       {modo.texto[n], "", "", ""}, vacio};
        d = recrear(t, leer(t), 0);
    }
    for (u32 b = 0; b < d.size(); b += 4) bus_write_u32(0x06007000 + b, palabra(d, b));
    // Un color que no usa ningun otro modo, sobre la gama de MODO HISTORIA.
    for (u32 c = 0; c < 16; ++c) bus_write_u16(0x050001A0 + c * 2, bus_read_u16(0x0816E9E4 + c * 2));
    for (const auto& [c, v] : modo.color) bus_write_u16(0x050001A0 + c * 2, v);
}
int pintar_modo(u32, int, ArmCpuState* cpu) {
    const int destino = g_destino;
    g_destino = -1;
    if (destino < 0) return 0;
    bus_write_u8(kModo, u8(destino));
    if (destino < 7) return 0;
    pintar_propio(destino == 7 ? kSalir : destino == 8 ? kDosJugadores : kCelular);
    // Se sigue tras las dos copias de la rutina, con su "push {r4-r6, lr}" ya hecho.
    cpu->R[13] -= 16;
    for (u32 r = 0; r < 3; ++r) bus_write_u32(cpu->R[13] + r * 4, cpu->R[4 + r]);
    bus_write_u32(cpu->R[13] + 12, cpu->R[14]);
    cpu->R[4] = kModo;
    cpu->R[5] = 0x1000;
    cpu->R[6] = cpu->R[0];
    cpu->R[15] = 0x0803A3EE;
    return 1;
}

// Sobre el panel de habilidades, para saber a quien le toca elegir.
}  // namespace
std::vector<std::uint8_t> rotulo_jugador(int cual) {
    static constexpr const char* kTexto[5][2] = {{"PLAYER 1", "PLAYER 2"}, {"JOUEUR 1", "JOUEUR 2"}, {"SPIELER 1", "SPIELER 2"}, {"JUGADOR 1", "JUGADOR 2"}, {"GIOCAT. 1", "GIOCAT. 2"}};
    const int idioma = bus_read_u8(kIdioma);
    Lienzo l{64, 32, std::vector<u8>(64 * 32)};
    pintar(l, kTexto[idioma >= 2 && idioma <= 5 ? idioma - 1 : 0][cual & 1], {3, 8, 61, 19, 0}, {{{{0, 1}, {.3f, 2}, {.55f, 3}, {9, 3}}}, 5, 5, 4, 1, 1, 0});
    std::vector<u8> t(64 * 32 / 2);
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 64; ++x) t[size_t((y / 8 * 8 + x / 8) * 32 + y % 8 * 4 + x % 8 / 2)] |= u8(l.get(x, y) << (x % 2 * 4));
    return t;
}
namespace {

// ---- Sin cable -----------------------------------------------------------------------------
// La pantalla que busca otras consolas no sale: no hay multijugador. Batalla queda como tras elegir
// "Batalla en solitario" en ella. Cada paso es una llamada del juego, una por fotograma.
int sin_cable(u32, int, ArmCpuState* cpu) {
    static int paso = 0;
    if (bus_read_u32(0x03005264) == 4) return 0;             // minijuegos: ya se cortan antes
    const auto llama = [&](u32 rutina) { cpu->R[15] = rutina; return 1; };
    switch (paso++) {
    case 0: return llama(0x080291A8);                        // reglas guardadas en la partida
    case 1: bus_write_u32(0x03001B10, 0); return llama(0x080184C8);   // cierra el puerto
    case 2: return llama(0x08018C3C);
    default: break;
    }
    paso = 0;
    bus_write_u8(0x03005260, 0);
    bus_write_u8(0x0300525C, dos_jugadores() ? 2 : 1);       // cuantas casillas son humanas
    bus_write_u32(0x03005254, 0);
    const bool dos = bus_read_u8(0x03002604) != 0;
    bus_write_u32(0x03005268, dos ? 0x02000200u : 0);
    // Sonic, Tails, Knuckles y Shadow; con dos jugadores las dos ultimas casillas quedan en "OFF".
    bus_write_u32(0x0300524C, dos_jugadores() ? 0x0A0A0100 : 0x03020100);
    bus_write_u32(0x03002030, 0x08029251);                   // elegir personaje
    cpu->R[0] = 2;                                           // su musica empezaba en esa pantalla
    return llama(0x0801F618);
}
// Solo Mine Hunt (el 2) tiene modo de un jugador; los demas suenan como los que no se pueden abrir.
int minijuegos(u32, int, ArmCpuState* cpu) {
    if (!(bus_read_u16(0x030048E4) & 1) || bus_read_u16(bus_read_u32(cpu->R[0] + 0xC) + 0x10) == 2) return 0;
    cpu->R[0] = 0x1A3;
    cpu->R[15] = 0x0801F618;
    return 1;
}

// La pantalla de reglas trae cambiados el espanol y el italiano en la ROM.
int reglas(u32, int, ArmCpuState*) {
    constexpr u32 kTabla = 0x08EDC21C, kActual = 0x030052F0;
    const int idioma = bus_read_u8(kIdioma);
    if (idioma == 4 || idioma == 5) bus_write_u32(kActual, bus_read_u32(kTabla + u32(9 - idioma) * 4));
    return 0;
}

// ---- Mine Hunt -----------------------------------------------------------------------------
// Es un programa aparte con sus propios dibujos, casi todos comprimidos. Se rehacen en su copia de
// la memoria al cargarlo: en ese momento el idioma ya esta elegido y no puede cambiar.
constexpr u32 kMina = 0x02000000, kLibre = 0x02030000;

int punto(const std::vector<u8>& d, int w, int x, int y) { return d[size_t((y / 8 * (w / 8) + x / 8) * 32 + y % 8 * 4 + x % 8 / 2)] >> (x % 2 * 4) & 15; }

struct Mina {
    u32 libre = kLibre;
    Lienzo abrir(u32 bloque, int w, int h) {
        const auto d = leer({kMina + bloque, true, 0, 0, {{0, w, h, 0}}, h, 0, {}, {}, nullptr});
        Lienzo l{w, h, std::vector<u8>(size_t(w * h))};
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) l.set(x, y, u8(punto(d, w, x, y)));
        return l;
    }
    // Lo guarda sin comprimir, en el formato que espera el juego, y cambia los punteros que lo usan.
    void guardar(const Lienzo& l, int x0, int w, std::initializer_list<u32> punteros) {
        std::vector<u8> d(size_t(w * l.h / 2));
        for (int y = 0; y < l.h; ++y)
            for (int x = 0; x < w; ++x) d[size_t((y / 8 * (w / 8) + x / 8) * 32 + y % 8 * 4 + x % 8 / 2)] |= u8(l.get(x0 + x, y) << (x % 2 * 4));
        std::vector<u8> z{0x10, u8(d.size()), u8(d.size() >> 8), 0};
        for (size_t i = 0; i < d.size(); ++i) { if (i % 8 == 0) z.push_back(0); z.push_back(d[i]); }
        while (z.size() % 4) z.push_back(0);
        for (u32 p : punteros) bus_write_u32(kMina + p, libre);
        for (u32 i = 0; i < z.size(); i += 4, libre += 4) bus_write_u32(libre, palabra(z, i));
    }
};

// Los botones del titulo: letras blancas sobre una cinta inclinada, roja a la izquierda y oscura a la derecha.
Lienzo boton(const char* texto) {
    Lienzo l{64, 32, std::vector<u8>(64 * 32)}, t = l;
    pintar(t, texto, {9, 3, 55, 13, 0}, {{{{0, 1}, {.5f, 2}, {9, 2}, {9, 2}}}, 0, 3, 4, 1, 0, 0});
    int a = 63, b = 0;
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 64; ++x) if (t.get(x, y)) { a = std::min(a, x); b = std::max(b, x); }
    for (int y = 4; y < 13; ++y) {
        const int izq = std::max(a - 9 + (12 - y), 0), der = std::min(b + 9 - (y - 4), 63);
        for (int x = izq; x < a + 4; ++x) l.set(x, y, y == 12 ? 4 : x == izq ? 6 : 5);
        for (int x = b - 3; x <= der; ++x) l.set(x, y, y == 12 || x == der ? 4 : 7);
    }
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 64; ++x) if (t.get(x, y)) l.set(x, y, t.get(x, y));
    return l;
}

std::vector<u8> g_teselas_mina;    // dibujo de los cuatro avisos; el juego solo copia las 176 primeras teselas

void traducir_mina(int n) {
    const size_t k = size_t(n);
    Mina m;
    static constexpr const char* kJugar[4] = {"JOUER", "SPIELEN", "JUGAR", "GIOCA"};
    static constexpr const char* kSalir[4] = {"SORTIR", "ZURÜCK", "SALIR", "ESCI"};
    static constexpr const char* kRecord[4] = {"RECORDS", "REKORDE", "RÉCORDS", "RECORD"};
    m.guardar(boton(kJugar[k]), 0, 64, {0x8430, 0x8460, 0x8490, 0x84C0});
    m.guardar(boton(kSalir[k]), 0, 64, {0x8440, 0x8470, 0x84A0, 0x84D0});
    m.guardar(boton(kRecord[k]), 0, 64, {0x8450, 0x8480, 0x84B0, 0x84E0});

    // Cabecera de los records: dos sprites. La cinta de picos se rehace con sus trozos sin letras.
    {
        const Lienzo a = m.abrir(0xE164, 64, 32), b = m.abrir(0xE370, 64, 32);
        Lienzo l{128, 32, std::vector<u8>(128 * 32)}, t = l;
        const auto original = [&](int x, int y) { return x < 64 ? a.get(x, y) : b.get(x - 64, y); };
        for (int y = 0; y < 32; ++y)
            for (int x = 0; x < 128; ++x) {
                u8 c = 0;
                if (y < 16 && x >= 48) c = x >= 123 ? original(x, y) : y < 2 ? original(48 + x % 8, y) : 5;
                if (y >= 16 && x < 78) c = x < 6 ? original(x, y) : y == 29 ? original(x % 8 < 6 ? x % 8 : 6, 29) : y > 29 ? original(x % 8, y) : 5;
                l.set(x, y, c);
            }
        pintar(t, kRecord[k], {6, 3, 121, 28, 0}, {{{{0, 9}, {.2f, 10}, {.42f, 11}, {.66f, 3}}}, 0, 8, 1, 1, 0, 0});
        for (int d = 2; d >= 0; --d)
            for (int y = 0; y < 32; ++y) for (int x = 0; x < 128; ++x) if (const u8 c = t.get(x - d, y - d)) l.set(x, y, d ? 7 : c);
        m.guardar(l, 0, 64, {0x83BC});
        m.guardar(l, 64, 64, {0x83CC});
    }
    // Puestos: se conserva la cifra y cambia la terminacion.
    static constexpr const char* kPuesto[4][3] = {{"ER", "E", "E"}, {".", ".", "."}, {"º", "º", "º"}, {"º", "º", "º"}};
    static constexpr u32 kCifra[3] = {0xDE2C, 0xDEEC, 0xDFB4}, kPuntero[3] = {0x8558, 0x8568, 0x8578};
    for (size_t q = 0; q < 3; ++q) {
        Lienzo l = m.abrir(kCifra[q], 32, 16);
        for (int y = 6; y < 16; ++y)
            for (int x = 15; x < 32; ++x) l.set(x, y, y > 9 || x > 36 - y ? 0 : y == 9 || x == 36 - y ? 4 : 7);
        pintar(l, kPuesto[size_t(n)][q], {17, 8, 28, 14, -1}, {{{{0, 1}, {.6f, 2}, {9, 2}, {9, 2}}}, 0, 3, 4, 1, 0, 0});
        m.guardar(l, 0, 32, {kPuntero[q]});
    }
    // Panel de la derecha, durante la partida.
    static constexpr const char* kPanel[2][4] = {{"NIVEAU", "RUNDE", "FASE", "FASE"}, {"MINES", "MINEN", "MINAS", "MINE"}};
    static constexpr u32 kFondo[2] = {0xA938, 0xAB4C}, kUso[2] = {0x85D4, 0x85E4};
    for (size_t q = 0; q < 2; ++q) {
        Lienzo l = m.abrir(kFondo[q], 64, 64);
        for (int y = 8; y < 24; ++y) for (int x = 6; x < 42; ++x) l.set(x, y, 4);
        pintar(l, kPanel[q][k], {6, 9, 42, 22, 0}, {{{{0, 1}, {9, 1}, {9, 1}, {9, 1}}}, 0, 2, 0, 0, 0, 0});
        m.guardar(l, 0, 64, {kUso[q]});
    }
    // Avisos: un fondo de 256 colores, con un mapa de 32x4 casillas (se ven 16) por cada aviso.
    static constexpr const char* kAviso[4][4] = {{"PRÊT?", "PARTEZ!", "GAGNÉ!", "PERDU!"},
                                                 {"BEREIT?", "LOS!", "GESCHAFFT!", "VERLOREN!"},
                                                 {"¿LISTO?", "¡YA!", "¡SUPERADA!", "¡PERDISTE!"},
                                                 {"PRONTO?", "VIA!", "RIUSCITO!", "HAI PERSO!"}};
    std::map<std::vector<u8>, u8> hechas{{std::vector<u8>(64), 0}};
    g_teselas_mina.assign(64, 0);
    for (u32 q = 0; q < 4; ++q) {
        Lienzo l{128, 32, std::vector<u8>(128 * 32)};
        const float ancho = std::min(124.f, float(signos(kAviso[k][q]).size()) * 17.f);
        // GAME OVER lleva los tonos al reves que los demas.
        const Estilo e = q < 3 ? Estilo{{{{0, 0x72}, {.1f, 0x73}, {.3f, 0x7E}, {.62f, 0x74}}}, 0, 0x71, 0x71, 1, 0, 0}
                               : Estilo{{{{0, 0x75}, {.36f, 0x74}, {.66f, 0x7E}, {.88f, 0x73}}}, 0, 0x71, 0x71, 1, 0, 0};
        pintar(l, kAviso[k][q], {64 - ancho / 2, 4, 64 + ancho / 2, 26, 0}, e);
        for (int y = 31; y > 1; --y)
            for (int x = 0; x < 128; ++x)
                if (!l.get(x, y)) { if (l.get(x, y - 1) == 0x71) l.set(x, y, 0x7A); else if (l.get(x, y - 2) == 0x71) l.set(x, y, 0x7F); }
        for (int c = 0; c < 64; ++c) {
            std::vector<u8> t(64);
            for (int i = 0; i < 64; ++i) t[size_t(i)] = l.get(c % 16 * 8 + i % 8, c / 16 * 8 + i / 8);
            const auto [it, nueva] = hechas.try_emplace(t, u8(hechas.size()));
            if (nueva) g_teselas_mina.insert(g_teselas_mina.end(), t.begin(), t.end());
            bus_write_u8(kMina + 0x7FA8 + q * 128 + u32(c / 16 * 32 + c % 16), it->second);
        }
    }
    if (hechas.size() > 256) std::fprintf(stderr, "[rotulos] sobran teselas en Mine Hunt: %zu\n", hechas.size());
    for (u32 i = 0; i < 0x2C00 && i < g_teselas_mina.size(); i += 4) bus_write_u32(kMina + 0x20C00 + i, palabra(g_teselas_mina, i));
}
}  // namespace

void rotulos_mina(int idioma) {
    g_teselas_mina.clear();
    if (idioma >= 2 && idioma <= 5) traducir_mina(idioma - 2);
}
// El juego copia 176 teselas de los avisos; las que pasan de ahi se anaden aqui cuando ya estan las suyas.
void rotulos_mina_cuadro() {
    constexpr u32 kVram = 0x0600C000, kSuyas = 0x2C00;
    if (g_teselas_mina.size() <= kSuyas || bus_read_u32(kVram + kSuyas - 32) != palabra(g_teselas_mina, kSuyas - 32) ||
        bus_read_u32(kVram + 0x4A0) != palabra(g_teselas_mina, 0x4A0)) return;
    bool faltan = false;
    for (u32 i = kSuyas; i < g_teselas_mina.size() && !faltan; i += 4) faltan = bus_read_u32(kVram + i) != palabra(g_teselas_mina, i);
    if (faltan) for (u32 i = kSuyas; i < g_teselas_mina.size() && i < 0x4000; i += 4) bus_write_u32(kVram + i, palabra(g_teselas_mina, i));
}

// Lo llama escenario.cpp desde su gancho de los sprites del combate, que usa la misma direccion.
void rotulos_combate() {
    if (!g_pendiente) return;
    g_pendiente = false;
    revisar(0, 0, nullptr);
}
void rotulos_cuadro() {
    g_pendiente = true;
    if (g_cierre && --g_cierre == 0) gbarecomp::request_quit();
    if (!gba_mod_function_hook_enabled(id)) gba_mod_set_function_hook_enabled(id, 1);
}
void activar_rotulos() {
    gba_mod_register_function_entry_plugin(id, 0x0801FDA0, 1, revisar);
    gba_mod_register_function_entry_plugin(id, 0x0803E1B0, 1, revisar);   // pantalla de titulo
    gba_mod_register_function_entry_plugin(id, 0x0802DF68, 1, reglas);
    gba_mod_register_function_entry_plugin(id, 0x0803A0F8, 1, elegir_modo);
    gba_mod_register_function_entry_plugin(id, 0x0803A3B8, 1, pintar_modo);
    gba_mod_register_function_entry_plugin(id, 0x080284B4, 1, sin_cable);
    gba_mod_register_function_entry_plugin(id, 0x08031E68, 1, minijuegos);
}
