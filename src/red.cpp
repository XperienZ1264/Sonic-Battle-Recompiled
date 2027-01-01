#include "red.h"

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#define MSG_NOSIGNAL 0
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <fcntl.h>
#include <unistd.h>
using SOCKET = int;
constexpr int INVALID_SOCKET = -1;
#define closesocket ::close
#endif

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace {
using u8 = std::uint8_t;
using u32 = std::uint32_t;
// El 3 sube cada vez que cambia algo que afecte a la partida: solo se juntan dos iguales.
const std::string kFamilia = "SonicBattleRecompiled/", kSena = kFamilia + "3|";
constexpr int kPuerto = 47615, kAnuncio = 47616, kJuego = 47617;
constexpr std::size_t kTamano = 65536;
constexpr const char* kCodigos[6] = {"ja", "en", "fr", "de", "es", "it"};
constexpr const char* kEspera[6] = {"相手を待っています…", "Waiting for the other player…", "En attente de l'autre joueur…", "Warten auf den anderen Spieler…", "Esperando al otro jugador…", "In attesa dell'altro giocatore…"};

// Pruebas en un solo aparato: RED_PRUEBA es "ip mia,ip del otro", y se hace de telefono tambien en Windows.
const char* prueba() { static const char* p = std::getenv("RED_PRUEBA"); return p; }
bool es_telefono() {
#if defined(_WIN32)
    return prueba() != nullptr;
#else
    return true;
#endif
}

std::atomic<Red> estado{Red::Parada};
std::atomic<int> turno{0};         // al parar cambia, y la busqueda anterior se retira
std::mutex cerrojo;
std::string enlace, idioma;
bool sonic = false;

struct Enchufe {
    SOCKET s;
    explicit Enchufe(int tipo) : s(::socket(AF_INET, tipo, 0)) {}
    explicit Enchufe(SOCKET ya, bool) : s(ya) {}
    Enchufe(const Enchufe&) = delete;
    ~Enchufe() { cierra(); }
    void cierra() { if (s != INVALID_SOCKET) closesocket(s); s = INVALID_SOCKET; }
    bool ata(int puerto) {
        int si = 1;
#if !defined(_WIN32)
        ::setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &si, sizeof si);
#endif
        (void)si;
        sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(std::uint16_t(puerto));
        if (prueba()) { const std::string p = prueba(); inet_pton(AF_INET, p.substr(0, p.find(',')).c_str(), &a.sin_addr); }
        return ::bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) == 0;
    }
    void bloquea(bool si) {
#if defined(_WIN32)
        u_long no = si ? 0 : 1; ioctlsocket(s, FIONBIO, &no);
#else
        const int f = ::fcntl(s, F_GETFL); ::fcntl(s, F_SETFL, si ? f & ~O_NONBLOCK : f | O_NONBLOCK);
#endif
    }
    void limite() {
#if defined(_WIN32)
        DWORD t = 8000;
#else
        timeval t{8, 0};
#endif
        for (int o : {SO_RCVTIMEO, SO_SNDTIMEO}) ::setsockopt(s, SOL_SOCKET, o, reinterpret_cast<const char*>(&t), sizeof t);
    }
};
bool manda(SOCKET s, const std::string& b) {
    for (std::size_t n = 0; n < b.size();) { const int k = ::send(s, b.data() + n, int(b.size() - n), MSG_NOSIGNAL); if (k <= 0) return false; n += std::size_t(k); }
    return true;
}
bool lee(SOCKET s, void* d, std::size_t n) {
    for (auto* p = static_cast<char*>(d); n;) { const int k = ::recv(s, p, int(n), 0); if (k <= 0) return false; p += k; n -= std::size_t(k); }
    return true;
}
std::string texto(const std::string& t) { return std::string{char(t.size() >> 8), char(t.size())} + t; }
bool lee_texto(SOCKET s, std::string* t) { u8 n[2]; if (!lee(s, n, 2)) return false; t->resize(std::size_t(n[0] << 8 | n[1])); return lee(s, t->data(), t->size()); }
std::string entero(u32 v) { return {char(v >> 24), char(v >> 16), char(v >> 8), char(v)}; }
bool lee_entero(SOCKET s, u32* v) { u8 b[4]; if (!lee(s, b, 4)) return false; *v = u32(b[0]) << 24 | b[1] << 16 | b[2] << 8 | b[3]; return true; }

