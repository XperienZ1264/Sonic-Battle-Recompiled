// Pantalla de opciones del juego. Anade "Controles", con su pantalla para cambiar
// las teclas y el dibujo del mando de Xbox, "Opciones de video" y "Opciones de sonido",
// que recoge la prueba de sonido del juego, y repinta los
// textos en cuanto cambia el idioma. Todo se dibuja en la memoria de video de la consola,
// con la tipografia de la propia ROM.
#include "opciones.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "mod_function_hooks.h"
#include "runtime.h"
#include "runtime_arm.h"

namespace {
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;

constexpr u32 kCursor = 0x030052E0, kSalto = 0x030052F8, kTextos = 0x03005390;
constexpr u32 kIdioma = 0x03002187, kTeclas = 0x030048E0;
constexpr int kControles = 5;   // el juego usa 0-3, y 4 para confirmar el borrado
constexpr int kVideo = 6, kSonido = 7;
// Altura del boton rosa de cada opcion. La 1 y la 2 (BGM y SE) ya no salen en la lista.
constexpr int kLinea[8] = {48, 64, 64, 96, 96, 112, 128, 64};
constexpr int kOrden[] = {0, kSonido, 3, kControles, kVideo};

int seguir(ArmCpuState* cpu, u32 pc) { cpu->R[15] = pc; return 1; }
// Volver a quien llamo: como un "bx lr" del juego, retira tambien la llamada pendiente. Sin eso
// quedaria una por cada vuelta y, tras unas mil, el programa se cerraria.
int volver(ArmCpuState* cpu) {
    const u32 pc = cpu->R[14] & ~1u;
    runtime_call_should_return(pc);
    return seguir(cpu, pc);
}
int sonar(ArmCpuState* cpu, u32 n) { cpu->R[0] = n; return seguir(cpu, 0x0801F618); }
constexpr u32 kMover = 0x191, kAceptar = 0x194, kAtras = 0x195;

int cursor() { return bus_read_u8(kCursor); }
int idioma() { return std::min<int>(bus_read_u8(kIdioma), 5); }

// ---- Tipografia de la ROM ----------------------------------------------------

constexpr u32 kLetras = 0x08071B7C, kAnchos = 0x0807173C;

std::vector<int> codigos(const char* s) {
    static constexpr const char32_t extra[] = U"ÇüéâäàçêèîÄÉôöûùÖÜñÑÂÀÊÈÎÔÛÙ";
    static constexpr const char32_t mas[] = U"\\åëïìÅæÆòÿ¢£áíóúªº¿";
    static constexpr const char32_t kana[] =
        U"あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみむめもやゆよらりるれろわをん"
        U"がぎぐげござじずぜぞだぢづでどばびぶべぼぱぴぷぺぽぁぃぅぇぉっゃゅょ"
        U"アイウエオカキクケコサシスセソタチツテトナニヌネノハヒフヘホマミムメモヤユヨラリルレロワヲン"
        U"ガギグゲゴザジズゼゾダヂヅデドバビブベボパピプペポァィゥェォッャュョヴー";
    std::vector<int> r;
    for (const u8* p = reinterpret_cast<const u8*>(s); *p;) {
        char32_t c = *p++;
        int sigue = c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (sigue) c &= sigue == 2 ? 0x0F : 0x1F;
        while (sigue-- && *p) c = c << 6 | (*p++ & 0x3F);
        if (c >= 32 && c < 127) { r.push_back(int(c) - 32); continue; }
        const auto busca = [&](const char32_t* t, int base) {
            for (int i = 0; t[i]; ++i) if (t[i] == c) { r.push_back(base + i); return true; }
            return false;
        };
        if (!busca(extra, 96) && !busca(mas, 384)) busca(kana, 190);
    }
    return r;
}
int ancho_letra(int c) { return bus_read_u8(kAnchos + c); }
int ancho_texto(const std::string& s) {
    int n = 0;
    for (int c : codigos(s.c_str())) n += ancho_letra(c);
    return n;
}
template <class Punto> int escribir(const std::vector<int>& texto, int x, int y, Punto punto) {
    for (int c : texto) {
        for (int j = 0; j < 16; ++j) {
            const int fila = bus_read_u16(kLetras + c * 32 + j * 2);
            for (int i = 0; i < 16; ++i) if (fila >> i & 1) punto(x + i, y + j);
        }
        x += ancho_letra(c);
    }
    return x;
}
std::vector<int> texto_rom(u32 dir) {
    std::vector<int> r;
    for (int n = 0; n < 64; ++n, dir += 2) {
        const int c = bus_read_u16(dir);
        if (c == 0xFFFE) break;
        r.push_back(c & 0x7FFF);
    }
    return r;
}

// ---- Lienzos de texto del juego: columnas de casillas ------------------------

struct Lienzo { u32 base; int columnas, filas; };
constexpr Lienzo kLista{0x06008020, 24, 18}, kBoton{0x06017A00, 24, 2};

void punto(const Lienzo& l, int x, int y) {
    if (x < 0 || y < 0 || x >= l.columnas * 8 || y >= l.filas * 8) return;
    const u32 dir = l.base + u32((x / 8 * l.filas * 8 + y) * 4 + (x % 8) / 4 * 2);
    const int bit = x % 4 * 4;
    bus_write_u16(dir, u16((bus_read_u16(dir) & ~(15 << bit)) | 2 << bit));
}
void limpiar(const Lienzo& l, int y0, int y1) {
    for (int c = 0; c < l.columnas; ++c)
        for (int y = y0; y < y1; ++y)
            for (int i = 0; i < 4; i += 2) bus_write_u16(l.base + u32((c * l.filas * 8 + y) * 4 + i), 0);
}

// ---- Textos ------------------------------------------------------------------

enum Rotulo {
    kTitulo, kArriba, kAbajo, kIzquierda, kDerecha, kSaltar, kAtacar, kEspecial, kCubrirse,
    kPausa, kSelect, kCamIzq, kCamDer, kRapido, kDialogo, kSerie,
    kCortoMover, kCortoCamara, kCortoDialogo, kPulsa, kCancelar, kCambiar, kVolver,
    kEspacio, kIntro, kBorrar, kIzq, kDer, kOpVideo, kOpSonido, kRotulos
};
constexpr const char* kTexto[6][kRotulos] = {
    {"コントロール", "うえ", "した", "ひだり", "みぎ", "ジャンプ", "こうげき", "ひっさつ", "ガード",
     "ポーズ", "セレクト", "カメラひだり", "カメラみぎ", "はやおくり", "かいわスキップ", "もとにもどす",
     "いどう", "カメラ", "スキップ", "キーをおしてください", "キャンセル", "へんこう", "もどる",
     "スペース", "Enter", "Back", "ひだり", "みぎ", "ビデオせってい", "サウンドせってい"},
    {"Controls", "Up", "Down", "Left", "Right", "Jump", "Attack", "Special", "Guard",
     "Pause", "Select", "Camera left", "Camera right", "Fast forward", "Skip dialogue", "Restore defaults",
     "Move", "Camera", "Skip talk", "Press a key", "Cancel", "Change", "Back",
     "Space", "Enter", "Backspace", "L.", "R.", "Video options", "Sound options"},
    {"Commandes", "Haut", "Bas", "Gauche", "Droite", "Saut", "Attaque", "Spécial", "Garde",
     "Pause", "Select", "Caméra gauche", "Caméra droite", "Avance rapide", "Passer dialogue", "Par défaut",
     "Bouger", "Caméra", "Passer", "Appuie sur une touche", "Annuler", "Changer", "Retour",
     "Espace", "Entrée", "Effacer", "G.", "D.", "Options vidéo", "Options de son"},
    {"Steuerung", "Hoch", "Runter", "Links", "Rechts", "Sprung", "Angriff", "Spezial", "Abwehr",
     "Pause", "Select", "Kamera links", "Kamera rechts", "Vorspulen", "Dialog weiter", "Zurücksetzen",
     "Laufen", "Kamera", "Dialog", "Taste drücken", "Abbruch", "Ändern", "Zurück",
     "Leer", "Enter", "Rück", "L.", "R.", "Videooptionen", "Soundoptionen"},
    {"Controles", "Arriba", "Abajo", "Izquierda", "Derecha", "Saltar", "Atacar", "Especial", "Cubrirse",
     "Pausa", "Select", "Cámara izq.", "Cámara der.", "Avance rápido", "Saltar diálogo", "Restablecer",
     "Mover", "Cámara", "Diálogo", "Pulsa una tecla", "Cancelar", "Cambiar", "Volver",
     "Espacio", "Intro", "Retroceso", "Izq.", "Der.", "Opciones de vídeo", "Opciones de sonido"},
    {"Comandi", "Su", "Giù", "Sinistra", "Destra", "Salto", "Attacco", "Speciale", "Difesa",
     "Pausa", "Select", "Camera sin.", "Camera des.", "Veloce", "Salta dialogo", "Ripristina",
     "Muovi", "Camera", "Dialogo", "Premi un tasto", "Annulla", "Cambia", "Indietro",
     "Spazio", "Invio", "Indietro", "Sin.", "Des.", "Opzioni video", "Opzioni audio"},
};
const char* t(int r) { return kTexto[idioma()][r]; }

// ---- Pantalla Controles ------------------------------------------------------

enum Color : u8 {
    kNada, kNegro, kBlanco, kCrema, kGris, kAmarillo, kNaranja, kRosa, kGranate,
    kCuerpo, kBrillo, kVerde, kRojo, kAzul, kPlata, kSombra
};
constexpr u16 rgb(int r, int g, int b) { return u16(r >> 3 | g >> 3 << 5 | b >> 3 << 10); }
constexpr u16 kPaleta[16] = {
    0, rgb(41, 41, 41), rgb(255, 255, 255), rgb(239, 239, 222), rgb(189, 173, 165),
    rgb(255, 206, 49), rgb(214, 123, 33), rgb(255, 148, 181), rgb(214, 66, 115),
    rgb(66, 66, 82), rgb(107, 107, 128), rgb(74, 181, 66), rgb(231, 57, 49),
    rgb(49, 115, 231), rgb(173, 173, 189), rgb(24, 24, 33)};

constexpr int kAncho = 240, kAlto = 160;
using Imagen = std::array<u8, kAncho * kAlto>;
Imagen imagen{}, puesta{};

bool abierta = false, esperando = false;
int cual = kControles;   // pantalla abierta
int elegida = 0, reloj = 0;
std::vector<u16> guardado;
constexpr u32 kGuarda[2][2] = {{0x06008000, 0x06008000 + 32 * 601}, {0x0600E800, 0x0600F800}};
constexpr u32 kPaletaBg = 0x05000100;  // paleta 8, que la pantalla no usa

void pon(int x, int y, int c) {
    if (x >= 0 && y >= 0 && x < kAncho && y < kAlto) imagen[std::size_t(y * kAncho + x)] = u8(c);
}
void caja(int x0, int y0, int x1, int y1, int c) {
    for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) pon(x, y, c);
}
void disco(double cx, double cy, double r, int c) {
    for (int y = int(cy - r) - 1; y <= int(cy + r) + 1; ++y)
        for (int x = int(cx - r) - 1; x <= int(cx + r) + 1; ++x)
            if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) pon(x, y, c);
}
// Fila de la casilla en la que empiezan las mayusculas.
int cima() {
    static int alto = -1;
    if (alto < 0) for (alto = 0; alto < 15 && !bus_read_u16(kLetras + ('E' - 32) * 32 + alto * 2);) ++alto;
    return alto;
}
// `y` es la parte alta de las mayusculas.
int letras(const std::string& s, int x, int y, int c) {
    return escribir(codigos(s.c_str()), x, y - cima(), [&](int px, int py) { pon(px, py, c); });
}
int letras_borde(const std::string& s, int x, int y, int c) {
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) letras(s, x + i, y + j, kNegro);
    return letras(s, x, y, c);
}
// Panel como los del juego: borde grueso, esquinas cortadas y canto de color.
void panel(int x0, int y0, int x1, int y1, int c, int luz, int canto) {
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            const int dx = std::min(x - x0, x1 - x), dy = std::min(y - y0, y1 - y);
            if (dx + dy < 2) continue;
            int p = c;
            if (dx < 2 || dy < 2 || dx + dy < 5) p = kNegro;
            else if (y1 - y < 4) p = canto;
            else if (y - y0 < 3) p = luz;
            pon(x, y, p);
        }
}

