// El aspecto de los menus: marco dentado, pared de bloques, cuadros azules, botones de metal y letras con borde.
// Recuerda a los menus del juego, pero todo se dibuja aqui: no usa ningun dibujo, logotipo ni letra suya.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;

static class Estilo
{
    public static readonly Color Negro = Color.FromArgb(12, 10, 24), Blanco = Color.FromArgb(252, 252, 255), Amarillo = Color.FromArgb(255, 224, 24), Cian = Color.FromArgb(72, 220, 248);
    public static Color Tenue(Color c, float a) { return Color.FromArgb((int)(c.A * Math.Max(0, Math.Min(1, a))), c); }
    public static Color Mezcla(Color a, Color b, float t) { return Color.FromArgb((int)(a.R + (b.R - a.R) * t), (int)(a.G + (b.G - a.G) * t), (int)(a.B + (b.B - a.B) * t)); }
    public static PointF[] Puntos(params float[] v) { var p = new PointF[v.Length / 2]; for (int i = 0; i < p.Length; i++) p[i] = new PointF(v[i * 2], v[i * 2 + 1]); return p; }
    public static void Borde(Graphics g, PointF[] p, Color c, float ancho) { using (var l = new Pen(c, ancho) { LineJoin = LineJoin.Miter, MiterLimit = 3 }) g.DrawPolygon(l, p); }

    // --- Pared de bloques. Se dibuja una vez por color y tamano, y luego solo se desplaza.
    const float Largo = 132, Alto = 46, Caida = -.17f, Vuelta = Largo * 4;
    static readonly Dictionary<int, Bitmap> paredes = new Dictionary<int, Bitmap>();
    static float escala;
    public static void Pared(Graphics g, Color c, float f, int ancho, int alto, double ahora)
    {
        int mx = (int)Math.Ceiling(Vuelta * f), my = (int)Math.Ceiling(-Vuelta * Caida * f);
        Bitmap m;
        if (escala != f) { foreach (Bitmap b in paredes.Values) b.Dispose(); paredes.Clear(); escala = f; }
        if (!paredes.TryGetValue(c.ToArgb(), out m) || m.Width != ancho + mx || m.Height != alto + my)
        {
            if (m != null) m.Dispose();
            paredes[c.ToArgb()] = m = new Bitmap(ancho + mx, alto + my, PixelFormat.Format32bppPArgb);
            using (Graphics h = Graphics.FromImage(m)) Bloques(h, c, f, m.Width / f, m.Height / f);
        }
        float k = (float)(ahora * 9 % Vuelta) * f;
        GraphicsState antes = g.Save();
        g.ResetTransform();
        g.CompositingMode = CompositingMode.SourceCopy;
        g.DrawImageUnscaled(m, (int)-k, -my - (int)(k * Caida));
        g.Restore(antes);
    }
    static void Bloques(Graphics g, Color c, float f, float w, float h)
    {
        g.SmoothingMode = SmoothingMode.AntiAlias;
        g.Clear(Mezcla(c, Color.Black, .5f));
        g.MultiplyTransform(new Matrix(f, Caida * f, 0, f, 0, 0));
        int filas = (int)((h - w * Caida) / Alto) + 2, columnas = (int)(w / Largo) + 3;
        for (int j = -1; j < filas; j++)
            for (int i = -2; i < columnas; i++)
            {
                int n = ((i % 4 + 4) % 4 * 5 + (j + 8) * 7 + (j + 8) / 3 * 3) % 11;
                float x = i * Largo + (j & 1) * Largo / 2, y = j * Alto;
                Color cara = Mezcla(c, n < 5 ? Color.Black : Color.White, n < 5 ? n * .055f : (n - 5) * .035f);
                using (var b = new SolidBrush(cara)) g.FillRectangle(b, x + 2, y + 2, Largo - 4, Alto - 4);
                using (var b = new SolidBrush(Mezcla(cara, Color.White, .26f))) g.FillPolygon(b, Puntos(x + 2, y + 2, x + Largo - 2, y + 2, x + Largo - 10, y + 9, x + 2, y + 9));
                using (var b = new SolidBrush(Mezcla(cara, Color.Black, .3f))) g.FillPolygon(b, Puntos(x + Largo - 2, y + 2, x + Largo - 2, y + Alto - 2, x + Largo - 10, y + Alto - 2, x + Largo - 10, y + 9));
            }
    }

