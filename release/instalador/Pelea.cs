// La pelea del lado izquierdo: dos luchadores originales de este instalador, Tuerca (robot) y Marea (ninja con
// sombrero de paja), dibujados con trazos. No usa ningun dibujo del juego.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;

public sealed class Pelea
{
    // Postura: x, salto, giro, torso, brazo delantero (hombro, codo), trasero (h, c), pierna delantera (cadera, rodilla), trasera (c, r).
    // Grados desde abajo; positivo, hacia el rival.
    static readonly Dictionary<string, float[]> P = new Dictionary<string, float[]>
    {
        { "guardia", new float[] { 0, 0, 0, 10, 50, 125, 25, 120, 28, -8, -26, -40 } },
        { "guardia2", new float[] { 0, 0, 0, 14, 56, 118, 30, 112, 34, -14, -30, -48 } },
        { "corre", new float[] { 0, 0, 0, 30, -40, 40, 60, 130, 62, -10, -48, -80 } },
        { "corre2", new float[] { 0, 0, 0, 30, 60, 130, -40, 40, -48, -80, 62, -10 } },
        { "carga", new float[] { 0, 0, 0, -12, -50, 60, 70, 130, 34, -14, -30, -46 } },
        { "directo", new float[] { 0, 0, 0, 30, 92, 90, -40, 60, 48, 6, -44, -52 } },
        { "directo2", new float[] { 0, 0, 0, 34, -30, 80, 94, 92, 48, 6, -44, -52 } },
        { "gancho", new float[] { 0, 34, 0, -8, 165, 172, -30, 40, 20, -50, -10, -60 } },
        { "patada", new float[] { 0, 6, 0, -28, 30, 90, -40, 30, 98, 92, -10, -20 } },
        { "barrido", new float[] { 0, 0, 0, 40, 70, 120, -60, -30, 84, 84, 20, -100 } },
        { "voladora", new float[] { 0, 74, 20, -20, 20, 80, -60, -30, 84, 80, 40, -80 } },
        { "salto", new float[] { 0, 100, 0, 16, 120, 150, -90, -60, 70, -60, 30, -70 } },
        { "voltereta", new float[] { 0, 112, 360, 40, 60, 130, 60, 130, 90, -40, 80, -50 } },
        { "cubre", new float[] { 0, 0, 0, -6, 80, 160, 70, 165, 30, -20, -34, -54 } },
        { "golpeado", new float[] { 0, 8, 0, -34, 40, 20, 70, 40, 40, 10, -4, -40 } },
        { "vuela", new float[] { 0, 62, -80, -20, 70, 60, 100, 80, 50, 20, 20, 0 } },
        { "cae", new float[] { 0, -4, -88, 0, 60, 80, 100, 110, 40, -10, 10, 0 } },
        { "levanta", new float[] { 0, 0, -20, 34, 20, 30, 30, 60, 80, -30, -20, -80 } },
        { "victoria", new float[] { 0, 0, 0, -4, 170, 176, -40, 60, 14, 0, -16, -8 } },
    };
    sealed class Clave { public double En; public string De; public float X; public Clave(double en, string de, float x) { En = en; De = de; X = x; } }
    sealed class Golpe { public double En; public float X, Y, Fuerza; public int Quita; public Golpe(double en, float x, float y, float f, int quita) { En = en; X = x; Y = y; Fuerza = f; Quita = quita; } }
    // Media vuelta de 7 s; en la otra media cambian los papeles.
    const double Media = 7.4;
    static readonly Clave[] Ataca =
    {
        new Clave(0, "guardia", 120), new Clave(.45, "guardia2", 122), new Clave(.7, "corre", 160), new Clave(.88, "corre2", 196), new Clave(1.0, "carga", 212),
        new Clave(1.1, "directo", 232), new Clave(1.28, "carga", 234), new Clave(1.38, "directo2", 244), new Clave(1.6, "guardia", 236), new Clave(1.9, "salto", 236),
        new Clave(2.2, "guardia", 230), new Clave(2.45, "patada", 246), new Clave(2.7, "guardia2", 236), new Clave(3.0, "cubre", 226), new Clave(3.5, "cubre", 212),
        new Clave(3.8, "guardia", 212), new Clave(4.05, "barrido", 246), new Clave(4.25, "carga", 262), new Clave(4.4, "gancho", 286), new Clave(4.75, "guardia", 280),
        new Clave(5.3, "guardia2", 250), new Clave(5.8, "victoria", 220), new Clave(6.5, "victoria", 210), new Clave(6.9, "guardia", 170), new Clave(Media, "guardia", 120),
    };
    static readonly Clave[] Recibe =
    {
        new Clave(0, "guardia2", 380), new Clave(.45, "guardia", 378), new Clave(.95, "guardia2", 360), new Clave(1.08, "cubre", 336), new Clave(1.36, "cubre", 344),
        new Clave(1.44, "golpeado", 362), new Clave(1.7, "guardia", 356), new Clave(1.86, "barrido", 330), new Clave(2.15, "guardia", 338), new Clave(2.42, "voltereta", 352),
        new Clave(2.75, "guardia", 366), new Clave(2.95, "voladora", 316), new Clave(3.2, "guardia", 312), new Clave(3.4, "directo", 310), new Clave(3.7, "guardia2", 316),
        new Clave(4.0, "guardia", 318), new Clave(4.12, "golpeado", 330), new Clave(4.36, "guardia", 338), new Clave(4.44, "golpeado", 346), new Clave(4.75, "vuela", 374),
        new Clave(5.05, "cae", 388), new Clave(5.9, "cae", 390), new Clave(6.4, "levanta", 386), new Clave(6.9, "guardia", 392), new Clave(Media, "guardia2", 380),
    };
    static readonly Golpe[] Golpes =
    {
        new Golpe(1.1, 288, 208, .5f, 0), new Golpe(1.42, 306, 200, 1, 14), new Golpe(3.0, 268, 190, .6f, 0), new Golpe(3.42, 256, 204, .5f, 0),
        new Golpe(4.08, 306, 80, .8f, 12), new Golpe(4.42, 328, 236, 1.5f, 34),
    };