// Que hace cada boton segun controls.ini.
bool boton_de(int accion, const char* boton) {
    const std::string lista = std::string(",") + gbarecomp::controls_pad(accion) + ",";
    const std::string b = boton;
    return lista.find("," + b + ",") != std::string::npos || lista.find("," + b + "+,") != std::string::npos ||
           lista.find("," + b + "-,") != std::string::npos;
}
constexpr const char* kBotones[] = {"lefttrigger", "leftshoulder", "leftx", "dpleft", "back",
                                    "righttrigger", "rightshoulder", "y", "x", "b", "a", "rightx", "start"};
enum Boton { kLT, kLB, kLS, kDP, kVer, kRT, kRB, kY, kX, kB, kA, kRS, kMenu, kCuantos };

// Filas de la lista: accion de controls.ini y su nombre.
struct Fila { int accion, nombre; };
constexpr Fila kFilas[] = {{6, kArriba}, {7, kAbajo}, {5, kIzquierda}, {4, kDerecha}, {0, kSaltar},
                           {1, kAtacar}, {8, kEspecial}, {9, kCubrirse}, {3, kPausa}, {2, kSelect},
                           {12, kCamIzq}, {13, kCamDer}, {11, kRapido}, {14, kDialogo}, {-1, kSerie}};
constexpr int kCuantas = int(sizeof kFilas / sizeof kFilas[0]), kPorColumna = 8;

int nombre_corto(int accion) {
    switch (accion) {
        case 0: return kSaltar;   case 1: return kAtacar; case 2: return kSelect; case 3: return kPausa;
        case 8: return kEspecial; case 9: return kCubrirse; case 11: return kRapido;
        case 12: case 13: return kCortoCamara; case 14: return kCortoDialogo;
        default: return accion >= 4 && accion <= 7 ? kCortoMover : -1;
    }
}
int accion_de(int boton) {
    for (int a = 0; a < 14; ++a) if (a != 10 && boton_de(a, kBotones[boton])) return a;
    return boton_de(14, kBotones[boton]) ? 14 : -1;
}

void icono(int b, int x, int y) {  // 11 x 8
    static constexpr int color[4] = {kAmarillo, kAzul, kRojo, kVerde};
    if (b >= kY && b <= kA) {
        // Letras de 3x5 para que quepan dentro del circulo.
        static constexpr u8 forma[4][5] = {{5, 5, 2, 2, 2}, {5, 5, 2, 5, 5}, {3, 5, 3, 5, 3}, {2, 5, 7, 5, 5}};
        disco(x + 5, y + 3.5, 4.3, kNegro);
        disco(x + 5, y + 3.5, 3.6, color[b - kY]);
        for (int j = 0; j < 5; ++j) for (int i = 0; i < 3; ++i)
            if (forma[b - kY][j] >> i & 1) pon(x + 4 + i, y + 1 + j, b == kY ? kNegro : kBlanco);
        return;
    }
    if (b == kLS || b == kRS) {
        disco(x + 5, y + 3.5, 4.3, kNegro); disco(x + 5, y + 3.5, 3.4, kBrillo); disco(x + 5, y + 3.5, 1.8, kPlata);
        return;
    }
    if (b == kDP) {
        caja(x + 3, y, x + 7, y + 7, kNegro); caja(x + 1, y + 2, x + 9, y + 5, kNegro);
        caja(x + 4, y + 1, x + 6, y + 6, kPlata); caja(x + 2, y + 3, x + 8, y + 4, kPlata);
        return;
    }
    caja(x + 1, y, x + 9, y + 7, kNegro); caja(x, y + 1, x + 10, y + 6, kNegro);
    if (b == kVer) {
        caja(x + 2, y + 1, x + 6, y + 4, kPlata); caja(x + 3, y + 2, x + 5, y + 3, kNegro);
        caja(x + 4, y + 3, x + 8, y + 6, kPlata);
    } else if (b == kMenu) {
        for (int j = 0; j < 3; ++j) caja(x + 2, y + 1 + j * 2, x + 8, y + 1 + j * 2, kPlata);
    } else {
        static constexpr u8 l[5] = {1, 1, 1, 1, 7}, r[5] = {3, 5, 3, 5, 5}, tt[5] = {7, 2, 2, 2, 2}, bb[5] = {3, 5, 3, 5, 3};
        const u8* uno = b == kLT || b == kLB ? l : r;
        const u8* dos = b == kLT || b == kRT ? tt : bb;
        for (int j = 0; j < 5; ++j) for (int i = 0; i < 3; ++i) {
            if (uno[j] >> i & 1) pon(x + 2 + i, y + 1 + j, kBlanco);
            if (dos[j] >> i & 1) pon(x + 6 + i, y + 1 + j, kBlanco);
        }
    }
}