    // Franjas dentadas de arriba y abajo. "llega" las hace entrar desde fuera.
    public static void Marco(Graphics g, Color c, RectangleF t, float llega)
    {
        float i = t.X - 30, d = t.Right + 30, a = t.Y - 30, z = t.Bottom + 30, u = -150 * (1 - llega), v = 110 * (1 - llega);
        Franja(g, c, Puntos(i, a, d, a, d, 52 + u, 742, 70 + u, 704, 98 + u, i, 106 + u));
        Franja(g, c, Puntos(i, z, d, z, d, 676 + v, 560, 688 + v, 520, 660 + v, i, 668 + v));
    }
    static void Franja(Graphics g, Color c, PointF[] p)
    {
        Borde(g, p, Negro, 26); Borde(g, p, Blanco, 16);
        using (var b = new SolidBrush(c)) g.FillPolygon(b, p);
        GraphicsState antes = g.Save();
        using (var r = new GraphicsPath()) { r.AddPolygon(p); g.SetClip(r, CombineMode.Intersect); }
        using (var b = new SolidBrush(Mezcla(c, Color.Black, .1f))) for (float x = -600; x < 2000; x += 150) g.FillPolygon(b, Puntos(x, -400, x + 62, -400, x - 338, 1200, x - 400, 1200));
        g.Restore(antes);
        Borde(g, p, Negro, 5);
    }

    // Cuadro azul con rayas finas, como los de elegir ataque.
    public static void Cuadro(Graphics g, RectangleF r)
    {
        PointF[] p = Puntos(r.X, r.Y + 6, r.X + r.Width * .45f, r.Y + 6, r.X + r.Width * .45f + 8, r.Y, r.Right, r.Y, r.Right, r.Bottom - 26, r.Right - 26, r.Bottom, r.X, r.Bottom);
        GraphicsState antes = g.Save();
        g.TranslateTransform(9, 10);
        using (var b = new SolidBrush(Color.FromArgb(120, Negro))) g.FillPolygon(b, p);
        g.Restore(antes);
        Borde(g, p, Negro, 14); Borde(g, p, Blanco, 8);
        using (var b = new LinearGradientBrush(RectangleF.Inflate(r, 1, 1), Color.FromArgb(28, 98, 226), Color.FromArgb(14, 48, 164), 90f)) g.FillPolygon(b, p);
        using (var l = new Pen(Color.FromArgb(26, 255, 255, 255), 2)) for (float y = r.Y + 14; y < r.Bottom - 28; y += 7) g.DrawLine(l, r.X + 4, y, r.Right - 4, y);
    }
    // Placa negra inclinada para los titulos.
    public static void Placa(Graphics g, RectangleF r, Color filo, float a)
    {
        PointF[] p = Puntos(r.X, r.Y, r.Right, r.Y, r.Right - r.Height * .6f, r.Bottom, r.X, r.Bottom);
        using (var b = new SolidBrush(Tenue(Negro, a))) g.FillPolygon(b, p);
        using (var l = new Pen(Tenue(filo, a), 2)) g.DrawLine(l, r.X, r.Bottom, r.Right - r.Height * .6f, r.Bottom);
    }
    public static void Boton(Graphics g, RectangleF r, float luz, bool apagado, bool marcado, float a)
    {
        float m = r.X + r.Width * .56f;
        PointF[] p = Puntos(r.X + 8, r.Y + 8, m, r.Y + 8, m + 10, r.Y, r.Right, r.Y, r.Right - 4, r.Bottom - 12, r.Right - 16, r.Bottom, r.X, r.Bottom);
        Color alta = Mezcla(Color.FromArgb(226, 230, 240), Color.FromArgb(48, 196, 250), luz), baja = Mezcla(Color.FromArgb(156, 162, 180), Color.FromArgb(0, 92, 208), luz);
        if (marcado) { alta = Mezcla(Color.FromArgb(255, 226, 84), alta, luz * .35f); baja = Mezcla(Color.FromArgb(246, 132, 10), baja, luz * .35f); }
        if (apagado) { alta = Color.FromArgb(82, 98, 146); baja = Color.FromArgb(62, 76, 124); }
        Borde(g, p, Tenue(Negro, a), 11);
        using (var b = new LinearGradientBrush(RectangleF.Inflate(r, 1, 1), Tenue(alta, a), Tenue(baja, a), 90f)) g.FillPolygon(b, p);
        Borde(g, p, Tenue(apagado ? Color.FromArgb(108, 124, 170) : Blanco, a), 3);
    }
    // Flecha en forma de rayo que marca lo elegido.
    public static void Rayo(Graphics g, float x, float y, float a)
    {
        GraphicsState antes = g.Save();
        g.TranslateTransform(x, y);
        PointF[] p = Puntos(-26, -13, -6, -9, -9, -1, 4, -4, 2, -13, 24, 5, 1, 17, 0, 9, -17, 13, -13, 2, -24, 4);
        Borde(g, p, Tenue(Negro, a), 9);
        using (var b = new SolidBrush(Tenue(Blanco, a))) g.FillPolygon(b, p);
        g.Restore(antes);
    }
    // Barra de vida: 0..1. Sirve para la pelea y para el avance.
    public static void Vida(Graphics g, RectangleF r, float lleno, bool alReves, float a)
    {
        float s = r.Height * .5f;
        PointF[] p = alReves ? Puntos(r.X + s, r.Y, r.Right, r.Y, r.Right - s, r.Bottom, r.X, r.Bottom) : Puntos(r.X, r.Y, r.Right - s, r.Y, r.Right, r.Bottom, r.X + s, r.Bottom);
        Borde(g, p, Tenue(Negro, a), 10); Borde(g, p, Tenue(Cian, a), 5);
        using (var b = new SolidBrush(Tenue(Color.FromArgb(20, 18, 48), a))) g.FillPolygon(b, p);
        GraphicsState antes = g.Save();
        using (var c = new GraphicsPath()) { c.AddPolygon(p); g.SetClip(c, CombineMode.Intersect); }
        float w = r.Width * Math.Max(0, Math.Min(1, lleno));
        if (w > .5f)
        {
            var en = new RectangleF(alReves ? r.Right - w : r.X, r.Y, w, r.Height);
            using (var b = new LinearGradientBrush(new RectangleF(r.X, r.Y - 1, r.Width, r.Height + 2), Tenue(Color.FromArgb(255, 232, 72), a), Tenue(Color.FromArgb(248, 118, 16), a), 90f)) g.FillRectangle(b, en);
        }
        g.Restore(antes);
    }

