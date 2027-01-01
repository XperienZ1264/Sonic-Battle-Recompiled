#pragma once
#include <cmath>
// Seno y coseno con las mismas cuentas en todos los aparatos. Los del sistema cambian en la ultima cifra
// de un Android a otro, y en una partida entre dos telefonos eso bastaria para separarlos.
namespace trigono {
inline double coseno(double x) {
    constexpr double kVuelta = 6.283185307179586477, kPi = 3.141592653589793238;
    x = std::fabs(x - kVuelta * std::floor(x / kVuelta + .5));
    const bool resta = x > kPi / 2;
    if (resta) x = kPi - x;
    const double y = x * x;
    double s = 0;
    for (int n = 18; n >= 2; n -= 2) s = (1 + s) * -y / (n * (n - 1));
    return resta ? -1 - s : 1 + s;
}
inline double seno(double x) { return coseno(x - 1.570796326794896619); }
}