double tramo(const double (*p)[2], int n, double y) {
    for (int i = 1; i < n; ++i)
        if (y <= p[i][0]) return p[i - 1][1] + (p[i][1] - p[i - 1][1]) * (y - p[i - 1][0]) / (p[i][0] - p[i - 1][0]);
    return p[n - 1][1];
}

// Mando de Xbox Series X visto de frente. `marca`: botones que parpadean.
void mando(int cx, int y0, u32 marca) {
    static constexpr double fuera[][2] = {{5, 33}, {7, 37}, {11, 40}, {18, 42}, {28, 45}, {38, 47}, {46, 48},
                                          {51, 47.5}, {55, 45.5}, {58, 42}, {60, 38}};
    static constexpr double dentro[][2] = {{42, 0}, {42.5, 19}, {45, 22}, {49, 26}, {53, 30}, {57, 34}, {60, 38}};
    const auto en = [&](int x, int y) {
        const double d = std::abs(x - cx);
        if (y < 5 || y > 60) return false;
        return d <= tramo(fuera, 11, y) && (y <= 42 || d >= tramo(dentro, 7, y));
    };
    const auto lado = [&](int b) { return marca >> b & 1; };
    // Gatillos y botones superiores, detras del cuerpo.
    for (int s = -1; s <= 1; s += 2) {
        const int gatillo = s < 0 ? kLT : kRT, superior = s < 0 ? kLB : kRB;
        const auto pieza = [&](int a, int b, int ya, int yb, int c) {
            for (int y = ya; y <= yb; ++y) for (int d = a + (y == ya); d <= b - (yb - y > 1 ? 2 - (y - ya) / 2 : 0); ++d)
                pon(cx + s * d, y0 + y, c);
        };
        pieza(19, 35, -3, 4, kNegro); pieza(20, 34, -2, 4, lado(gatillo) ? kRosa : kBrillo);
        pieza(12, 38, 1, 9, kNegro); pieza(13, 37, 2, 9, lado(superior) ? kRosa : kPlata);
    }
    for (int y = 4; y <= 61; ++y)
        for (int x = cx - 50; x <= cx + 50; ++x) {
            if (!en(x, y)) {
                if (en(x - 1, y) || en(x + 1, y) || en(x, y - 1) || en(x, y + 1)) pon(x, y0 + y, kNegro);
                continue;
            }
            const bool arriba = !en(x, y - 2) && y < 30, izquierda = !en(x - 2, y) && x < cx;
            const bool abajo = !en(x, y + 2) || (!en(x + 2, y) && x > cx);
            pon(x, y0 + y, arriba || izquierda ? kBrillo : abajo ? kSombra : kCuerpo);
        }
    const auto stick = [&](int x, int y, int b) {
        disco(x, y0 + y, 8.4, kNegro); disco(x, y0 + y, 7.3, lado(b) ? kRosa : kBrillo);
        disco(x, y0 + y, 5.6, kNegro); disco(x, y0 + y, 4.6, kCuerpo); disco(x - 1, y0 + y - 1, 2.2, kBrillo);
    };
    stick(cx - 27, 20, kLS);
    stick(cx + 14, 35, kRS);
    // Cruceta sobre su plato.
    const int dx = cx - 14, dy = y0 + 35;
    disco(dx, dy, 8.4, kNegro); disco(dx, dy, 7.3, kCuerpo);
    caja(dx - 2, dy - 6, dx + 2, dy + 6, kNegro); caja(dx - 6, dy - 2, dx + 6, dy + 2, kNegro);
    const int cruz = lado(kDP) ? kRosa : kPlata;
    caja(dx - 1, dy - 5, dx + 1, dy + 5, cruz); caja(dx - 5, dy - 1, dx + 5, dy + 1, cruz);
    // Botones de colores.
    static constexpr int sitio[4][2] = {{0, -8}, {-8, 0}, {8, 0}, {0, 8}};
    for (int i = 0; i < 4; ++i) {
        const int x = cx + 27 + sitio[i][0], y = y0 + 20 + sitio[i][1];
        if (lado(kY + i)) disco(x, y, 5.4, kRosa);
        icono(kY + i, x - 5, y - 4);
    }
    // Boton Xbox, Ver, Menu y compartir.
    disco(cx, y0 + 10, 4.6, kNegro); disco(cx, y0 + 10, 3.7, kBlanco);
    for (int i = -2; i <= 2; ++i) { pon(cx + i, y0 + 10 + i, kGris); pon(cx + i, y0 + 10 - i, kGris); }
    for (int s = -1; s <= 1; s += 2) {
        disco(cx + s * 8, y0 + 20, 3.3, kNegro);
        disco(cx + s * 8, y0 + 20, 2.3, lado(s < 0 ? kVer : kMenu) ? kRosa : kPlata);
    }
    caja(cx - 2, y0 + 23, cx + 2, y0 + 25, kNegro); caja(cx - 1, y0 + 24, cx + 1, y0 + 24, kPlata);
}

// Nombre de tecla corto y en el idioma del juego. Las flechas salen dibujadas.
std::string tecla(std::string s) {
    if (s == "Space") return t(kEspacio);
    if (s == "Return") return t(kIntro);
    if (s == "Backspace") return t(kBorrar);
    for (const char* lado : {"Left ", "Right "})
        if (s.rfind(lado, 0) == 0) {
            s = s.substr(std::strlen(lado));
            if (s == "Shift" && idioma() == 4) s = "Mayús";
            return s + " " + t(lado[0] == 'L' ? kIzq : kDer);
        }
    if (s == "CapsLock") return "Caps";
    if (s.rfind("Keypad ", 0) == 0) return "Num " + s.substr(7);
    return s;
}
int flecha(const std::string& s) {
    return s == "Up" ? 0 : s == "Down" ? 1 : s == "Left" ? 2 : s == "Right" ? 3 : -1;
}
void dibuja_flecha(int f, int x, int y, int c) {
    for (int i = 0; i < 4; ++i)
        for (int j = -i; j <= i; ++j) {
            if (f == 0) pon(x + 3 + j, y + 1 + i, c);
            if (f == 1) pon(x + 3 + j, y + 5 - i, c);
            if (f == 2) pon(x + 1 + i, y + 3 + j, c);
            if (f == 3) pon(x + 5 - i, y + 3 + j, c);
        }
}

