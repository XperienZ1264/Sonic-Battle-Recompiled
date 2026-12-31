// La ventana del instalador, dibujada entera con GDI+. Se maneja con raton, teclado o mando.
//   SonicBattle.exe                                      instala o, si ya esta instalado aqui, abre el juego
//   SonicBattle.exe --instalar                           vuelve a abrir el instalador; en un juego instalado, solo la opcion de Super Sonic
//   SonicBattle.exe --silencio <rom> <carpeta> [idioma] [hoja | si | no]  instala sin ventana; "si" descarga la hoja de Super Sonic y "no" lo quita
//   SonicBattle.exe --pagina <n> <imagen.png> [idioma] [segundo]   una pagina quieta, para revisarla
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyTitle("Sonic Battle Recompiled")]
[assembly: AssemblyProduct("Sonic Battle Recompiled")]
[assembly: AssemblyVersion("1.0.0.0")]

enum Pagina { Idioma, Intro, Rom, Carpeta, Super, Obra, Hecho, Fallo }
sealed class Boton { public string Texto; public RectangleF En; public bool Apagado, Marcado; public Action Pulsar; public float Luz; }

sealed class Ventana : Form
{
    const float An = 1280, Al = 720;
    static readonly Color Fondo = Color.FromArgb(12, 40, 130), Tinta = Estilo.Blanco, Gris = Color.FromArgb(190, 212, 255), Verde = Color.FromArgb(128, 255, 128), Rojo = Color.FromArgb(255, 186, 170);
    readonly Instalador inst;
    readonly Pelea pelea = new Pelea();
    readonly Stopwatch reloj = Stopwatch.StartNew();
    readonly System.Windows.Forms.Timer pulso = new System.Windows.Forms.Timer { Interval = 15 };
    readonly List<Boton> botones = new List<Boton>();
    readonly Dictionary<string, Font> letras = new Dictionary<string, Font>();
    Pagina pagina;
    int elegido, pulsos;
    double desde, ultimo, obraDesde;
    long libres;   // se mira al entrar en la pagina: hacerlo en cada cuadro atasca la ventana con discos lentos
    string rom = "", estadoRom = "falta", destino, estadoCarpeta, fallo = "", detalle = "", nota = "";
    float mostrado;
    Thread obrero;
    bool cerrando, sinMando, conSuper, hojaYa;
    readonly bool soloSuper;
    string hoja = "", estadoHoja = "falta";
    uint mandoAntes;
    public string JugarEn;