    // --- Letras gordas con borde negro. "baila" ladea cada letra un poco.
    static readonly Dictionary<string, GraphicsPath> hechas = new Dictionary<string, GraphicsPath>();
    static readonly float[] giros = { -4, 3, -2, 5, -3, 2, 4 }, saltos = { 0, -3, 2, -2, 3, -1, 1 };
    static GraphicsPath Forma(string t, bool japones, bool baila)
    {
        string k = t + "|" + japones + baila;
        GraphicsPath todo;
        if (hechas.TryGetValue(k, out todo)) return todo;
        if (hechas.Count > 200) { foreach (GraphicsPath v in hechas.Values) v.Dispose(); hechas.Clear(); }      // el reloj escribe un texto nuevo cada segundo
        todo = new GraphicsPath();
        FontFamily f;
        try { f = new FontFamily(japones ? "Yu Gothic UI" : "Segoe UI Black"); } catch (ArgumentException) { f = new FontFamily("Arial"); }
        int s = (int)(f.IsStyleAvailable(FontStyle.Bold) ? FontStyle.Bold : FontStyle.Regular);
        using (f) using (var x = new StringFormat(StringFormat.GenericTypographic))
        {
            if (!baila) todo.AddString(t, f, s, 100, new PointF(0, 0), x);
            else
            {
                float en = 0;
                for (int i = 0; i < t.Length; i++)
                {
                    if (char.IsWhiteSpace(t[i])) { en += 34; continue; }
                    using (var u = new GraphicsPath())
                    {
                        u.AddString(t[i].ToString(), f, s, 100, new PointF(0, 0), x);
                        RectangleF c = u.GetBounds();
                        using (var m = new Matrix()) { m.Translate(en - c.X, saltos[i % 7]); m.RotateAt(giros[i % 7], new PointF(c.X + c.Width / 2, 70)); u.Transform(m); }
                        todo.AddPath(u, false);
                        en += c.Width + 8;
                    }
                }
            }
        }
        hechas[k] = todo;
        return todo;
    }
    public static void Letras(Graphics g, string t, bool japones, bool baila, float n, Color arriba, Color abajo, Color borde, float grosor, RectangleF en, StringAlignment donde, float a)
    {
        if (string.IsNullOrEmpty(t)) return;
        GraphicsPath p = Forma(t, japones, baila);
        RectangleF c = p.GetBounds();
        if (c.Width < 1) return;
        float k = Math.Min(n / 100, en.Width / c.Width);
        float x = donde == StringAlignment.Near ? en.X : donde == StringAlignment.Far ? en.Right - c.Width * k : en.X + (en.Width - c.Width * k) / 2;
        // La linea base es fija: con tildes o sin ellas, las palabras quedan a la misma altura.
        float y = en.Y + en.Height / 2 - 72 * k;
        GraphicsState antes = g.Save();
        g.TranslateTransform(x - c.X * k, y); g.ScaleTransform(k, k);
        if (grosor > 0) using (var l = new Pen(Tenue(borde, a), grosor / k) { LineJoin = LineJoin.Round }) g.DrawPath(l, p);
        using (var b = new LinearGradientBrush(new RectangleF(c.X - 2, 28, c.Width + 4, 86), Tenue(arriba, a), Tenue(abajo, a), 90f) { WrapMode = WrapMode.TileFlipXY }) g.FillPath(b, p);
        g.Restore(antes);
    }
}