// Titulo a doble tamano (en japones no cabe) y ayuda de los botones.
void cabecera(const char* nombre, const char* boton_a, bool grande) {
    if (!grande) letras_borde(nombre, 8, 6, kAmarillo);
    const std::vector<int> titulo = codigos(nombre);
    const int alto = cima();
    for (int paso = 0; grande && paso < 2; ++paso)
        escribir(titulo, 0, 0, [&](int x, int y) {
            for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) {
                const int px = 7 + x * 2 + i, py = (y - alto) * 2 + 1 + j;
                if (!paso) for (int b = -2; b <= 3; ++b) for (int a = -2; a <= 2; ++a) {
                    if (std::abs(a) + std::abs(b) < 5) pon(px + a, py + b, kNegro);
                } else pon(px, py, y - alto > 3 ? kAmarillo : kBlanco);
            }
        });
    if (esperando) {
        const std::string s = t(kPulsa);
        letras_borde(s, 233 - ancho_texto(s), 5, reloj / 16 & 1 ? kAmarillo : kBlanco);
        return;
    }
    const std::string a = boton_a, b = t(kVolver);
    int x = 233 - ancho_texto(a) - ancho_texto(b) - 32;
    icono(kA, x, 5); x = letras_borde(a, x + 13, 5, kBlanco) + 6;
    icono(kB, x, 5); letras_borde(b, x + 13, 5, kBlanco);
}

void dibujar_controles() {
    imagen.fill(kNada);
    const Fila& f = kFilas[elegida];
    cabecera(t(kTitulo), t(kCambiar), idioma() != 0);
    // Mando y lo que hace cada boton.
    panel(3, 17, 236, 84, kCrema, kBlanco, kGris);
    u32 marca = 0;
    if (f.accion >= 0 && reloj / 16 & 1)
        for (int b = 0; b < kCuantos; ++b) if (boton_de(f.accion, kBotones[b])) marca |= 1u << b;
    if (f.accion >= 4 && f.accion <= 7 && reloj / 16 & 1) marca |= 1u << kLS | 1u << kDP;
    mando(118, 21, marca);
    const auto linea = [&](int b, int accion, int x, int y) {
        const bool esta = f.accion >= 0 && (accion == f.accion || (accion >= 4 && accion <= 7 && f.accion >= 4 && f.accion <= 7) ||
                                            (accion >= 12 && accion <= 13 && f.accion >= 12 && f.accion <= 13));
        icono(b, x, y);
        letras(t(nombre_corto(accion)), x + 12, y, esta ? kGranate : kNegro);
    };
    // Dos botones seguidos con la misma funcion comparten renglon.
    const auto grupo = [&](int desde, int hasta, int x, int y, int alto) {
        for (int i = desde; i <= hasta; ++i) {
            const int a = accion_de(i);
            if (a < 0) continue;
            const bool par = i < hasta && nombre_corto(accion_de(i + 1)) == nombre_corto(a);
            if (par) icono(i++, x, y);
            linea(i, a, x + (par ? 11 : 0), y);
            y += alto;
        }
        return y;
    };
    const int fin_izquierda = grupo(kLT, kVer, 8, 25, 13);
    for (int b = 0; b < kCuantos; ++b) if (boton_de(14, kBotones[b])) { linea(b, 14, 8, fin_izquierda); break; }
    grupo(kRT, kMenu, 168, 22, 10);
    // Teclas.
    panel(3, 85, 236, 159, kCrema, kBlanco, kGris);
    const auto fila = [](int i) { return 88 + i % kPorColumna * 17 / 2; };
    {
        const int x = elegida < kPorColumna ? 6 : 121, y = fila(elegida);
        caja(x, y - 1, x + 112, y + 7, kNegro); caja(x + 1, y, x + 111, y + 6, esperando ? kAmarillo : kRosa);
    }
    for (int i = 0; i < kCuantas; ++i) {
        const int x0 = i < kPorColumna ? 6 : 121, x1 = x0 + 112, y = fila(i);
        const bool esta = i == elegida;
        const int fin = letras(t(kFilas[i].nombre), x0 + 4, y, kNegro);
        if (kFilas[i].accion < 0) continue;
        if (esta && esperando) {
            for (int j = 0; j < 3; ++j) if (reloj / 12 % 4 > j) caja(x1 - 20 + j * 6, y + 4, x1 - 18 + j * 6, y + 6, kGranate);
            continue;
        }
        // Tantas teclas como quepan, pegadas a la derecha.
        std::vector<std::string> teclas;
        std::string lista = gbarecomp::controls_keys(kFilas[i].accion);
        for (std::size_t a = 0; a < lista.size();) {
            std::size_t b = lista.find(',', a + 1);
            if (b == std::string::npos) b = lista.size();
            teclas.push_back(lista.substr(a, b - a));
            a = b + 1;
        }
        const auto mide = [&](const std::string& s) { return flecha(s) >= 0 ? 8 : ancho_texto(tecla(s)); };
        std::size_t caben = 0;
        int total = 0;
        for (const auto& s : teclas) {
            const int mas = mide(s) + (caben ? 6 : 0);
            if (caben && fin + 6 + total + mas > x1 - 4) break;
            total += mas; ++caben;
        }
        int x = x1 - 3 - total;
        for (std::size_t k = 0; k < caben; ++k) {
            if (k) x = letras("/", x, y, esta ? kNegro : kGris) + 1;
            const int g = flecha(teclas[k]);
            if (g >= 0) { dibuja_flecha(g, x, y, esta ? kNegro : kGranate); x += 8; }
            else x = letras(tecla(teclas[k]), x, y, esta ? kNegro : kGranate);
        }
    }
}

// ---- Pantalla Opciones de video ----------------------------------------------