    static float Suave(float t) { return t * t * (3 - 2 * t); }
    static float[] Postura(Clave[] c, double t)
    {
        int i = 0;
        while (i < c.Length - 2 && c[i + 1].En <= t) i++;
        float a = Suave((float)Math.Max(0, Math.Min(1, (t - c[i].En) / (c[i + 1].En - c[i].En))));
        float[] u = P[c[i].De], v = P[c[i + 1].De], r = new float[12];
        for (int k = 0; k < 12; k++) r[k] = u[k] + (v[k] - u[k]) * a;
        if (c[i].De == "voltereta") r[2] = 360 * (1 + a);      // sigue girando en vez de volver
        r[0] = c[i].X + (c[i + 1].X - c[i].X) * a;
        return r;
    }
    static PointF Desde(PointF p, float grados, float largo) { double r = grados * Math.PI / 180; return new PointF(p.X + (float)Math.Sin(r) * largo, p.Y + (float)Math.Cos(r) * largo); }
    static void Trazo(Graphics g, Color c, float ancho, params PointF[] p)
    {
        using (var l = new Pen(c, ancho) { StartCap = LineCap.Round, EndCap = LineCap.Round, LineJoin = LineJoin.Round }) g.DrawLines(l, p);
    }
    static void Bola(Graphics g, Color c, PointF p, float r) { using (var b = new SolidBrush(c)) g.FillEllipse(b, p.X - r, p.Y - r, r * 2, r * 2); }