    // Con "instalado" (la carpeta de un juego) solo se cambia la opcion de Super Sonic.
    public Ventana(string kit, string instalado = null)
    {
        soloSuper = instalado != null;
        inst = new Instalador(kit);
        Text = Instalador.Nombre;
        try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
        SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.UserPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true);
        StartPosition = FormStartPosition.CenterScreen;
        Rectangle p = Screen.PrimaryScreen.WorkingArea;
        float f = Math.Min(p.Width * .72f / An, p.Height * .8f / Al);
        ClientSize = new Size((int)(An * f), (int)(Al * f));
        MinimumSize = new Size(760, 460);
        BackColor = Fondo; AllowDrop = true; KeyPreview = true;
        string aqui = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
        destino = Instalador.Instalado(aqui) ? aqui : Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Games", Instalador.Nombre);
        string s = System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName;
        Palabras.Actual = Array.IndexOf(Palabras.Codigos, s) >= 0 ? s : "en";
        if (soloSuper) { Palabras.Actual = Instalador.IdiomaDe(instalado); destino = instalado; ASuper(); }
        else Ir(Pagina.Idioma);
        if (!soloSuper) elegido = Array.IndexOf(Palabras.Codigos, Palabras.Actual);
        pulso.Tick += delegate { if (!sinMando && ++pulsos % 3 == 0) Mando(); if (WindowState != FormWindowState.Minimized) Invalidate(); };
        pulso.Start();
    }

    // --- Paginas.
    static string T(string c) { return Palabras.Decir(c); }
    void Ir(Pagina a)
    {
        if (a == Pagina.Carpeta) { estadoCarpeta = Instalador.MirarCarpeta(destino); libres = Instalador.Libres(destino); }
        pagina = a; desde = reloj.Elapsed.TotalSeconds; nota = "";
        Poner();
        elegido = botones.Count - 1;
        while (elegido > 0 && botones[elegido].Apagado) elegido--;
        if (a == Pagina.Super && conSuper && !HojaLista) elegido = Ocupada ? 0 : estadoHoja == "mal_descarga" ? 1 : 3;
    }
    bool Ocupada { get { return estadoHoja == "leyendo" || estadoHoja == "bajando"; } }
    bool HojaLista { get { return hojaYa && hoja == "" || estadoHoja == "bien"; } }
    void ASuper()
    {
        hojaYa = Hoja.Hecha(destino);
        if (hojaYa) conSuper = true;
        Ir(Pagina.Super);
    }
    void Mas(string t, float x, float y, float w, float h, bool apagado, Action p) { botones.Add(new Boton { Texto = t, En = new RectangleF(x, y, w, h), Apagado = apagado, Pulsar = p }); }
    void Poner()
    {
        botones.Clear();
        const float Y = 612, H = 54;
        switch (pagina)
        {
            case Pagina.Idioma:
                for (int i = 0; i < 6; i++) { string c = Palabras.Codigos[i]; Mas(Palabras.Nombres[i], 590 + i % 2 * 300, 300 + i / 2 * 78, 280, 60, false, delegate { Palabras.Actual = c; Ir(Pagina.Intro); }); }
                break;
            case Pagina.Intro:
                Mas(T("atras"), 590, Y, 210, H, false, delegate { Ir(Pagina.Idioma); });
                Mas(T("sigue"), 960, Y, 210, H, false, delegate { string m = Instalador.MirarPc(); if (m != null) Mal(m, ""); else Ir(Pagina.Rom); });
                break;
            case Pagina.Rom:
                Mas(T("agregar"), 740, 536, 285, H, estadoRom == "leyendo", Abrir);
                Mas(T("atras"), 590, Y, 210, H, false, delegate { Ir(Pagina.Intro); });
                Mas(T("sigue"), 960, Y, 210, H, estadoRom != "bien", delegate { Ir(Pagina.Carpeta); });
                break;
            case Pagina.Carpeta:
                Mas(T("cambiar"), 740, 536, 285, H, false, Cambiar);
                Mas(T("atras"), 590, Y, 210, H, false, delegate { Ir(Pagina.Rom); });
                Mas(T("sigue"), 960, Y, 210, H, estadoCarpeta != null, ASuper);
                break;
            case Pagina.Super:
                Mas(T("super_no"), 598, 316, 276, 50, false, delegate { conSuper = false; Ir(Pagina.Super); elegido = 0; });
                Mas(T("super_si"), 894, 316, 276, 50, false, delegate { conSuper = true; if (HojaLista || Ocupada) Ir(Pagina.Super); else TomarHoja(Hoja.Temporal, true); });
                botones[conSuper ? 1 : 0].Marcado = true;
                if (conSuper)
                {
                    if (estadoHoja == "mal_descarga") botones[1].Texto = T("reintentar");
                    Mas(T("abrir_hoja"), 598, 526, 276, 50, false, delegate { try { Process.Start(Hoja.Pagina); } catch { } });
                    Mas(T("agregar_hoja"), 894, 526, 276, 50, estadoHoja == "leyendo", AbrirHoja);
                }
                if (soloSuper) Mas(T("salir"), 590, Y, 210, H, false, Close);
                else Mas(T("atras"), 590, Y, 210, H, false, delegate { Ir(Pagina.Carpeta); });
                Mas(T(soloSuper ? "guardar" : "instalar"), 960, Y, 210, H, conSuper && !HojaLista, soloSuper ? (Action)Guardar : Instalar);
                break;
            case Pagina.Obra: Mas(T("cancelar"), 960, Y, 210, H, inst.Cancelado, delegate { botones[0].Apagado = true; ThreadPool.QueueUserWorkItem(delegate { inst.Cancelar(); }); }); break;
            case Pagina.Hecho:
                Mas(T("acceso"), 590, 536, 320, H, false, Acceso);
                Mas(T("salir"), 590, Y, 210, H, false, Close);
                Mas(T("jugar"), 960, Y, 210, H, false, delegate { JugarEn = destino; Close(); });
                break;
            case Pagina.Fallo:
                Mas(T("ver"), 590, 536, 320, H, inst.Registro == "", delegate { try { Process.Start("notepad.exe", "\"" + inst.Registro + "\""); } catch { } });
                Mas(T("salir"), 590, Y, 210, H, false, Close);
                Mas(T("reintentar"), 960, Y, 210, H, false, delegate { Ir(rom == "" ? Pagina.Intro : Pagina.Rom); });
                break;
        }
    }
    void Mal(string clave, string que) { fallo = clave; detalle = que; Ir(Pagina.Fallo); }
    void Abrir() { using (var d = new OpenFileDialog { Title = T("rom"), Filter = "Game Boy Advance (*.gba)|*.gba|*.*|*.*" }) if (d.ShowDialog(this) == DialogResult.OK) Tomar(d.FileName); }
    void AbrirHoja() { using (var d = new OpenFileDialog { Title = T("hoja"), Filter = "GIF, PNG|*.gif;*.png|*.*|*.*" }) if (d.ShowDialog(this) == DialogResult.OK) TomarHoja(d.FileName); }
    string directa = Hoja.Directa;
    void TomarHoja(string ruta, bool bajar = false)
    {
        hoja = ruta; estadoHoja = bajar ? "bajando" : "leyendo"; conSuper = true;
        Ir(Pagina.Super);
        ThreadPool.QueueUserWorkItem(delegate
        {
            string m = bajar ? Hoja.Descargar(directa) : Hoja.Examinar(ruta);
            try { BeginInvoke((Action)delegate { if (hoja != ruta) return; estadoHoja = m ?? "bien"; if (pagina == Pagina.Super) Ir(Pagina.Super); }); } catch (InvalidOperationException) { }
        });
    }
    void Guardar()
    {
        try
        {
            if (Instalador.Abierto(destino)) { nota = T("juego_abierto"); return; }
            Hoja.Poner(destino, conSuper, conSuper && hoja != "" ? Hoja.Convertir(hoja, File.ReadAllBytes(Path.Combine(destino, "juego.gba"))) : null);
            nota = T("guardado");
        }
        catch (Exception e) { nota = e.Message; }
    }
    void Cambiar()
    {
        using (var d = new FolderBrowserDialog { Description = T("carpeta"), SelectedPath = Directory.Exists(destino) ? destino : "", ShowNewFolderButton = true })
        {
            if (d.ShowDialog(this) != DialogResult.OK) return;
            string c = d.SelectedPath;
            // Una carpeta con otras cosas dentro no se llena: el juego va en una suya.
            if (!Instalador.Instalado(c) && Directory.GetFileSystemEntries(c).Length > 0) c = Path.Combine(c, Instalador.Nombre);
            destino = c;
        }
        Ir(Pagina.Carpeta);
    }
    public void Tomar(string ruta)
    {
        rom = ruta; estadoRom = "leyendo";
        Ir(Pagina.Rom);
        ThreadPool.QueueUserWorkItem(delegate
        {
            string m = inst.Examinar(ruta);
            try { BeginInvoke((Action)delegate { if (rom != ruta) return; estadoRom = m ?? "bien"; if (pagina == Pagina.Rom) Ir(Pagina.Rom); }); } catch (InvalidOperationException) { }
        });
    }
    void Instalar()
    {
        inst.Avance = 0; inst.Paso = ""; inst.Cancelado = false; mostrado = 0; obraDesde = reloj.Elapsed.TotalSeconds;
        Ir(Pagina.Obra);
        string idioma = Palabras.Actual, dibujos = hoja;
        bool super = conSuper;
        obrero = new Thread(delegate()
        {
            string m = null, que = "";
            try { inst.Hacer(rom, destino, idioma, super, dibujos); }
            catch (ErrorInstalacion e) { m = e.Clave; que = e.Message; }
            catch (Exception e) { m = "fallo"; que = e.Message; }
            BeginInvoke((Action)delegate { obrero = null; if (cerrando) { Close(); return; } if (m == null) Ir(Pagina.Hecho); else Mal(m, m == "cancelado" ? "" : que); FlashWindow(Handle, true); });
        }) { IsBackground = true };
        obrero.Start();
    }
    void Acceso()
    {
        try
        {
            Type t = Type.GetTypeFromProgID("WScript.Shell");
            object s = Activator.CreateInstance(t), l = t.InvokeMember("CreateShortcut", BindingFlags.InvokeMethod, null, s, new object[] { Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), Instalador.Nombre + ".lnk") });
            Type k = l.GetType();
            k.InvokeMember("TargetPath", BindingFlags.SetProperty, null, l, new object[] { Path.Combine(destino, Path.GetFileName(Application.ExecutablePath)) });
            k.InvokeMember("WorkingDirectory", BindingFlags.SetProperty, null, l, new object[] { destino });
            k.InvokeMember("Save", BindingFlags.InvokeMethod, null, l, null);
            nota = T("acceso_hecho");
        }
        catch (Exception e) { nota = e.Message; }
    }

    // --- Entrada.
    float F { get { return Math.Min(ClientSize.Width / An, ClientSize.Height / Al); } }
    PointF Alli(Point p) { return new PointF((p.X - (ClientSize.Width - An * F) / 2) / F, (p.Y - (ClientSize.Height - Al * F) / 2) / F); }
    protected override void OnMouseMove(MouseEventArgs e)
    {
        bool en = false;
        for (int i = 0; i < botones.Count; i++) if (!botones[i].Apagado && botones[i].En.Contains(Alli(e.Location))) { elegido = i; en = true; }
        Cursor = en ? Cursors.Hand : Cursors.Default;
    }
    protected override void OnMouseDown(MouseEventArgs e) { if (e.Button == MouseButtons.Left) for (int i = 0; i < botones.Count; i++) if (botones[i].En.Contains(Alli(e.Location))) { Pulsar(i); return; } }
    void Pulsar(int i) { if (i >= 0 && i < botones.Count && !botones[i].Apagado) botones[i].Pulsar(); }
    void Mover(int dx, int dy)
    {
        if (elegido < 0 || elegido >= botones.Count) return;
        RectangleF de = botones[elegido].En;
        float mejor = 1e9f; int a = -1;
        for (int i = 0; i < botones.Count; i++)
        {
            if (i == elegido || botones[i].Apagado) continue;
            float x = botones[i].En.X + botones[i].En.Width / 2 - de.X - de.Width / 2, y = botones[i].En.Y - de.Y, l = x * dx + y * dy, o = Math.Abs(x * dy) + Math.Abs(y * dx);
            if (l > 10 && l + o * 2 < mejor && (dy != 0 || o < 10)) { mejor = l + o * 2; a = i; }
        }
        if (a >= 0) elegido = a;
    }
    void Atras() { if (pagina == Pagina.Intro) Ir(Pagina.Idioma); else if (pagina == Pagina.Rom) Ir(Pagina.Intro); else if (pagina == Pagina.Carpeta) Ir(Pagina.Rom); else if (pagina == Pagina.Super && !soloSuper) Ir(Pagina.Carpeta); }
    protected override bool ProcessCmdKey(ref Message m, Keys k)
    {
        switch (k)
        {
            case Keys.Left: Mover(-1, 0); return true;
            case Keys.Right: Mover(1, 0); return true;
            case Keys.Up: Mover(0, -1); return true;
            case Keys.Down: Mover(0, 1); return true;
            case Keys.Tab: for (int i = 1; i <= botones.Count; i++) if (!botones[(elegido + i) % botones.Count].Apagado) { elegido = (elegido + i) % botones.Count; break; } return true;
            case Keys.Enter: case Keys.Space: Pulsar(elegido); return true;
            case Keys.Escape: Atras(); return true;
        }
        return base.ProcessCmdKey(ref m, k);
    }
    void Mando()
    {
        uint b = 0;
        try
        {
            for (uint i = 0; i < 4; i++)
            {
                EstadoMando s;
                if (XInputGetState(i, out s) != 0) continue;
                b |= s.Botones;
                if (s.LX < -16000) b |= 4; if (s.LX > 16000) b |= 8; if (s.LY > 16000) b |= 1; if (s.LY < -16000) b |= 2;
            }
        }
        catch (DllNotFoundException) { sinMando = true; return; }
        uint n = b & ~mandoAntes;
        mandoAntes = b;
        if (Form.ActiveForm != this) return;
        if ((n & 1) != 0) Mover(0, -1); if ((n & 2) != 0) Mover(0, 1); if ((n & 4) != 0) Mover(-1, 0); if ((n & 8) != 0) Mover(1, 0);
        if ((n & 0x1000) != 0) Pulsar(elegido); else if ((n & 0x2000) != 0) Atras();
    }
    protected override void OnDragEnter(DragEventArgs e) { if ((pagina <= Pagina.Rom || pagina == Pagina.Super) && e.Data.GetDataPresent(DataFormats.FileDrop)) e.Effect = DragDropEffects.Copy; }
    protected override void OnDragDrop(DragEventArgs e) { var f = e.Data.GetData(DataFormats.FileDrop) as string[]; if (f != null && f.Length > 0) { if (pagina == Pagina.Super) TomarHoja(f[0]); else Tomar(f[0]); } }
    protected override void OnFormClosed(FormClosedEventArgs e) { Hoja.Limpiar(); base.OnFormClosed(e); }
    protected override void OnFormClosing(FormClosingEventArgs e)
    {
        if (obrero != null && obrero.IsAlive) { e.Cancel = true; cerrando = true; botones[0].Apagado = true; ThreadPool.QueueUserWorkItem(delegate { inst.Cancelar(); }); return; }
        base.OnFormClosing(e);
    }

    // --- Dibujo.
    Font L(string familia, float n, FontStyle s)
    {
        if (Palabras.Actual == "ja" && familia != "Consolas") familia = "Yu Gothic UI";
        string k = familia + n + s; Font f;
        if (!letras.TryGetValue(k, out f)) letras[k] = f = new Font(familia, n, s, GraphicsUnit.Pixel);
        return f;
    }
    static float Llegar(double t) { t = Math.Max(0, Math.Min(1, t)); return (float)(1 - Math.Pow(1 - t, 3)); }
    static Color Tenue(Color c, float a) { return Estilo.Tenue(c, a); }
    static bool Ja { get { return Palabras.Actual == "ja"; } }
    // Color del marco y de los bloques segun la pagina.
    static void Colores(Pagina p, out Color marco, out Color bloque)
    {
        switch (p)
        {
            case Pagina.Rom: case Pagina.Carpeta: case Pagina.Super: marco = Color.FromArgb(0, 124, 164); bloque = Color.FromArgb(24, 164, 224); break;
            case Pagina.Hecho: marco = Color.FromArgb(255, 176, 0); bloque = Color.FromArgb(20, 100, 236); break;
            case Pagina.Fallo: marco = Color.FromArgb(150, 14, 50); bloque = Color.FromArgb(226, 48, 78); break;
            default: marco = Color.FromArgb(248, 88, 0); bloque = Color.FromArgb(20, 100, 236); break;
        }
    }
    void Escribir(Graphics g, string t, Font f, Color c, RectangleF en) { using (var b = new SolidBrush(c)) using (var s = new StringFormat { Trimming = StringTrimming.EllipsisCharacter }) g.DrawString(t, f, b, en, s); }
    void Justo(Graphics g, string t, string familia, float n, FontStyle s, Color c, RectangleF en, StringAlignment a)
    {
        while (n > 11 && g.MeasureString(t, L(familia, n, s)).Width > en.Width) n -= 1;
        using (var x = new StringFormat { Alignment = a, LineAlignment = StringAlignment.Center, FormatFlags = StringFormatFlags.NoWrap }) using (var b = new SolidBrush(c)) g.DrawString(t, L(familia, n, s), b, en, x);
    }
    protected override void OnPaint(PaintEventArgs e)
    {
        e.Graphics.TranslateTransform((ClientSize.Width - An * F) / 2, (ClientSize.Height - Al * F) / 2);
        e.Graphics.ScaleTransform(F, F);
        Dibujar(e.Graphics, reloj.Elapsed.TotalSeconds);
    }
    void Dibujar(Graphics g, double ahora)
    {
        float paso = (float)Math.Min(.1, ahora - ultimo);
        ultimo = ahora;
        g.SmoothingMode = SmoothingMode.AntiAlias; g.TextRenderingHint = TextRenderingHint.AntiAliasGridFit;
        float x0 = -(ClientSize.Width / F - An) / 2 - 2, y0 = -(ClientSize.Height / F - Al) / 2 - 2, w = An - x0 * 2, h = Al - y0 * 2;
        Color marco, bloque;
        Colores(pagina, out marco, out bloque);
        Estilo.Pared(g, bloque, F, ClientSize.Width, ClientSize.Height, ahora);
        float llega = Llegar(ahora / .7), giro = Llegar((ahora - desde) / .35);
        GraphicsState antes = g.Save();
        g.TranslateTransform(36 - 60 * (1 - llega), 126);
        pelea.Dibujar(g, ahora, llega);
        g.Restore(antes);

        Estilo.Marco(g, marco, new RectangleF(x0, y0, w, h), llega);
        float sube = -120 * (1 - llega);
        Estilo.Letras(g, T(pagina == Pagina.Obra ? "instalando" : "instalador").ToUpperInvariant(), Ja, !Ja, 60, Color.White, Color.FromArgb(214, 226, 246), Estilo.Negro, 13, new RectangleF(44, 12 + sube, 620, 80), StringAlignment.Near, 1);
        Estilo.Letras(g, "SONIC BATTLE RECOMPILED", false, true, 27, Estilo.Amarillo, Color.FromArgb(255, 160, 0), Estilo.Negro, 8, new RectangleF(790, 6 + sube, 450, 46), StringAlignment.Far, 1);
        Estilo.Letras(g, "v" + Instalador.Version, false, false, 17, Color.White, Color.White, Estilo.Negro, 5, new RectangleF(960, 690 + 80 * (1 - llega), 280, 26), StringAlignment.Far, 1);

        RectangleF panel = new RectangleF(566 + 24 * (1 - llega), 122, 634, pagina == Pagina.Idioma ? 420 : 474);
        Estilo.Cuadro(g, panel);
        RectangleF texto = new RectangleF(592 + 26 * (1 - giro), 146, 582, 390);
        Color tinta = Tenue(Tinta, giro);
        Font cuerpo = L("Segoe UI Semibold", 23, FontStyle.Regular);
        switch (pagina)
        {
            case Pagina.Idioma: Escribir(g, T("idioma"), cuerpo, tinta, texto); break;
            case Pagina.Intro: Escribir(g, T("intro"), cuerpo, tinta, texto); break;
            case Pagina.Rom:
                Escribir(g, T("elegir"), cuerpo, tinta, texto);
                Caja(g, 412, T("rom"), rom == "" ? T("falta") : Path.GetFileName(rom), rom == "" ? "" : T(estadoRom), estadoRom == "bien" ? Verde : estadoRom == "leyendo" ? Gris : Rojo, giro);
                break;
            case Pagina.Carpeta:
                Escribir(g, T("donde"), cuerpo, tinta, texto);
                Caja(g, 368, T("carpeta"), destino, estadoCarpeta == null ? "" : T(estadoCarpeta), Rojo, giro);
                Justo(g, string.Format(T("sitio"), (Instalador.Hacen / 1e9).ToString("0.0"), (libres / 1e9).ToString("0")), "Segoe UI Semibold", 18, FontStyle.Regular, Tenue(Gris, giro), new RectangleF(592, 486, 578, 30), StringAlignment.Near);
                break;
            case Pagina.Super:
                Escribir(g, T("super"), L("Segoe UI Semibold", 21, FontStyle.Regular), tinta, new RectangleF(texto.X, 142, 582, 170));
                if (conSuper) Caja(g, 392, T("hoja"), hoja != "" ? Path.GetFileName(hoja) : hojaYa ? T("hoja_ya") : T("falta"), hoja == "" ? hojaYa ? T("bien") : "" : T(estadoHoja), HojaLista ? Verde : Ocupada ? Gris : Rojo, giro);
                else Escribir(g, T("sin_super"), cuerpo, Tenue(Gris, giro), new RectangleF(texto.X, 400, 578, 110));
                if (nota != "") Justo(g, nota, "Segoe UI Semibold", 18, FontStyle.Regular, Tenue(Tinta, giro), new RectangleF(592, 366, 578, 26), StringAlignment.Near);
                break;
            case Pagina.Obra: Obra(g, ahora, paso, giro); break;
            case Pagina.Hecho:
                Escribir(g, T("hecho"), cuerpo, tinta, texto);
                if (nota != "") Justo(g, nota, "Segoe UI Semibold", 18, FontStyle.Regular, Tenue(Verde, giro), new RectangleF(926, 536, 250, 54), StringAlignment.Near);
                break;
            case Pagina.Fallo:
                Escribir(g, fallo == "fallo" || fallo == "cancelado" ? T(fallo) : T("fallo") + "\n\n" + T(fallo), cuerpo, tinta, texto);
                if (detalle != "") Escribir(g, detalle, L("Consolas", 15, FontStyle.Regular), Tenue(Gris, giro), new RectangleF(592, 340, 580, 180));
                break;
        }
        for (int i = 0; i < botones.Count; i++)
        {
            Boton b = botones[i];
            bool en = i == elegido && !b.Apagado;
            b.Luz += ((en ? 1 : 0) - b.Luz) * Math.Min(1, paso * 14);
            RectangleF r = RectangleF.Inflate(b.En, b.Luz * 4, b.Luz * 2);
            Estilo.Boton(g, r, b.Luz, b.Apagado, b.Marcado, giro);
            Color alta = Estilo.Mezcla(Color.White, Estilo.Amarillo, b.Luz), baja = Estilo.Mezcla(Color.White, Color.FromArgb(255, 190, 0), b.Luz);
            if (b.Apagado) alta = baja = Color.FromArgb(150, 164, 206);
            Estilo.Letras(g, b.Texto, Ja || b.Texto == Palabras.Nombres[Array.IndexOf(Palabras.Codigos, "ja")], false, 24, alta, baja, Tenue(Estilo.Negro, b.Apagado ? .55f : 1), 7, RectangleF.Inflate(r, -24, 0), StringAlignment.Center, giro);
            if (b.Luz > .05f) Estilo.Rayo(g, r.X - 6 + (float)Math.Sin(ahora * 7) * 4, r.Y + r.Height / 2, b.Luz * giro);
        }
    }
    void Caja(Graphics g, float y, string titulo, string valor, string estado, Color color, float giro)
    {
        RectangleF r = new RectangleF(592, y, 578, 104);
        using (var b = new SolidBrush(Tenue(Color.FromArgb(8, 26, 96), giro))) g.FillRectangle(b, r);
        using (var l = new Pen(Tenue(estado == T("bien") ? Verde : Estilo.Cian, giro), 3)) g.DrawRectangle(l, r.X, r.Y, r.Width, r.Height);
        Estilo.Placa(g, new RectangleF(r.X, r.Y - 2, 420, 32), Estilo.Cian, giro);
        Estilo.Letras(g, titulo, Ja, false, 19, Color.White, Color.White, Estilo.Negro, 0, new RectangleF(r.X + 14, r.Y - 2, 370, 32), StringAlignment.Near, giro);
        Font f = L("Segoe UI Semibold", 19, FontStyle.Regular);
        if (g.MeasureString(valor, f).Width > 550) { int k = 1; while (g.MeasureString("…" + valor.Substring(k), f).Width > 550) k++; valor = "…" + valor.Substring(k); }
        Justo(g, valor, "Segoe UI Semibold", 19, FontStyle.Regular, Tenue(Tinta, giro), new RectangleF(r.X + 12, r.Y + (estado == "" ? 48 : 35), 554, 32), StringAlignment.Near);
        Justo(g, estado, "Segoe UI Semibold", 18, FontStyle.Regular, Tenue(color, giro), new RectangleF(r.X + 12, r.Y + 68, 554, 30), StringAlignment.Near);
    }
    void Obra(Graphics g, double ahora, float paso, float giro)
    {
        mostrado += ((float)inst.Avance - mostrado) * Math.Min(1, paso * 5);
        string[] pasos = { "paso_rom", "paso_traducir", "paso_compilar", "paso_enlazar", "paso_colocar" };
        int va = Array.IndexOf(pasos, inst.Paso);
        for (int i = 0; i < 5; i++)
        {
            float y = 150 + i * 46;
            RectangleF m = new RectangleF(596, y + 7, 22, 22);
            if (i < va) using (var l = new Pen(Tenue(Verde, giro), 4)) g.DrawLines(l, new[] { new PointF(m.X + 2, m.Y + 12), new PointF(m.X + 9, m.Y + 19), new PointF(m.X + 21, m.Y + 3) });
            else if (i == va) Estilo.Rayo(g, m.X + 9 + (float)Math.Sin(ahora * 7) * 3, m.Y + 10, giro);
            else using (var l = new Pen(Tenue(Gris, giro * .6f), 2)) g.DrawEllipse(l, RectangleF.Inflate(m, -3, -3));
            Justo(g, T(pasos[i]), i == va ? "Segoe UI Black" : "Segoe UI Semibold", 22, FontStyle.Regular, Tenue(i == va ? Tinta : Gris, giro), new RectangleF(634, y, 540, 36), StringAlignment.Near);
        }
        RectangleF b = new RectangleF(592, 440, 578, 34);
        Estilo.Vida(g, b, mostrado, false, giro);
        TimeSpan t = TimeSpan.FromSeconds(ahora - obraDesde);
        Estilo.Letras(g, (int)(mostrado * 100 + .5f) + "%", false, true, 40, Estilo.Amarillo, Color.FromArgb(255, 170, 0), Estilo.Negro, 9, new RectangleF(596, 388, 300, 44), StringAlignment.Near, giro);
        Estilo.Letras(g, (int)t.TotalMinutes + ":" + t.Seconds.ToString("00"), false, false, 26, Color.White, Color.White, Estilo.Negro, 7, new RectangleF(870, 390, 296, 44), StringAlignment.Far, giro);
        Escribir(g, T("espera"), L("Segoe UI Semibold", 18, FontStyle.Regular), Tenue(Gris, giro), new RectangleF(592, 490, 578, 60));
    }
    public void Foto(int n, string ruta, double en)
    {
        pulso.Stop();
        rom = @"D:\Juegos\Sonic Battle (USA).gba"; estadoRom = "bien"; destino = @"C:\Juegos\Sonic Battle Recompiled";
        if ((Pagina)n == Pagina.Super) { conSuper = en > 9; if (conSuper) { hoja = Hoja.Temporal; estadoHoja = "bien"; } }
        Ir((Pagina)n); estadoCarpeta = null; Poner();
        inst.Paso = "paso_compilar"; inst.Avance = mostrado = .58f; fallo = "fallo"; detalle = "clang++.exe: 0x1"; obraDesde = en - 95;
        for (int i = 0; i < botones.Count; i++) botones[i].Luz = i == elegido ? 1 : 0;
        ClientSize = new Size((int)An, (int)Al);
        desde = -9; ultimo = en;
        using (var i = new Bitmap((int)An, (int)Al)) { using (Graphics g = Graphics.FromImage(i)) Dibujar(g, en); i.Save(ruta, ImageFormat.Png); }
    }
    [StructLayout(LayoutKind.Sequential)] struct EstadoMando { public uint Paquete; public ushort Botones; public byte LT, RT; public short LX, LY, RX, RY; }
    [DllImport("xinput1_4.dll")] static extern uint XInputGetState(uint n, out EstadoMando s);
    [DllImport("user32.dll")] static extern bool FlashWindow(IntPtr v, bool i);
}