using gbarecomp::VideoSetting;
struct Ajuste { VideoSetting cual; const char* nombre[6]; const char* ayuda[6]; };
constexpr Ajuste kAjustes[] = {
    {VideoSetting::Resolution,
     {"かいぞうど", "Resolution", "Résolution", "Auflösung", "Resolución", "Risoluzione"},
     {"ゲームをえがくこまかさ。|おもいときは さげてください。",
      "How finely the game is drawn.|Lower it if it runs slowly.",
      "Finesse de l'image du jeu.|Baisse-la si le jeu ralentit.",
      "Wie fein das Spiel gezeichnet wird.|Bei Ruckeln verringern.",
      "Detalle con que se dibuja el juego.|Bájala si va lento.",
      "Dettaglio con cui si disegna il gioco.|Abbassala se rallenta."}},
#if !defined(__ANDROID__)   // el telefono no tiene ventanas ni monitores
    {VideoSetting::Mode,
     {"がめん", "Screen", "Écran", "Anzeige", "Pantalla", "Schermo"},
     {"ウィンドウか ぜんがめんかを えらびます。|Alt+Enter でも きりかえます。",
      "Window, borderless or full screen.|Alt+Enter also switches it.",
      "Fenêtre, sans bords ou plein écran.|Alt+Entrée le change aussi.",
      "Fenster, randlos oder Vollbild.|Alt+Enter wechselt auch.",
      "Ventana, sin bordes o completa.|También se cambia con Alt+Intro.",
      "Finestra, senza bordi o intero.|Si cambia anche con Alt+Invio."}},
    {VideoSetting::Monitor,
     {"モニター", "Monitor", "Moniteur", "Monitor", "Monitor", "Monitor"},
     {"ゲームをうつす モニター。|じどうは マウスのある がめんです。",
      "Where the game is shown. Automatic|is the one with the mouse pointer.",
      "Où s'affiche le jeu. Auto : celui|où se trouve la souris.",
      "Wo das Spiel erscheint. Automatisch:|dort, wo der Mauszeiger ist.",
      "Dónde se ve el juego. Automático es|el que tenga el puntero del ratón.",
      "Dove si vede il gioco. Automatico:|quello con il puntatore del mouse."}},
#endif
    {VideoSetting::Fps,
     {"FPS ひょうじ", "Show FPS", "Afficher les FPS", "FPS anzeigen", "Mostrar FPS", "Mostra FPS"},
     {"1びょうに えがいた まいすう。|F10 でも きりかえます。",
      "Pictures drawn each second.|F10 also switches it.",
      "Images affichées par seconde.|F10 le change aussi.",
      "Gezeigte Bilder pro Sekunde.|F10 wechselt auch.",
      "Imágenes por segundo.|También se cambia con F10.",
      "Immagini al secondo.|Si cambia anche con F10."}},
    {VideoSetting::Crt,
     {"CRT フィルター", "CRT filter", "Filtre CRT", "CRT-Filter", "Filtro CRT", "Filtro CRT"},
     {"ブラウンかんテレビのような がめん。|LCD とは いっしょに つかえません。",
      "Looks like an old tube television.|Not together with LCD.",
      "Comme une vieille télé à tube.|Pas en même temps que LCD.",
      "Wie ein alter Röhrenfernseher.|Nicht zusammen mit LCD.",
      "Como una tele antigua de tubo.|No se combina con LCD.",
      "Come una vecchia TV a tubo.|Non si combina con LCD."}},
    {VideoSetting::Scanlines,
     {"そうさせん", "Scanlines", "Lignes de balayage", "Scanlines", "Líneas de escaneo", "Linee di scansione"},
     {"せんのあいだを くらくします。",
      "Darkens the gap between lines.",
      "Assombrit l'espace entre les lignes.",
      "Dunkelt zwischen den Zeilen ab.",
      "Oscurece el hueco entre líneas.",
      "Scurisce lo spazio tra le linee."}},
    {VideoSetting::Lcd,
     {"LCD こうか", "LCD effect", "Effet LCD", "LCD-Effekt", "Efecto LCD", "Effetto LCD"},
     {"けいたいゲームきのような がめん。|CRT とは いっしょに つかえません。",
      "Looks like a handheld's screen.|Not together with CRT.",
      "Comme l'écran d'une portable.|Pas en même temps que CRT.",
      "Wie der Schirm eines Handhelds.|Nicht zusammen mit CRT.",
      "Como la pantalla de una portátil.|No se combina con CRT.",
      "Come lo schermo di una portatile.|Non si combina con CRT."}}
#if !defined(__ANDROID__)
    ,{VideoSetting::Hdr,
     {"HDR", "HDR", "HDR", "HDR", "HDR", "HDR"},
     {"あかるいところを より あかるくします。",
      "Brighter lights and livelier colours.",
      "Lumières et couleurs plus vives.",
      "Hellere Lichter, kräftigere Farben.",
      "Luces más brillantes y colores vivos.",
      "Luci più intense e colori vivi."}}
#endif
};
constexpr int kAjustesN = int(sizeof kAjustes / sizeof kAjustes[0]);
enum Palabra { kAuto, kVentana, kSinBordes, kCompleta, kNo, kSi, kSinHdr, kHdrAyuda, kHdrWindows, kPalabras };
constexpr const char* kPalabra[6][kPalabras] = {
    {"じどう", "ウィンドウ", "ふちなし", "ぜんがめん", "オフ", "オン", "つかえません",
     "このモニターは HDR に|たいおうしていません。", "さきに Windows で HDR を|オンにしてください: Win+Alt+B"},
    {"Automatic", "Window", "Borderless", "Full screen", "Off", "On", "Unavailable",
     "This monitor does not support HDR.", "Turn HDR on in Windows first:|press Win+Alt+B."},
    {"Automatique", "Fenêtre", "Sans bords", "Plein écran", "Non", "Oui", "Indisponible",
     "Ce moniteur n'est pas compatible HDR.", "Active d'abord le HDR de Windows :|appuie sur Win+Alt+B."},
    {"Automatisch", "Fenster", "Randlos", "Vollbild", "Aus", "An", "Nicht verfügbar",
     "Dieser Monitor kann kein HDR.", "Erst HDR in Windows einschalten:|Win+Alt+B drücken."},
    {"Automático", "Ventana", "Sin bordes", "Completa", "No", "Sí", "No disponible",
     "Este monitor no es compatible con HDR.", "Activa antes el HDR de Windows:|pulsa Win+Alt+B."},
    {"Automatico", "Finestra", "Senza bordi", "Intero", "No", "Sì", "Non disponibile",
     "Questo monitor non supporta l'HDR.", "Attiva prima l'HDR di Windows:|premi Win+Alt+B."}};

bool sin_hdr(int i) { return kAjustes[i].cual == VideoSetting::Hdr && !gbarecomp::video_hdr_state(); }
std::string valor(int i) {
    const VideoSetting v = kAjustes[i].cual;
    const auto& p = kPalabra[idioma()];
    if (sin_hdr(i)) return p[kSinHdr];
    const int n = gbarecomp::video_get(v);
    if (v == VideoSetting::Mode) return p[kVentana + n];
    if (v != VideoSetting::Resolution && v != VideoSetting::Monitor) return p[n ? kSi : kNo];
    std::string s = gbarecomp::video_label(v, n);
    if (s.empty()) return p[kAuto];
    while (ancho_texto(s) > 112) s.pop_back();
    return s;
}
void dibujar_video() {
    imagen.fill(kNada);
    cabecera(t(kOpVideo), t(kCambiar), false);   // a doble tamano no cabe
    panel(3, 17, 236, 128, kCrema, kBlanco, kGris);
    for (int i = 0; i < kAjustesN; ++i) {
        const int y = 23 + i * 13;
        const bool esta = i == elegida, apagado = sin_hdr(i);
        if (esta) { caja(7, y - 2, 232, y + 9, kNegro); caja(8, y - 1, 231, y + 8, kRosa); }
        letras(kAjustes[i].nombre[idioma()], 14, y, kNegro);
        const std::string s = valor(i);
        const int x = 218 - ancho_texto(s);
        letras(s, x, y, esta ? kNegro : apagado ? kGris : kGranate);
        if (esta && !apagado) {
            const int paso = reloj / 16 & 1;
            dibuja_flecha(2, x - 10 - paso, y, kNegro);
            dibuja_flecha(3, 220 + paso, y, kNegro);
        }
    }
    panel(3, 130, 236, 159, kCrema, kBlanco, kGris);
    std::string s = kAjustes[elegida].ayuda[idioma()];
    if (kAjustes[elegida].cual == VideoSetting::Hdr) {
        const int estado = gbarecomp::video_hdr_state();
        if (estado < 2) s = kPalabra[idioma()][estado ? kHdrWindows : kHdrAyuda];
    }
    const std::size_t corte = s.find('|');
    letras(s.substr(0, corte), 10, corte == std::string::npos ? 140 : 135, kNegro);
    if (corte != std::string::npos) letras(s.substr(corte + 1), 10, 146, kNegro);
}
// Un cuadro de la pantalla de video. Devuelve el sonido que toca, o 0.
u32 pantalla_video(int nuevas, int repite) {
    const int antes = elegida;
    if (repite & 0x40) elegida = (elegida + kAjustesN - 1) % kAjustesN;
    if (repite & 0x80) elegida = (elegida + 1) % kAjustesN;
    if (elegida != antes) { reloj = 0; return kMover; }
    const int paso = nuevas & 1 || repite & 0x10 ? 1 : repite & 0x20 ? -1 : 0;
    if (!paso || sin_hdr(elegida)) return 0;
    const VideoSetting v = kAjustes[elegida].cual;
    const int n = gbarecomp::video_choices(v);
    gbarecomp::video_set(v, (gbarecomp::video_get(v) + paso + n) % n);
    return nuevas & 1 ? kAceptar : kMover;
}

// ---- Pantalla Opciones de sonido ---------------------------------------------