// CRC-32 de los dibujos de Super Sonic: solo se usa si los dos tienen los mismos.
u32 crc_archivo(const char* ruta) {
    std::ifstream f(ruta, std::ios::binary);
    if (!f) return 0;
    u32 c = ~0u;
    for (std::istreambuf_iterator<char> i(f), fin; i != fin; ++i) { c ^= u8(*i); for (int k = 0; k < 8; ++k) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0); }
    return ~c;
}
bool manda_partida(SOCKET s, const std::string& p) { return manda(s, p.empty() ? std::string(1, '\0') : std::string(1, '\1') + p); }
bool lee_partida(SOCKET s, std::string* p) { u8 b = 0; if (!lee(s, &b, 1)) return false; p->resize(b ? kTamano : 0); return lee(s, p->data(), p->size()); }
std::string mi_partida() {
    std::ifstream f("saves/sonic_battle_usa.sav", std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), {});
    return s.size() == kTamano ? s : std::string();
}
// Una copia aparte: la partida guardada de este aparato no se toca.
bool deja_partida(const std::string& p) {
    std::error_code ec;
    std::filesystem::create_directories("saves", ec);
    if (p.empty()) { std::filesystem::remove("saves/red.sav", ec); return true; }
    std::ofstream g("saves/red.sav", std::ios::binary | std::ios::trunc);
    g << p;
    return bool(g.flush());
}

// A donde se pregunta: cada red local de este aparato. Vacio si no hay ninguna.
std::vector<u32> difusiones() {
    std::vector<u32> r;
    if (prueba()) { const std::string p = prueba(); in_addr a{}; inet_pton(AF_INET, p.substr(p.find(',') + 1).c_str(), &a); return {u32(a.s_addr)}; }
#if defined(_WIN32)
    ULONG n = 0;
    GetIpAddrTable(nullptr, &n, FALSE);
    std::vector<u8> b(n);
    auto* t = reinterpret_cast<MIB_IPADDRTABLE*>(b.data());
    if (n && GetIpAddrTable(t, &n, FALSE) == NO_ERROR)
        for (DWORD i = 0; i < t->dwNumEntries; ++i)
            if ((ntohl(t->table[i].dwAddr) >> 24) != 127 && t->table[i].dwAddr) r.push_back(t->table[i].dwAddr | ~t->table[i].dwMask);
#else
    ifaddrs* todas = nullptr;
    if (::getifaddrs(&todas) == 0) {
        for (auto* i = todas; i; i = i->ifa_next)
            if (i->ifa_addr && i->ifa_netmask && i->ifa_addr->sa_family == AF_INET && (i->ifa_flags & IFF_UP) && (i->ifa_flags & IFF_BROADCAST))
                r.push_back(reinterpret_cast<sockaddr_in*>(i->ifa_addr)->sin_addr.s_addr | ~reinterpret_cast<sockaddr_in*>(i->ifa_netmask)->sin_addr.s_addr);
        ::freeifaddrs(todas);
    }
#endif
    if (!r.empty()) r.push_back(INADDR_BROADCAST);
    return r;
}

void acuerda(const std::string& quien, u32 sesion, const std::string& lengua, bool con_sonic) {
    std::lock_guard lock(cerrojo);
    int n = 1;
    for (int i = 0; i < 6; ++i) if (lengua == kCodigos[i]) n = i;
    enlace = quien + "|" + std::to_string(kJuego) + "|" + std::to_string(sesion) + "|" + kEspera[n];
    idioma = lengua; sonic = con_sonic;
    estado = Red::Lista;
}
void otra_version(int mio) { if (turno == mio) estado = Red::OtraVersion; }