    readonly PointF[] estela = new PointF[9];
    void Luchador(Graphics g, bool robot, float[] q, bool espejo, double ahora, float alfa)
    {
        GraphicsState antes = g.Save();
        g.TranslateTransform(q[0], 0);
        if (espejo) g.ScaleTransform(-1, 1);
        float muslo = robot ? 36 : 44, canilla = robot ? 36 : 44, torso = robot ? 58 : 60, brazo = robot ? 34 : 34, ante = robot ? 32 : 34;
        PointF o = new PointF(0, 0), r1 = Desde(o, q[8], muslo), p1 = Desde(r1, q[9], canilla), r2 = Desde(o, q[10], muslo), p2 = Desde(r2, q[11], canilla);
        float hondo = Math.Max(p1.Y, p2.Y);
        float giro = q[2] % 360, tumbado = Math.Min(1, Math.Abs(giro > 180 ? giro - 360 : giro) / 80);
        if (Math.Abs(q[2]) > 100) tumbado = 0;
        // Sombra en el suelo, y la figura encima.
        using (var s = new SolidBrush(Color.FromArgb((int)(110 * alfa), 4, 4, 18))) { float w = 52 - Math.Min(24, q[1] * .2f); g.FillEllipse(s, -w, -7, w * 2, 14); }
        g.TranslateTransform(0, -(hondo * (1 - tumbado) + 20 * tumbado) - q[1] - 8);
        g.RotateTransform(giro);
        PointF cuello = Desde(o, 180 - q[3], torso), h1 = Desde(cuello, q[3], 10), c1 = Desde(h1, q[4], brazo), m1 = Desde(c1, q[5], ante), c2 = Desde(h1, q[6], brazo), m2 = Desde(c2, q[7], ante);
        PointF cabeza = Desde(cuello, 180 - q[3] * .6f, robot ? 18 : 17);
        Color borde = Color.FromArgb(20, 14, 34);
        Func<int, int, int, Color> K = delegate(int r, int v, int a) { return Color.FromArgb((int)(255 * alfa), r, v, a); };
        if (robot)
        {
            Color chapa = K(38, 176, 160), oscura = K(20, 104, 108), hueso = K(120, 134, 150), luz = K(255, 214, 84), guante = K(236, 112, 52), g2 = K(176, 74, 36);
            foreach (int capa in new[] { 0, 1 })
            {
                float m = capa == 0 ? 7 : 0; Color b = borde;
                Trazo(g, capa == 0 ? b : hueso, 10 + m, h1, c2, m2); Bola(g, capa == 0 ? b : g2, m2, 15 + m / 2);
                Trazo(g, capa == 0 ? b : hueso, 13 + m, o, r2, p2); Trazo(g, capa == 0 ? b : oscura, 16 + m, new PointF(p2.X - 5, p2.Y), new PointF(p2.X + 13, p2.Y));
            }
            foreach (int capa in new[] { 0, 1 })
            {
                float m = capa == 0 ? 7 : 0;
                Trazo(g, capa == 0 ? borde : hueso, 13 + m, o, r1, p1); Trazo(g, capa == 0 ? borde : chapa, 16 + m, new PointF(p1.X - 5, p1.Y), new PointF(p1.X + 15, p1.Y));
                Trazo(g, capa == 0 ? borde : oscura, 30 + m, o, Desde(o, 180 - q[3], 14));
                Trazo(g, capa == 0 ? borde : chapa, 46 + m, Desde(o, 180 - q[3], 26), Desde(o, 180 - q[3], torso - 14));
            }
            float late = .6f + .4f * (float)Math.Sin(ahora * 6);
            Bola(g, borde, Desde(Desde(o, 180 - q[3], 34), 90, 9), 10); Bola(g, Color.FromArgb((int)(255 * late * alfa), luz), Desde(Desde(o, 180 - q[3], 34), 90, 9), 7);
            // Cabeza cuadrada con visor y antena.
            GraphicsState e = g.Save();
            g.TranslateTransform(cabeza.X, cabeza.Y); g.RotateTransform(q[3] * .6f);
            Trazo(g, borde, 5, new PointF(-6, -16), new PointF(-12, -34)); Bola(g, borde, new PointF(-12, -36), 7); Bola(g, guante, new PointF(-12, -36), 4.5f);
            using (var b = new SolidBrush(borde)) g.FillRectangle(b, -21, -21, 43, 37);
            using (var b = new SolidBrush(chapa)) g.FillRectangle(b, -17, -17, 35, 29);
            using (var b = new SolidBrush(borde)) g.FillRectangle(b, -4, -10, 26, 13);
            using (var b = new SolidBrush(luz)) g.FillRectangle(b, 2, -7, 17, 7);
            using (var b = new SolidBrush(oscura)) g.FillRectangle(b, -17, 6, 35, 6);
            g.Restore(e);
            foreach (int capa in new[] { 0, 1 }) { float m = capa == 0 ? 7 : 0; Trazo(g, capa == 0 ? borde : hueso, 11 + m, h1, c1, m1); Bola(g, capa == 0 ? borde : guante, m1, 17 + m / 2); }
            Trazo(g, g2, 3, new PointF(m1.X - 6, m1.Y - 8), new PointF(m1.X + 7, m1.Y - 8));
        }
        else
        {
            Color tela = K(120, 62, 176), tela2 = K(82, 40, 130), piel = K(232, 178, 132), paja = K(240, 206, 120), paja2 = K(196, 150, 70), faja = K(255, 92, 128), venda = K(236, 232, 244);
            // Bufanda larga que ondea detras.
            for (int i = 0; i < estela.Length; i++) estela[i] = new PointF(cuello.X - 4 - i * 11, cuello.Y + 2 + i * 1.5f + (float)Math.Sin(ahora * 9 - i * .8) * i * 1.7f);
            using (var l = new Pen(borde, 15) { StartCap = LineCap.Round, EndCap = LineCap.Round, LineJoin = LineJoin.Round }) g.DrawCurve(l, estela);
            using (var l = new Pen(faja, 9) { StartCap = LineCap.Round, EndCap = LineCap.Round, LineJoin = LineJoin.Round }) g.DrawCurve(l, estela);
            foreach (int capa in new[] { 0, 1 })
            {
                float m = capa == 0 ? 7 : 0;
                Trazo(g, capa == 0 ? borde : tela2, 10 + m, h1, c2, m2); Bola(g, capa == 0 ? borde : venda, m2, 7 + m / 2);
                Trazo(g, capa == 0 ? borde : tela2, 14 + m, o, r2, p2); Trazo(g, capa == 0 ? borde : venda, 9 + m, p2, new PointF(p2.X + 12, p2.Y + 2));
            }
            foreach (int capa in new[] { 0, 1 })
            {
                float m = capa == 0 ? 7 : 0;
                Trazo(g, capa == 0 ? borde : tela, 15 + m, o, r1, p1); Trazo(g, capa == 0 ? borde : venda, 9 + m, p1, new PointF(p1.X + 13, p1.Y + 2));
                Trazo(g, capa == 0 ? borde : tela, 27 + m, o, Desde(o, 180 - q[3], torso - 12));
            }
            Trazo(g, faja, 8, new PointF(-12, -4), new PointF(13, -4));
            Bola(g, borde, cabeza, 18); Bola(g, piel, cabeza, 14.5f);
            GraphicsState e = g.Save();
            g.TranslateTransform(cabeza.X, cabeza.Y); g.RotateTransform(q[3] * .6f);
            using (var b = new SolidBrush(faja)) g.FillPie(b, -14.5f, -14.5f, 29, 29, 10, 160);
            using (var b = new SolidBrush(borde)) g.FillRectangle(b, 4, -4, 9, 4);
            var ala = new[] { new PointF(-34, -3), new PointF(2, -32), new PointF(36, -3) };
            using (var b = new SolidBrush(paja)) g.FillPolygon(b, ala);
            using (var l = new Pen(paja2, 2)) { g.DrawLine(l, 2, -30, -14, -4); g.DrawLine(l, 2, -30, 16, -4); }
            using (var l = new Pen(borde, 4) { LineJoin = LineJoin.Round }) g.DrawPolygon(l, ala);
            g.Restore(e);
            foreach (int capa in new[] { 0, 1 }) { float m = capa == 0 ? 7 : 0; Trazo(g, capa == 0 ? borde : tela, 10 + m, h1, c1, m1); Bola(g, capa == 0 ? borde : venda, m1, 7.5f + m / 2); }
        }
        g.Restore(antes);
    }