constexpr u32 kMusica = 0x03005394, kEfecto = 0x0300539C;      // numeros elegidos, como en el juego
constexpr u32 kCanciones = 0x08071460, kEfectos = 0x080714AE;  // y su numero de sonido
constexpr int kMusicas = 0x27, kEfectosN = 0xC6;
int por_sonar = -1;      // sonido que espera a que callen los demas; 0, solo callar
struct FilaSonido { const char* nombre[6]; const char* ayuda[6]; };
constexpr FilaSonido kSonidos[4] = {
    {{"おんがく", "Music", "Musique", "Musik", "Música", "Musica"},
     {"ばんごうを えらんで A で ならします。", "Pick a number and press A to play it.", "Choisis un numéro et appuie sur A.",
      "Nummer wählen und A drücken.", "Elige un número y pulsa A para oírla.", "Scegli un numero e premi A."}},
    {{"こうかおん", "Effects", "Effets", "Effekte", "Efectos", "Effetti"},
     {"ばんごうを えらんで A で ならします。", "Pick a number and press A to play it.", "Choisis un numéro et appuie sur A.",
      "Nummer wählen und A drücken.", "Elige un número y pulsa A para oírlo.", "Scegli un numero e premi A."}},
    {{"おんりょう", "Volume", "Volume", "Lautstärke", "Volumen", "Volume"},
     {"ゲームぜんたいの おんりょう。", "Volume of the whole game.", "Volume de tout le jeu.",
      "Lautstärke des ganzen Spiels.", "Volumen de todo el juego.", "Volume di tutto il gioco."}},
    {{"しゅつりょく", "Output", "Sortie", "Ausgabe", "Salida", "Uscita"},
     {"サラウンドは 5.1 と 7.1 にたいおう。|2スピーカーでも おとが ひろがります。",
      "Surround uses 5.1 or 7.1 speakers;|with two or headphones, it imitates it.",
      "Surround : enceintes 5.1 ou 7.1 ;|avec deux ou un casque, il l'imite.",
      "Surround nutzt 5.1 oder 7.1; mit zwei|Boxen oder Kopfhörer wird es simuliert.",
      "Envolvente usa altavoces 5.1 o 7.1;|con dos o con cascos, lo simula.",
      "Surround usa casse 5.1 o 7.1;|con due o in cuffia, lo simula."}}};
constexpr const char* kPrueba[6] = {"サウンドテスト", "Sound test", "Test du son", "Soundtest", "Prueba de sonido", "Prova audio"};
constexpr const char* kAjuste[6] = {"せってい", "Settings", "Réglages", "Einstellungen", "Ajustes", "Impostazioni"};
constexpr const char* kSalida[6][2] = {{"ステレオ", "サラウンド"}, {"Stereo", "Surround"}, {"Stéréo", "Surround"},
                                       {"Stereo", "Surround"}, {"Estéreo", "Envolvente"}, {"Stereo", "Surround"}};

void dibujar_sonido() {
    imagen.fill(kNada);
    cabecera(t(kOpSonido), t(kCambiar), false);
    panel(3, 17, 236, 128, kCrema, kBlanco, kGris);
    const auto seccion = [](const char* nombre, int y) {
        caja(5, y - 3, 234, y + 11, kNegro); caja(5, y - 2, 234, y + 10, kAmarillo); caja(5, y + 9, 234, y + 10, kNaranja);
        letras(nombre, 10, y, kNegro);
    };
    seccion(kPrueba[idioma()], 22);
    seccion(kAjuste[idioma()], 74);
    static constexpr int alto[4] = {39, 56, 91, 109};
    for (int i = 0; i < 4; ++i) {
        const int y = alto[i];
        const bool esta = i == elegida;
        if (esta) { caja(7, y - 3, 232, y + 10, kNegro); caja(8, y - 2, 231, y + 9, kRosa); }
        letras(kSonidos[i].nombre[idioma()], 18, y, kNegro);
        std::string s;
        int x = 0;
        if (i < 2) s = std::to_string(bus_read_u8(i ? kEfecto : kMusica));
        else if (i == 3) s = kSalida[idioma()][gbarecomp::video_get(VideoSetting::Surround) ? 1 : 0];
        else {
            const int v = gbarecomp::video_get(VideoSetting::Volume);
            s = std::to_string(v * 5) + " %";
            // Una barrita por cada 5 %.
            for (int k = 0; k < 20; ++k) {
                const int x0 = 104 + k * 4, h = 1 + k * 7 / 19;
                caja(x0, y + 7 - h, x0 + 2, y + 7, k < v ? (esta ? kNegro : kGranate) : esta ? kGranate : kGris);
            }
            x = 92;
        }
        const int x1 = 218 - ancho_texto(s);
        letras(s, x1, y, esta ? kNegro : kGranate);
        if (esta) {
            const int paso = reloj / 16 & 1;
            dibuja_flecha(2, (x ? x : x1 - 10) - paso, y, kNegro);
            dibuja_flecha(3, 220 + paso, y, kNegro);
        }
    }
    panel(3, 130, 236, 159, kCrema, kBlanco, kGris);
    const std::string s = kSonidos[elegida].ayuda[idioma()];
    const std::size_t corte = s.find('|');
    letras(s.substr(0, corte), 10, corte == std::string::npos ? 140 : 135, kNegro);
    if (corte != std::string::npos) letras(s.substr(corte + 1), 10, 146, kNegro);
}
u32 pantalla_sonido(int nuevas, int repite) {
    const int antes = elegida;
    if (repite & 0x40) elegida = (elegida + 3) % 4;
    if (repite & 0x80) elegida = (elegida + 1) % 4;
    if (elegida != antes) { reloj = 0; return kMover; }
    const int paso = repite & 0x10 ? 1 : repite & 0x20 ? -1 : 0;
    if (elegida < 2) {
        const u32 sitio = elegida ? kEfecto : kMusica;
        const int n = bus_read_u8(sitio), total = elegida ? kEfectosN : kMusicas;
        if (nuevas & 1) { por_sonar = bus_read_u16((elegida ? kEfectos : kCanciones) + u32(n) * 2); return 0; }
        if (!paso) return 0;
        bus_write_u8(sitio, u8((n + paso + total) % total));
        return kMover;
    }
    if (elegida == 2) {
        const int v = gbarecomp::video_get(VideoSetting::Volume), nuevo = std::clamp(v + paso, 0, 20);
        if (nuevo == v) return 0;
        gbarecomp::video_set(VideoSetting::Volume, nuevo);
        return kMover;
    }
    if (!paso && !(nuevas & 1)) return 0;
    gbarecomp::video_set(VideoSetting::Surround, !gbarecomp::video_get(VideoSetting::Surround));
    return nuevas & 1 ? kAceptar : kMover;
}
void dibujar() { cual == kVideo ? dibujar_video() : cual == kSonido ? dibujar_sonido() : dibujar_controles(); }

void volcar(bool todo) {
    for (int c = 0; c < 600; ++c) {
        const int x0 = c % 30 * 8, y0 = c / 30 * 8;
        for (int y = 0; y < 8; ++y) {
            const std::size_t f = std::size_t((y0 + y) * kAncho + x0);
            if (!todo && !std::memcmp(&imagen[f], &puesta[f], 8)) continue;
            for (std::size_t i = 0; i < 8; i += 4)
                bus_write_u16(0x06008020 + u32(c * 32 + y * 4) + u32(i / 2),
                              u16(imagen[f + i] | imagen[f + i + 1] << 4 | imagen[f + i + 2] << 8 | imagen[f + i + 3] << 12));
        }
    }
    puesta = imagen;
}

void abrir(int pantalla) {
    cual = pantalla;
    guardado.clear();
    for (const auto& g : kGuarda) for (u32 d = g[0]; d < g[1]; d += 2) guardado.push_back(bus_read_u16(d));
    for (int i = 0; i < 16; ++i) bus_write_u16(kPaletaBg + u32(i * 2), kPaleta[i]);
    abierta = true; esperando = false; elegida = 0; reloj = 0;
    for (int i = 0; i < 0x400; ++i) bus_write_u16(0x0600E800 + u32(i * 2), 0);
    dibujar(); volcar(true);
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 32; ++x)
        bus_write_u16(0x0600F000 + u32((y * 32 + x) * 2), x < 30 && y < 20 ? u16(0x8001 + y * 30 + x) : 0);
}
void cerrar() {
    std::size_t n = 0;
    for (const auto& g : kGuarda) for (u32 d = g[0]; d < g[1]; d += 2) bus_write_u16(d, guardado[n++]);
    for (int i = 0; i < 16; ++i) bus_write_u16(kPaletaBg + u32(i * 2), 0);
    abierta = false;
}