// Lado de quien llama. Cierto: la busqueda acabo.
bool une(const sockaddr_in& donde, int mio) {
    Enchufe c(SOCK_STREAM);
    sockaddr_in a = donde;
    a.sin_port = htons(kPuerto);
    c.bloquea(false);
    ::connect(c.s, reinterpret_cast<sockaddr*>(&a), sizeof a);
    fd_set f; FD_ZERO(&f); FD_SET(c.s, &f);
    timeval t{3, 0};
    if (::select(int(c.s) + 1, nullptr, &f, nullptr, &t) <= 0) return false;
    c.bloquea(true);
    c.limite();
    std::string r, lengua, partida;
    u32 sesion = 0;
    u8 con_sonic = 0;
    if (!manda(c.s, texto(kSena) + entero(crc_archivo("supersonic.dat"))) || !manda_partida(c.s, mi_partida()) || !lee_texto(c.s, &r)) return false;
    if (r != "ok") { otra_version(mio); return true; }
    if (!lee_entero(c.s, &sesion) || !lee_texto(c.s, &lengua) || !lee(c.s, &con_sonic, 1) || !lee_partida(c.s, &partida)) return false;
    bool conocida = false;
    for (const char* k : kCodigos) conocida |= lengua == k;
    if (!conocida || turno != mio) return turno != mio;
    if (!deja_partida(partida) || !manda(c.s, texto("listo"))) return false;
    char ip[32] = {};
    inet_ntop(AF_INET, &a.sin_addr, ip, sizeof ip);
    acuerda(std::string("guest|") + ip, sesion, lengua, con_sonic != 0);
    return true;
}
// Lado de quien recibe la llamada: manda su partida y sus ajustes, que son los que valen.
bool recibe(Enchufe& c, int mio, const std::string& lengua) {
    c.bloquea(true);
    c.limite();
    std::string sena, suya, listo;
    u32 hoja = 0;
    if (!lee_texto(c.s, &sena) || sena.compare(0, kFamilia.size(), kFamilia)) return false;
    if (sena != kSena) { manda(c.s, texto("version")); otra_version(mio); return true; }
    if (!lee_entero(c.s, &hoja) || !lee_partida(c.s, &suya)) return false;
    std::string mia = mi_partida();
    if (mia.empty()) mia = suya;
    const bool con_sonic = hoja && hoja == crc_archivo("supersonic.dat");
    const u32 sesion = std::random_device{}() & 0x7FFFFFFF;
    if (turno != mio) return true;
    if (!deja_partida(mia) || !manda(c.s, texto("ok") + entero(sesion) + texto(lengua) + char(con_sonic)) || !manda_partida(c.s, mia)) return false;
    if (!lee_texto(c.s, &listo) || listo != "listo") return false;
    acuerda("host|0.0.0.0", sesion, lengua, con_sonic);
    return true;
}

// Cada aparato pregunta a toda la red y contesta a quien pregunta, con su numero. Entre dos telefonos llama el
// del numero menor; un PC lleva el 0, asi que siempre llama el y su cortafuegos no tiene que dejar entrar a nadie.
void busca(int mio, std::string lengua) {
#if defined(_WIN32)
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w);
#endif
    const bool telefono = es_telefono();
    const u32 yo = telefono ? std::random_device{}() | 1u : 0u;
    Enchufe s(SOCK_DGRAM), puerta(SOCK_STREAM);
    int si = 1;
    ::setsockopt(s.s, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&si), sizeof si);
    if (telefono) { s.ata(kAnuncio); puerta.bloquea(false); if (!puerta.ata(kPuerto) || ::listen(puerta.s, 4)) puerta.cierra(); }
    else puerta.cierra();
    const auto escribe = [&](char que, const sockaddr_in& a) {
        const std::string t = kSena + que + std::to_string(yo);
        ::sendto(s.s, t.data(), int(t.size()), MSG_NOSIGNAL, reinterpret_cast<const sockaddr*>(&a), sizeof a);
    };
    auto antes = std::chrono::steady_clock::now() - std::chrono::hours(1);
    while (turno == mio) {
        if (const auto ya = std::chrono::steady_clock::now(); ya - antes > std::chrono::milliseconds(600)) {
            antes = ya;
            const auto redes = difusiones();
            if (redes.empty()) { if (turno == mio) estado = Red::SinRed; return; }
            for (u32 d : redes) { sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(kAnuncio); a.sin_addr.s_addr = d; escribe('?', a); }
        }
        fd_set f; FD_ZERO(&f); FD_SET(s.s, &f);
        if (puerta.s != INVALID_SOCKET) FD_SET(puerta.s, &f);
        timeval t{0, 100000};
        if (::select(int(puerta.s != INVALID_SOCKET && puerta.s > s.s ? puerta.s : s.s) + 1, &f, nullptr, nullptr, &t) <= 0) continue;
        if (puerta.s != INVALID_SOCKET && FD_ISSET(puerta.s, &f)) {
            Enchufe c(::accept(puerta.s, nullptr, nullptr), true);
            if (c.s != INVALID_SOCKET && recibe(c, mio, lengua)) return;
        }
        if (!FD_ISSET(s.s, &f)) continue;
        char b[256]; sockaddr_in de{}; socklen_t n = sizeof de;
        const int k = int(::recvfrom(s.s, b, sizeof b, 0, reinterpret_cast<sockaddr*>(&de), &n));
        if (k <= int(kSena.size())) continue;
        const std::string m(b, std::size_t(k));
        if (m.compare(0, kFamilia.size(), kFamilia)) continue;
        if (m.compare(0, kSena.size(), kSena)) { otra_version(mio); return; }
        const char que = m[kSena.size()];
        const u32 otro = u32(std::strtoul(m.c_str() + kSena.size() + 1, nullptr, 10));
        if (otro == yo) continue;                                  // mi propia pregunta
        if (que == '?' && telefono) escribe('!', de);
        if (otro > yo && une(de, mio)) return;
    }
}