    // Se dibuja en un cuadro de 500 x 480 con el suelo en y = 400.
    public void Dibujar(Graphics g, double ahora, float alfa)
    {
        double vuelta = ahora % (Media * 2), t = vuelta % Media;
        bool cambio = vuelta >= Media;                  // en la segunda media ataca Marea
        // La arena se ve por una ventana inclinada.
        PointF[] v = Estilo.Puntos(-8, 66, 250, 60, 262, 50, 508, 46, 502, 486, 214, 494, 202, 504, -8, 508);
        Estilo.Borde(g, v, Estilo.Tenue(Estilo.Negro, alfa), 14); Estilo.Borde(g, v, Estilo.Tenue(Estilo.Blanco, alfa), 8);
        using (var b = new LinearGradientBrush(new RectangleF(-10, 40, 520, 480), Color.FromArgb((int)(255 * alfa), 10, 0, 150), Color.FromArgb((int)(255 * alfa), 40, 70, 226), 90f)) g.FillPolygon(b, v);
        GraphicsState todo = g.Save();
        using (var r = new GraphicsPath()) { r.AddPolygon(v); g.SetClip(r, CombineMode.Intersect); }
        GraphicsState antes = g.Save();
        float sacude = 0;
        foreach (Golpe p in Golpes) if (t >= p.En && t < p.En + .22) sacude = Math.Max(sacude, (float)(1 - (t - p.En) / .22) * 7 * p.Fuerza);
        g.TranslateTransform((float)Math.Sin(ahora * 90) * sacude, (float)Math.Cos(ahora * 77) * sacude * .6f);

        // Lineas de velocidad y plataforma a cuadros.
        for (int i = 0; i < 9; i++)
        {
            float x = 560 - (float)((ahora * (90 + i * 23 % 70) + i * 137) % 760), y = 84 + i * 31;
            using (var b = new SolidBrush(Color.FromArgb((int)(44 * alfa), 160, 200, 255))) g.FillPolygon(b, Estilo.Puntos(x, y, x + 150, y - 5, x + 140, y + 3, x, y + 5));
        }
        Suelo(g, alfa);

        g.TranslateTransform(0, 402);
        float[] a = Postura(Ataca, t), r1 = Postura(Recibe, t);
        // El robot siempre a la izquierda: en la segunda media la coreografia va en espejo.
        if (cambio) { a[0] = 500 - a[0]; r1[0] = 500 - r1[0]; Luchador(g, true, r1, false, ahora, alfa); Luchador(g, false, a, true, ahora, alfa); }
        else { Luchador(g, false, r1, true, ahora, alfa); Luchador(g, true, a, false, ahora, alfa); }

        foreach (Golpe p in Golpes)
        {
            float e = (float)((t - p.En) / .34);
            if (e < 0 || e > 1) continue;
            float x = cambio ? 500 - p.X : p.X, y = -p.Y * .62f, s = (18 + 44 * Suave(e)) * p.Fuerza, ve = (1 - e) * alfa;
            using (var l = new Pen(Color.FromArgb((int)(230 * ve), p.Quita > 0 ? Color.FromArgb(255, 226, 110) : Color.FromArgb(150, 220, 255)), 5 * (1 - e) + 1)) g.DrawEllipse(l, x - s, y - s, s * 2, s * 2);
            for (int i = 0; i < 9; i++)
            {
                double z = i * Math.PI * 2 / 9 + p.En * 7; float d = s * (.5f + .25f * (i % 3)), f = d + 20 * p.Fuerza * (1 - e);
                using (var l = new Pen(Color.FromArgb((int)(255 * ve), 255, 250, 220), 4) { StartCap = LineCap.Round, EndCap = LineCap.Triangle }) g.DrawLine(l, x + (float)Math.Cos(z) * d, y + (float)Math.Sin(z) * d, x + (float)Math.Cos(z) * f, y + (float)Math.Sin(z) * f);
            }
        }
        g.Restore(antes);
        g.Restore(todo);

        // Marcadores: cada media se recuperan los dos.
        float queda = 100;
        foreach (Golpe p in Golpes) if (t >= p.En) queda -= p.Quita * Math.Min(1, (float)(t - p.En) * 5);
        if (t > 6.4) queda += (100 - queda) * Suave((float)Math.Min(1, (t - 6.4) / .8));
        Barra(g, 0, "TUERCA", cambio ? queda : 100, false, alfa);
        Barra(g, 262, "MAREA", cambio ? 100 : queda, true, alfa);
    }
    static void Suelo(Graphics g, float alfa)
    {
        const float Yb = 372, Yf = 432, Pie = 492; const int N = 10, M = 3;
        Func<int, int, int, SolidBrush> B = delegate(int r, int v, int a) { return new SolidBrush(Color.FromArgb((int)(255 * alfa), r, v, a)); };
        Func<float, float, PointF> En = delegate(float u, float p) { float y = Yb + (Yf - Yb) * p * (.6f + .4f * p); float e = (y - Yb) / (Yf - Yb); return new PointF(46 - 40 * e + u * (408 + 80 * e), y); };
        Estilo.Borde(g, Estilo.Puntos(46, Yb, 454, Yb, 494, Yf, 494, Pie, 6, Pie, 6, Yf), Estilo.Tenue(Estilo.Negro, alfa), 8);
        using (SolidBrush a = B(36, 206, 44), b = B(12, 168, 32), c = B(250, 158, 44), d = B(176, 84, 16), f = B(120, 240, 72))
        {
            for (int j = 0; j < M; j++) for (int i = 0; i < N; i++) g.FillPolygon((i + j) % 2 == 0 ? a : b, new[] { En(i / (float)N, j / (float)M), En((i + 1f) / N, j / (float)M), En((i + 1f) / N, (j + 1f) / M), En(i / (float)N, (j + 1f) / M) });
            float w = 488f / (N * 2);
            for (int j = 0; j < 3; j++) for (int i = 0; i < N * 2; i++) g.FillRectangle((i + j) % 2 == 0 ? c : d, 6 + i * w, Yf + j * 20, w + .5f, 20.5f);
            for (int i = 0; i < N * 2; i++) g.FillPolygon(f, Estilo.Puntos(6 + i * w, Yf - 3, 6 + (i + 1) * w, Yf - 3, 6 + (i + .5f) * w, Yf + 11));
        }
    }
    static void Barra(Graphics g, float x, string nombre, float vida, bool derecha, float alfa)
    {
        PointF[] p = derecha ? Estilo.Puntos(x + 92, 0, x + 238, 0, x + 238, 25, x + 76, 25) : Estilo.Puntos(x, 0, x + 146, 0, x + 162, 25, x, 25);
        Estilo.Borde(g, p, Estilo.Tenue(Estilo.Cian, alfa), 4);
        using (var b = new SolidBrush(Estilo.Tenue(Estilo.Negro, alfa))) g.FillPolygon(b, p);
        Estilo.Letras(g, nombre, false, false, 19, Color.White, Color.White, Estilo.Negro, 0, new RectangleF(x + 10, 0, 218, 25), derecha ? StringAlignment.Far : StringAlignment.Near, alfa);
        Estilo.Vida(g, new RectangleF(x, 29, 238, 13), vida / 100, !derecha, alfa);
    }
}