// Un cuadro de la pantalla. Devuelve el sonido que toca, o 0.
u32 pantalla() {
    const int nuevas = bus_read_u16(kTeclas + 4), repite = bus_read_u16(kTeclas + 8);
    u32 suena = 0;
    ++reloj;
    if (esperando) {
        const int c = gbarecomp::controls_captured();
        if (c > 0 || c < 0 || nuevas & 2) {
            if (c > 0) gbarecomp::controls_set_key(kFilas[elegida].accion, c);
            gbarecomp::controls_capture(false);
            esperando = false;
            suena = c > 0 ? kAceptar : kAtras;
        }
    } else if (nuevas & 10) {
        cerrar();
        if (cual != kSonido) return kAtras;
        por_sonar = kAtras;   // antes calla la prueba
        return 0;
    } else if (cual == kVideo) {
        suena = pantalla_video(nuevas, repite);
    } else if (cual == kSonido) {
        suena = pantalla_sonido(nuevas, repite);
    } else if (nuevas & 1) {
        if (kFilas[elegida].accion < 0) gbarecomp::controls_reset_keys();
        else { gbarecomp::controls_capture(true); esperando = true; reloj = 0; }
        suena = kAceptar;
    } else {
        const int antes = elegida;
        if (repite & 0x40) elegida = (elegida + kCuantas - 1) % kCuantas;
        if (repite & 0x80) elegida = (elegida + 1) % kCuantas;
        if (repite & 0x30) elegida = elegida < kPorColumna ? std::min(elegida + kPorColumna, kCuantas - 1) : elegida - kPorColumna;
        if (elegida != antes) { suena = kMover; reloj = 16; }
    }
    dibujar(); volcar(false);
    return suena;
}

// ---- La opcion en la lista del juego -----------------------------------------

int idioma_visto = -1, paso = -1;
int rotulos_puestos = -1;    // que textos hay en el lienzo; -1, los del juego

// Fila de la lista: cuatro casillas, relleno y dos casillas del borde derecho.
void fila(int y, const std::array<u8, 7>& c) {
    const u32 base = 0x0600E800 + u32(y * 64);
    for (int x = 3; x < 27; ++x)
        bus_write_u16(base + u32(x * 2), x < 7 ? c[std::size_t(x - 3)] : x < 25 ? c[4] : c[std::size_t(x - 20)]);
}
// Union de dos filas amarillas seguidas, que el juego no tiene: el borde de arriba de la segunda
// encima de la primera.
constexpr u32 kUnion = 0x3F3;
void hacer_union() {
    static constexpr u8 par[4][2] = {{0x13, 0x1B}, {0x14, 0x1C}, {0x14, 0x36}, {0x14, 0x37}};
    for (u32 k = 0; k < 4; ++k)
        for (u32 d = 0; d < 32; d += 2) {
            const u16 a = bus_read_u16(0x06000000 + par[k][0] * 32u + d), b = bus_read_u16(0x06000000 + par[k][1] * 32u + d);
            u16 r = 0;
            for (int n = 0; n < 16; n += 4) r = u16(r | ((a >> n & 15 ? a : b) & 15 << n));
            const u32 sitio = 0x06000000 + (kUnion + k) * 32 + d;
            if (bus_read_u16(sitio) != r) bus_write_u16(sitio, r);
        }
}
// Toda la lista: cabecera, idioma, sonido, cabecera, borrar, controles y video. Cada fila ocupa dos
// renglones de casillas y el primero lleva tambien el final de la anterior.
void lista() {
    using F = std::array<u8, 7>;
    static constexpr F borde{0x13, 0x14, 0x14, 0x14, 0x14, 0x14, 0x15}, alto{0x16, 0x17, 0x18, 0x18, 0x18, 0x19, 0x1A},
        medio{0x1B, 0x1C, 0x36, 0x36, 0x36, 0x37, 0x20}, pie{0x21, 0x22, 0x22, 0x22, 0x22, 0x38, 0x34},
        a_hija{0x1B, 0x1C, 0x1D, 0x1E, 0x1E, 0x1F, 0x20}, hija{0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x1A},
        de_hija{0x13, 0x14, 0x27, 0x28, 0x29, 0x2A, 0x20},
        fin_hija{0, 0, 0x2D, 0x2E, 0x2F, 0x30, 0x20}, pie_hija{0, 0, 0x31, 0x32, 0x32, 0x33, 0x34};
    static constexpr int opcion[7] = {-1, 0, kSonido, -1, 3, kControles, kVideo};
    static constexpr bool blanca[7] = {false, true, false, false, true, false, false};
    const int n = cursor() == 4 ? 3 : cursor();
    const u32 tarea = bus_read_u32(0x03003E20 + 2 * 16);
    // El hueco se abre cuando el boton rosa ya esta encima.
    const bool abierto = tarea != 0x0803876D && tarea != 0x0803878D;
    const auto es_hueco = [&](int i) { return abierto && i < 7 && opcion[i] == n; };
    hacer_union();
    for (int i = 0; i <= 7; ++i) {
        const int y = 4 + i * 2;
        const bool nada = !i || es_hueco(i - 1);     // no hay fila encima que cerrar
        if (i == 7 || es_hueco(i)) {
            fila(y, nada ? F{} : blanca[i - 1] ? fin_hija : medio);
            fila(y + 1, nada ? F{} : blanca[i - 1] ? pie_hija : pie);
        } else {
            if (nada) fila(y, borde);
            else if (blanca[i]) fila(y, a_hija);
            else if (blanca[i - 1]) fila(y, de_hija);
            else {
                fila(y, {0, 0, 0, 0, 0, 0, 0x20});
                for (u32 x = 3; x < 26; ++x)
                    bus_write_u16(0x0600E800 + (u32(y) * 32 + x) * 2, u16(kUnion + (x == 25 ? 3 : std::min(x - 3, 2u))));
            }
            fila(y + 1, blanca[i] && !nada ? hija : alto);
        }
    }
    // Textos: el de la opcion elegida lo lleva el boton.
    const int ver = (es_hueco(2) ? 0 : 1) | (es_hueco(5) ? 0 : 2) | (es_hueco(6) ? 0 : 4);
    if (ver == rotulos_puestos) return;
    rotulos_puestos = ver;
    limpiar(kLista, 38, 144);
    const auto pon_texto = [](const std::vector<int>& texto, int x, int y) {
        escribir(texto, x, y, [](int px, int py) { punto(kLista, px, py); });
    };
    const u32 textos = bus_read_u32(kTextos);
    const auto del_juego = [&](u32 d, int y) { pon_texto(texto_rom(bus_read_u32(textos + u32(bus_read_u8(d + 2)) * 4)), bus_read_u8(d), y); };
    if (ver & 1) pon_texto(codigos(t(kOpSonido)), 0, 38);
    del_juego(0x081586BC, 54);   // Guardar datos
    del_juego(0x081586CC, 70);   // Borrar datos guardados
    if (ver & 2) pon_texto(codigos(t(kTitulo)), 0, 86);
    if (ver & 4) pon_texto(codigos(t(kOpVideo)), 0, 102);
}

int empezar(u32, int, ArmCpuState*) {
    abierta = esperando = false;
    rotulos_puestos = por_sonar = -1;
    gbarecomp::controls_capture(false);
    idioma_visto = paso = -1;
    return 0;
}

// Cada cuadro de la pantalla de opciones, antes de sus tareas.
int cuadro(u32, int, ArmCpuState* cpu) {
    if (abierta) return 0;
    if (idioma_visto < 0) idioma_visto = idioma();
    if (idioma_visto != idioma()) { idioma_visto = idioma(); paso = 0; }
    if (paso >= 0) {
        // Repinta con las rutinas del juego: al terminar cada una se vuelve aqui.
        const u32 regreso = cpu->R[14];
        static u32 fuera = 0;
        if (paso == 0) {
            fuera = regreso;
            const u32 textos = bus_read_u32(0x08EDCED0 + u32(idioma() * 4));
            bus_write_u32(kTextos, textos);
            limpiar(kLista, 0, 144);
            rotulos_puestos = -1;
            for (u32 d = 0x081586B4; d < 0x081586C0; d += 4)
                escribir(texto_rom(bus_read_u32(textos + u32(bus_read_u8(d + 2)) * 4)), bus_read_u8(d), bus_read_u8(d + 1),
                         [](int x, int y) { punto(kLista, x, y); });
        }
        const int p = paso++;
        cpu->R[14] = 0x080380E5;
        if (p == 0) {
            cpu->R[0] = idioma() ? 0x08159314 : 0x08158E1C; cpu->R[1] = 0x06010C80;
            return seguir(cpu, 0x0804A5B4);
        }
        if (p <= 4) { cpu->R[0] = u32(p - 1); return seguir(cpu, 0x08037148); }
        if (p == 5) { cpu->R[0] = u32(cursor()); return seguir(cpu, 0x080375D8); }
        paso = -1;
        lista();
        cpu->R[14] = fuera;
        return seguir(cpu, 0x080380E4);
    }
    lista();
    return 0;
}