#if defined(_WIN32)
constexpr const wchar_t* kAnadido = L" --save saves\\red.sav";
bool abre(const std::wstring& orden) {
    STARTUPINFOW i{}; i.cb = sizeof i;
    PROCESS_INFORMATION p{};
    std::wstring o = orden;
    if (!CreateProcessW(nullptr, o.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &i, &p)) return false;
    AllowSetForegroundWindow(p.dwProcessId);
    CloseHandle(p.hThread); CloseHandle(p.hProcess);
    return true;
}
void de_vuelta() {
    std::string por;
    { std::ifstream f("lockstep_end.txt"); if (!(f >> por)) return; }
    std::error_code ec;
    std::filesystem::remove("lockstep_end.txt", ec);
    static constexpr const char* codigos[6] = {"en", "ja", "fr", "de", "es", "it"};
    static constexpr const wchar_t* ido[6] = {L"The other player left or the connection was lost.", L"相手が退出したか、接続が切れました。", L"L'autre joueur est parti ou la connexion est perdue.",
        L"Der andere Spieler ist weg oder die Verbindung brach ab.", L"El otro jugador se fue o se cortó la conexión.", L"L'altro giocatore è uscito o la connessione è caduta."};
    static constexpr const wchar_t* separados[6] = {L"The two devices got out of step. Start the match again.", L"2台の同期が外れました。もう一度対戦を始めてください。", L"Les deux appareils se sont désynchronisés. Relancez la partie.",
        L"Die Geräte liefen auseinander. Bitte das Spiel neu starten.", L"Los dos aparatos dejaron de ir a la par. Empiecen la partida de nuevo.", L"I due dispositivi non sono più sincronizzati. Ricominciate la partita."};
    const char* l = std::getenv("LOCKSTEP_LANG");
    int n = 0;
    for (int i = 0; i < 6; ++i) if (l && std::string(l) == codigos[i]) n = i;
    if (!std::getenv("LOCKSTEP_SCRIPT")) MessageBoxW(nullptr, por == "split" ? separados[n] : ido[n], L"Sonic Battle Recompiled", MB_OK | MB_ICONINFORMATION | MB_TOPMOST | MB_SETFOREGROUND);
    for (const wchar_t* v : {L"LOCKSTEP", L"LOCKSTEP_LANG", L"SIN_SUPER_SONIC"}) SetEnvironmentVariableW(v, nullptr);
    std::wstring o = GetCommandLineW();
    if (const auto p = o.rfind(kAnadido); p != std::wstring::npos) { o.erase(p, std::wstring(kAnadido).size()); abre(o); }
}
#endif
}  // namespace

Red red_estado() { return estado; }
void red_buscar(int lengua) {
    const int mio = ++turno;
    estado = Red::Buscando;
    std::thread(busca, mio, std::string(kCodigos[lengua >= 0 && lengua < 6 ? lengua : 1])).detach();
}
void red_parar() { ++turno; estado = Red::Parada; }
bool red_entrar() {
    std::lock_guard lock(cerrojo);
    std::error_code ec;
    std::filesystem::remove("lockstep_end.txt", ec);
    estado = Red::Parada;
#if defined(_WIN32)
    SetEnvironmentVariableA("LOCKSTEP", enlace.c_str());
    SetEnvironmentVariableA("LOCKSTEP_LANG", idioma.c_str());
    SetEnvironmentVariableA("GBARECOMP_INPUT_REPLAY", nullptr);   // pruebas: esa grabacion es de este juego, no del otro
    SetEnvironmentVariableA("SIN_SUPER_SONIC", sonic ? nullptr : "1");
    const bool si = abre(std::wstring(GetCommandLineW()) + kAnadido);
    SetEnvironmentVariableA("LOCKSTEP", nullptr);
    return si;
#else
    // Inicio.java lo lee cuando este proceso se cierra y abre el juego otra vez, ya conectado.
    { std::ofstream f("red.tmp", std::ios::trunc); f << enlace << "\n" << idioma << "\n" << (sonic ? 1 : 0) << "\n"; if (!f.flush()) return false; }
    std::filesystem::rename("red.tmp", "red.txt", ec);
    return !ec;
#endif
}
void red_al_terminar() {
#if defined(_WIN32)
    if (std::getenv("LOCKSTEP")) std::atexit(de_vuelta);
#endif
}