static class Programa
{
    [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
    [STAThread]
    static int Main(string[] a)
    {
        SetProcessDPIAware();
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        string aqui = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'), kit = Path.Combine(aqui, "kit"), uno = a.Length > 0 ? a[0] : "";
        if (uno == "--silencio" && a.Length >= 3)
        {
            var i = new Instalador(kit);
            string m = Instalador.MirarPc() ?? i.Examinar(a[1]) ?? Instalador.MirarCarpeta(a[2]);
            if (m != null) { Console.Error.WriteLine(Palabras.Decir(m)); return 2; }
            string dibujos = a.Length > 4 && a[4] != "no" ? a[4] : "";
            if (dibujos == "si") { m = Hoja.Descargar(Hoja.Directa); dibujos = Hoja.Temporal; }
            else m = dibujos != "" ? Hoja.Examinar(dibujos) : null;
            if (m != null) { Console.Error.WriteLine(Palabras.Decir(m)); return 2; }
            try { i.Hacer(a[1], a[2], a.Length > 3 ? a[3] : "en", dibujos != "" || a.Length < 5 && Hoja.Hecha(a[2]), dibujos); return 0; } catch (Exception e) { Console.Error.WriteLine(e.Message); return 1; } finally { Hoja.Limpiar(); }
        }
        if (uno == "--pagina" && a.Length >= 3)
        {
            using (var v = new Ventana(kit)) { if (a.Length > 3) Palabras.Actual = a[3]; v.Foto(int.Parse(a[1]), a[2], a.Length > 4 ? double.Parse(a[4], System.Globalization.CultureInfo.InvariantCulture) : 9.5); }
            return 0;
        }
        if (Instalador.Instalado(aqui) && uno != "--instalar") return Jugar(aqui);
        if (!Instalador.TieneKit(aqui))
        {
            if (Instalador.Instalado(aqui)) { using (var v = new Ventana(kit, aqui)) Application.Run(v); return 0; }
            Palabras.Actual = System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName;
            MessageBox.Show(Palabras.Decir("sin_kit"), Instalador.Nombre, MessageBoxButtons.OK, MessageBoxIcon.Error);
            return 1;
        }
        using (var v = new Ventana(kit))
        {
            if (uno != "" && File.Exists(uno)) v.Shown += delegate { v.Tomar(Path.GetFullPath(uno)); };
            Application.Run(v);
            return v.JugarEn != null ? Jugar(v.JugarEn) : 0;
        }
    }
    static int Jugar(string c)
    {
        bool solo;
        using (var m = new Mutex(true, "SonicBattleRecompiled-" + c.ToLowerInvariant().GetHashCode(), out solo))
        {
            if (!solo) return 0;
            int n;
            try { n = Instalador.Jugar(c, ""); } catch (Exception e) { MessageBox.Show(e.Message, Instalador.Nombre, MessageBoxButtons.OK, MessageBoxIcon.Error); return -1; }
            if (n != 0) { Palabras.Actual = Instalador.IdiomaDe(c); MessageBox.Show(Palabras.Decir("juego_fallo") + "\n\n" + Path.Combine(c, "registros"), Instalador.Nombre, MessageBoxButtons.OK, MessageBoxIcon.Warning); }
            return n;
        }
    }
}