// Interrupcion de cada cuadro: posicion de la lista y orden de los fondos.
int retrazo(u32, int, ArmCpuState*) {
    bus_write_u16(0x04000008, 0x1F03);  // la franja morada, detras de la lista
    bus_write_u16(0x04000016, 0);
    bus_write_u16(0x0400001A, 0);
    return 0;
}
// Linea a partir de la cual la lista tapa al boton.
int corte(u32, int, ArmCpuState*) {
    const int n = std::min(cursor(), kSonido);
    bus_write_u16(0x030052F4, u16((kLinea[n] + 21) << 8 | 0x28));
    return 0;
}

int reposo(u32, int, ArmCpuState* cpu) {
    // Primero callan los sonidos del juego, y al volver aqui suena el elegido.
    static u32 fuera = 0;
    if (por_sonar >= 0) {
        static bool callados = false;
        if (!callados) {
            callados = true;
            fuera = cpu->R[14];
            cpu->R[14] = 0x08038449;
            return seguir(cpu, 0x0801F638);
        }
        callados = false;
        cpu->R[14] = fuera;
        const u32 n = u32(por_sonar);
        por_sonar = -1;
        return sonar(cpu, n);
    }
    if (abierta) {
        const u32 s = pantalla();
        return s ? sonar(cpu, s) : volver(cpu);
    }
    if (cursor() < kControles || !(bus_read_u16(kTeclas + 4) & 1)) return 0;
    abrir(cursor());
    return sonar(cpu, kAceptar);
}

constexpr u32 kCambiado = 0x0803876D, kCreciendo = 0x080387B5;
int mover(ArmCpuState* cpu, int nuevo) {
    bus_write_u8(kCursor, u8(nuevo));
    bus_write_u32(cpu->R[0], kCambiado);
    return volver(cpu);
}
int vecina(int paso) {
    constexpr int total = int(sizeof kOrden / sizeof kOrden[0]);
    const int i = int(std::find(kOrden, kOrden + total, cursor()) - kOrden);
    return kOrden[(i + paso + total) % total];
}
int bajar(u32, int, ArmCpuState* cpu) {
    if (bus_read_u8(kSalto) > 1) return 0;
    bus_write_u8(kSalto, 0);
    return mover(cpu, vecina(1));
}
int subir(u32, int, ArmCpuState* cpu) {
    if (bus_read_u8(kSalto) > 1) return 0;
    bus_write_u8(kSalto, 0);
    return mover(cpu, vecina(-1));
}
// Los textos de BGM, SE y borrar los pone lista(), en otro sitio.
int texto_lista(u32, int, ArmCpuState* cpu) {
    const u32 n = cpu->R[0] & 0xFF;
    return n >= 1 && n <= 3 ? volver(cpu) : 0;
}
int elegir(u32, int, ArmCpuState* cpu) {
    if (cursor() < 3) return 0;
    bus_write_u8(kSalto, 1);
    bus_write_u32(cpu->R[0], kCreciendo);
    return volver(cpu);
}
int texto_boton(u32, int, ArmCpuState* cpu) {
    const u32 n = cpu->R[0] & 0xFF;
    if (n != kControles && n != kVideo && n != kSonido) return 0;
    limpiar(kBoton, 0, 16);
    escribir(codigos(t(n == kVideo ? kOpVideo : n == kSonido ? kOpSonido : kTitulo)), 16, 0, [](int x, int y) { punto(kBoton, x, y); });
    return volver(cpu);
}

int dibujar_objeto(ArmCpuState* cpu, u32 tarea) {
    cpu->R[0] = bus_read_u8(tarea + 6); cpu->R[1] = 0;
    return seguir(cpu, 0x0801FED8);
}
int boton(u32, int, ArmCpuState* cpu) {
    if (abierta) return volver(cpu);
    const u32 tarea = cpu->R[0], obj = bus_read_u32(tarea + 8);
    const int salto = bus_read_u8(kSalto), n = std::min(cursor(), kSonido);
    bus_write_u16(obj + 4, u16(0x78 + salto));
    bus_write_u16(obj + 6, u16(kLinea[n] - salto));
    return salto ? dibujar_objeto(cpu, tarea) : volver(cpu);
}
int flechas(u32, int, ArmCpuState* cpu) {
    const u32 tarea = cpu->R[0];
    const int n = cursor();
    if (abierta || n >= 3) return volver(cpu);
    const u32 obj = bus_read_u32(tarea + 8), datos = bus_read_u32(tarea + 12);
    const int salto = bus_read_u8(kSalto);
    bus_write_u8(datos + 0x15, u8(-(bus_read_u8(0x030052E8 + u32(n)) + 12)));
    bus_write_u16(obj + 4, u16(0xC7 + salto));
    bus_write_u16(obj + 6, u16(kLinea[n] + 12 - salto - bus_read_u8(0x030052E4)));
    return dibujar_objeto(cpu, tarea);
}
int titulos(u32, int, ArmCpuState* cpu) { return abierta ? volver(cpu) : 0; }
// Idioma elegido en el instalador, que lo apunta en instalacion.json; -1 si no hay.
int idioma_instalado() {
    static constexpr const char* codigo[6] = {"ja", "en", "fr", "de", "es", "it"};
    if (const char* l = std::getenv("LOCKSTEP_LANG"))   // conectado a otro aparato: el suyo
        for (int i = 0; i < 6; ++i) if (std::string(l) == codigo[i]) return i;
    std::string s(512, '\0');
    std::FILE* f = std::fopen("instalacion.json", "rb");
    if (!f) return -1;
    s.resize(std::fread(s.data(), 1, s.size(), f));
    std::fclose(f);
    for (int i = 0; i < 6; ++i) if (s.find(std::string("\"idioma\": \"") + codigo[i] + '"') != std::string::npos) return i;
    return -1;
}
// Guardar la partida. Una recien creada (sin partida anterior, o al borrar los datos) trae ingles: ahi va el del instalador.
int guardar_nueva(u32, int, ArmCpuState* cpu) {
    const u32 lr = cpu->R[14] & ~1u;
    if (lr != 0x080217AE && lr != 0x0803888C && lr != 0x0803BD48) return 0;
    if (const int n = idioma_instalado(); n >= 0) bus_write_u8(kIdioma, u8(n));
    return 0;
}
constexpr const char* id = "opciones";
}  // namespace

void opciones_cuadro() {
    if (!gba_mod_function_hook_enabled(id)) gba_mod_set_function_hook_enabled(id, 1);
}

void activar_opciones() {
    static constexpr struct { u32 dir; GBAModFunctionEntryCallback f; } ganchos[] = {
        {0x08037D44, empezar}, {0x080380E4, cuadro},  {0x080380F4, retrazo}, {0x080381A8, corte},
        {0x08038448, reposo},  {0x080387DC, bajar},   {0x08038724, subir},   {0x0803878C, elegir},
        {0x080375D8, texto_boton}, {0x08037148, texto_lista}, {0x08038918, boton}, {0x08038A20, flechas}, {0x0801F9D8, titulos}, {0x080217D0, guardar_nueva}};
    for (const auto& g : ganchos) gba_mod_register_function_entry_plugin(id, g.dir, 1, g.f);
}
