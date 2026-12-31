// Lo que hace el instalador, sin su ventana: entra la ROM del jugador y sale el port.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

public sealed class ErrorInstalacion : Exception
{
    public readonly string Clave;
    public ErrorInstalacion(string clave, string detalle) : base(detalle) { Clave = clave; }
}

// Los programas que abre la instalacion terminan con ella, pase lo que pase.
static class Grupo
{
    [StructLayout(LayoutKind.Sequential)]
    struct Limites
    {
        public long Proceso, Trabajo; public uint Marcas; public UIntPtr Min, Max; public uint Activos; public UIntPtr Afinidad; public uint Prioridad, Turnos;
        public ulong L, E, O, LB, EB, OB; public UIntPtr MemProceso, MemTrabajo, PicoProceso, PicoTrabajo;
    }
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern IntPtr CreateJobObject(IntPtr a, string n);
    [DllImport("kernel32.dll")] static extern bool SetInformationJobObject(IntPtr t, int c, ref Limites l, int n);
    [DllImport("kernel32.dll")] static extern bool AssignProcessToJobObject(IntPtr t, IntPtr p);
    static readonly IntPtr trabajo = Crear();
    static IntPtr Crear()
    {
        IntPtr t = CreateJobObject(IntPtr.Zero, null);
        var l = new Limites { Marcas = 0x2000 };
        SetInformationJobObject(t, 9, ref l, Marshal.SizeOf(typeof(Limites)));
        return t;
    }
    public static void Sumar(Process p) { try { AssignProcessToJobObject(trabajo, p.Handle); } catch { } }
}

public sealed class Instalador
{
    public const string Version = "1.0.0", Nombre = "Sonic Battle Recompiled", Exe = "SonicBattlePC.exe";
    const string RomSha1 = "8cf4fbbe73f6b1907ab9997caab4c4e7d9708937", MineSha1 = "71eb016d5aec98653fcfb82664fbf6275f57ae45";
    public const long Hacen = 1200000000L;

    public readonly string Kit;
    public volatile string Paso = "";
    public double Avance;
    public volatile bool Cancelado;
    public string Registro = "";
    readonly List<Process> vivos = new List<Process>();
    readonly object llave = new object();
    StreamWriter diario;

    public Instalador(string kit) { Kit = kit; }
    public static bool TieneKit(string carpeta) { return File.Exists(Path.Combine(carpeta, @"kit\compilar.txt")) && File.Exists(Path.Combine(carpeta, @"kit\toolchain\bin\clang++.exe")); }

    // --- Comprobaciones: null si todo va bien, o la clave de lo que falla.
    public string Examinar(string rom)
    {
        try
        {
            long n = new FileInfo(rom).Length;
            if (n < 192 || n > 64 << 20) return "mal_archivo";
            byte[] b = File.ReadAllBytes(rom);
            if (Sha1(b) == RomSha1) return null;
            string codigo = Encoding.ASCII.GetString(b, 0xAC, 4);
            if (codigo == "BSBE") return "mal_copia";
            return codigo.StartsWith("BSB") ? "mal_region" : "mal_juego";
        }
        catch (Exception) { return "mal_archivo"; }
    }
    static string Hex(byte[] b) { return BitConverter.ToString(b).Replace("-", "").ToLowerInvariant(); }
    static string Sha1(byte[] b) { using (var s = SHA1.Create()) return Hex(s.ComputeHash(b)); }

    public static long Libres(string carpeta)
    {
        ulong libre, total, todo;
        string en = Existente(carpeta);
        return en != null && GetDiskFreeSpaceEx(en, out libre, out total, out todo) ? (long)libre : 0;
    }
    static string Existente(string carpeta)
    {
        string en = Path.GetFullPath(carpeta);
        while (en != null && !Directory.Exists(en)) en = Path.GetDirectoryName(en);
        return en;
    }
    public static string MirarCarpeta(string carpeta)
    {
        try
        {
            string todo = Path.GetFullPath(carpeta), en = Existente(todo);
            if (Path.GetPathRoot(todo) == todo || en == null || todo.Length > 150) return "mal_carpeta";
            string prueba = Path.Combine(en, ".prueba-" + Guid.NewGuid().ToString("N"));
            File.WriteAllText(prueba, "");
            File.Delete(prueba);
            return Libres(todo) < Hacen ? "sin_sitio" : null;
        }
        catch { return "mal_carpeta"; }
    }
    public static string MirarPc() { return Environment.Is64BitOperatingSystem && Environment.OSVersion.Version.Major >= 6 ? null : "mal_pc"; }

    // --- La instalacion.
    // "hoja" es la de Super Sonic, o "" para conservar los dibujos que ya haya en la carpeta.
    public void Hacer(string rom, string destino, string idioma, bool conSuper, string hoja)
    {
        destino = Path.GetFullPath(destino).TrimEnd('\\');
        string registros = Path.Combine(destino, "registros"), obra = Path.Combine(destino, "_instalando");
        Directory.CreateDirectory(registros);
        Registro = Path.Combine(registros, "instalacion-" + DateTime.Now.ToString("yyyyMMdd-HHmmss") + ".log");
        diario = new StreamWriter(Registro, false, new UTF8Encoding(false)) { AutoFlush = true };
        var reloj = Stopwatch.StartNew();
        try
        {
            Decir(Nombre + " " + Version + "; " + Environment.OSVersion + "; " + Environment.ProcessorCount + " hilos; " + (MemoriaLibre() >> 20) + " MB libres");
            if (Abierto(destino)) throw new ErrorInstalacion("juego_abierto", Exe);
            Borrar(obra);
            string gen = Path.Combine(obra, "gen"), mine = Path.Combine(obra, "mine"), obj = Path.Combine(obra, "obj");
            foreach (string d in new[] { gen, mine, obj }) Directory.CreateDirectory(d);

            Entrar("paso_rom", 0);
            byte[] datos = File.ReadAllBytes(rom);
            if (Sha1(datos) != RomSha1) throw new ErrorInstalacion("mal_copia", "SHA-1 " + Sha1(datos));
            byte[] dibujos = conSuper && hoja != "" ? Hoja.Convertir(hoja, datos) : null;
            string copia = Path.Combine(obra, "juego.gba"), extra = Path.Combine(mine, "mine.bin");
            File.WriteAllBytes(copia, datos);
            byte[] programa = Descomprimir(datos, 0xF81D10);
            if (Sha1(programa) != MineSha1) throw new ErrorInstalacion("fallo", "Mine Hunt " + Sha1(programa));
            File.WriteAllBytes(extra, programa);

            Entrar("paso_traducir", 0.02);
            string traductor = Util("gba_recompile.exe");
            using (new Timer(delegate { Subir(Avance + (0.12 - Avance) * 0.03); }, null, 300, 300))
            {
                // El traductor no abre rutas con letras fuera de ASCII: se le dan nombres sueltos, dentro de su carpeta.
                foreach (string n in new[] { "game.toml", "minijuego.toml" }) Poner(Path.Combine(Kit, "motor", n), Path.Combine(obra, n));
                Correr(traductor, "--rom juego.gba --config game.toml --out gen --max-functions 65536", true, obra);
                Correr(traductor, @"--rom mine\mine.bin --config minijuego.toml --codegen-shards 8 --output-prefix mine_ --out mine", true, obra);
            }

            Entrar("paso_compilar", 0.12);
            List<string> piezas = Compilar(gen, mine, obj);
            Entrar("paso_enlazar", 0.93);
            string hecho = Path.Combine(obra, Exe), lista = Path.Combine(obra, "enlazar.rsp");
            var t = new StringBuilder();
            foreach (string p in piezas) t.Append(Rsp(p)).Append('\n');
            t.Append(File.ReadAllText(Path.Combine(Kit, "enlazar.txt")));
            File.WriteAllText(lista, t.ToString(), new UTF8Encoding(false));
            Correr(Util("clang++.exe"), "-O1 -s @" + C(lista) + " -o " + C(hecho), true);

            Entrar("paso_colocar", 0.97);
            if (Abierto(destino)) throw new ErrorInstalacion("juego_abierto", Exe);
            Hoja.Poner(destino, conSuper, dibujos);
            Decir("Super Sonic: " + (Hoja.Hecha(destino) ? "si" : "no"));
            Colocar(destino, hecho, copia, idioma);
            Subir(1);
            Decir("hecho en " + (int)reloj.Elapsed.TotalSeconds + " s");
        }
        catch (Exception e) { Decir("PARADO: " + e); throw; }
        finally
        {
            try { Borrar(obra); } catch (Exception e) { Decir("queda " + obra + ": " + e.Message); }
            diario.Dispose();
        }
    }

    // LZ77 de la BIOS de GBA.
    static byte[] Descomprimir(byte[] rom, int p)
    {
        int total = rom[p + 1] | rom[p + 2] << 8 | rom[p + 3] << 16, n = 0;
        p += 4;
        var b = new byte[total];
        while (n < total)
        {
            int marcas = rom[p++];
            for (int k = 7; k >= 0 && n < total; k--)
            {
                if ((marcas >> k & 1) == 0) { b[n++] = rom[p++]; continue; }
                int atras = ((rom[p] & 15) << 8 | rom[p + 1]) + 1, veces = (rom[p] >> 4) + 3;
                for (p += 2; veces-- > 0 && n < total; n++) b[n] = b[n - atras];
            }
        }
        return b;
    }

    // Compila varios archivos a la vez. Si el compilador falla en uno, se repite, y despues con menos optimizacion.
    List<string> Compilar(string gen, string mine, string obj)
    {
        string opciones = File.ReadAllText(Path.Combine(Kit, "compilar.txt")).Replace("\r", "").Replace("\n", " ");
        var fuentes = new List<FileInfo>();
        foreach (string d in new[] { gen, mine }) foreach (string f in Directory.GetFiles(d, "*.cpp")) fuentes.Add(new FileInfo(f));
        if (fuentes.Count < 10) throw new ErrorInstalacion("fallo", "el traductor solo hizo " + fuentes.Count + " archivos");
        fuentes.Sort(delegate(FileInfo a, FileInfo b) { return b.Length.CompareTo(a.Length); });
        long bytes = 0, hechos = 0;
        foreach (FileInfo f in fuentes) bytes += f.Length;
        int hilos = Compiladores(), siguiente = 0;
        Decir(fuentes.Count + " archivos, " + hilos + " a la vez");
        Exception error = null;
        var piezas = new List<string>();
        foreach (FileInfo f in fuentes) piezas.Add(Path.Combine(obj, f.Name + ".o"));
        var cuadrilla = new List<Thread>();
        long antes = 0;
        using (new Timer(delegate { long h = Interlocked.Read(ref hechos); if (h != antes) antes = h; double hasta = 0.12 + 0.81 * Math.Min(1, (h + bytes * 0.25) / bytes); Subir(Avance + Math.Max(0, hasta - Avance) * 0.02); }, null, 500, 500))
        {
            for (int i = 0; i < hilos; i++)
            {
                var hilo = new Thread(delegate()
                {
                    while (error == null && !Cancelado)
                    {
                        int k = Interlocked.Increment(ref siguiente) - 1;
                        if (k >= fuentes.Count) return;
                        try
                        {
                            for (int vez = 1; ; vez++)
                                try
                                {
                                    Correr(Util("clang++.exe"), opciones + (vez > 2 ? " -O0" : "") + " -I" + C(fuentes[k].DirectoryName) + " -c " + C(fuentes[k].FullName) + " -o " + C(piezas[k]), false);
                                    break;
                                }
                                catch (ErrorInstalacion e) { if (Cancelado || vez == 4) throw; Decir("otra vez " + fuentes[k].Name + ": " + e.Message); }
                            Interlocked.Add(ref hechos, fuentes[k].Length);
                            Subir(0.12 + 0.81 * Interlocked.Read(ref hechos) / bytes);
                        }
                        catch (Exception e) { error = e; }
                    }
                }) { IsBackground = true };
                hilo.Start();
                cuadrilla.Add(hilo);
            }
            foreach (Thread h in cuadrilla) h.Join();
        }
        if (Cancelado) throw new ErrorInstalacion("cancelado", "");
        if (error != null) throw error;
        return piezas;
    }

    void Colocar(string destino, string hecho, string rom, string idioma)
    {
        CopiarArbol(Path.Combine(Kit, "juego"), destino);
        Poner(hecho, Path.Combine(destino, Exe));
        Poner(rom, Path.Combine(destino, "juego.gba"));
        Directory.CreateDirectory(Path.Combine(destino, "saves"));
        CopiarArbol(Path.Combine(Kit, "licencias"), Path.Combine(destino, "licencias"));
        string mio = System.Reflection.Assembly.GetExecutingAssembly().Location, de = Path.GetDirectoryName(mio);
        if (!string.Equals(de.TrimEnd('\\'), destino, StringComparison.OrdinalIgnoreCase))
        {
            Poner(mio, Path.Combine(destino, Path.GetFileName(mio)));
            foreach (string n in new[] { "LICENSE.txt", "CREDITOS.md", "LEEME.txt", "README.txt" })
                if (File.Exists(Path.Combine(de, n))) Poner(Path.Combine(de, n), Path.Combine(destino, n));
        }
        // Lo ultimo: con este archivo, la carpeta es un juego instalado.
        File.WriteAllText(Path.Combine(destino, "instalacion.json"), "{\n  \"version\": \"" + Version + "\",\n  \"idioma\": \"" + idioma + "\"\n}\n");
    }

    // --- Jugar.
    public static bool Instalado(string c) { return File.Exists(Path.Combine(c, "instalacion.json")) && File.Exists(Path.Combine(c, Exe)) && File.Exists(Path.Combine(c, "juego.gba")); }
    public static string IdiomaDe(string c)
    {
        try { Match m = Regex.Match(File.ReadAllText(Path.Combine(c, "instalacion.json")), "\"idioma\": \"(\\w+)\""); if (m.Success) return m.Groups[1].Value; } catch { }
        return "en";
    }
    public static int Jugar(string c, string mas)
    {
        string registros = Path.Combine(c, "registros");
        Directory.CreateDirectory(registros);
        Directory.CreateDirectory(Path.Combine(c, "saves"));
        var info = new ProcessStartInfo(Path.Combine(c, Exe), @"--config game.toml --rom juego.gba --save saves\sonic_battle_usa.sav " + mas)
        { WorkingDirectory = c, UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true };
        using (var log = new StreamWriter(Path.Combine(registros, "ultima-partida.log"), false, new UTF8Encoding(false)) { AutoFlush = true })
        using (var p = new Process { StartInfo = info })
        {
            DataReceivedEventHandler leer = delegate(object s, DataReceivedEventArgs e) { if (e.Data != null) lock (log) log.WriteLine(e.Data); };
            p.OutputDataReceived += leer; p.ErrorDataReceived += leer;
            p.Start(); p.BeginOutputReadLine(); p.BeginErrorReadLine();
            p.WaitForExit();
            return p.ExitCode;
        }
    }
    public static bool Abierto(string c)
    {
        string p = Path.Combine(c, Exe);
        if (!File.Exists(p)) return false;
        try { using (File.Open(p, FileMode.Open, FileAccess.ReadWrite)) return false; } catch (IOException) { return true; }
    }

    // --- Herramientas.
    public void Cancelar()
    {
        Cancelado = true;
        lock (llave) foreach (Process p in vivos) try { if (!p.HasExited) p.Kill(); } catch { }
    }
    string Util(string n) { return Path.Combine(Kit, @"toolchain\bin", n); }
    static string C(string ruta) { return "\"" + ruta + "\""; }
    static string Rsp(string ruta) { return "\"" + ruta.Replace('\\', '/') + "\""; }
    void Entrar(string paso, double en) { Decir("== " + paso); Paso = paso; Subir(en); if (Cancelado) throw new ErrorInstalacion("cancelado", ""); }
    void Subir(double a) { lock (llave) if (a > Avance) Avance = Math.Min(1, a); }
    void Decir(string t) { lock (llave) try { diario.WriteLine(t); } catch { } }

    void Correr(string programa, string orden, bool contar, string en = null)
    {
        if (Cancelado) throw new ErrorInstalacion("cancelado", "");
        if (contar) Decir("> " + Path.GetFileName(programa) + " " + orden);
        var info = new ProcessStartInfo(programa, orden) { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true, WorkingDirectory = en ?? Kit };
        foreach (string n in new[] { "CPATH", "C_INCLUDE_PATH", "CPLUS_INCLUDE_PATH", "LIBRARY_PATH", "MSYS2_ROOT" }) info.EnvironmentVariables.Remove(n);
        info.EnvironmentVariables["PATH"] = Path.Combine(Kit, @"toolchain\bin") + ";" + Environment.SystemDirectory;
        var final = new Queue<string>();
        using (var p = new Process { StartInfo = info })
        {
            DataReceivedEventHandler leer = delegate(object s, DataReceivedEventArgs e) { if (e.Data != null) lock (final) { final.Enqueue(e.Data); if (final.Count > 25) final.Dequeue(); } };
            p.OutputDataReceived += leer; p.ErrorDataReceived += leer;
            try { p.Start(); } catch (System.ComponentModel.Win32Exception e) { throw new ErrorInstalacion("sin_kit", Path.GetFileName(programa) + ": " + e.Message); }
            Grupo.Sumar(p);
            try { p.PriorityClass = ProcessPriorityClass.BelowNormal; } catch { }
            // Si se cancelo mientras arrancaba, Cancelar() no lo ha visto.
            lock (llave) { vivos.Add(p); if (Cancelado) try { p.Kill(); } catch { } }
            p.BeginOutputReadLine(); p.BeginErrorReadLine();
            p.WaitForExit();
            lock (llave) vivos.Remove(p);
            if (Cancelado) throw new ErrorInstalacion("cancelado", "");
            if (p.ExitCode == 0) return;
            string texto = string.Join("\n", final.ToArray());
            Decir(texto);
            throw new ErrorInstalacion("fallo", Path.GetFileName(programa) + ": 0x" + p.ExitCode.ToString("X") + "\n" + (texto.Length > 300 ? texto.Substring(0, 300) : texto));
        }
    }

    // Cada compilador usa de 0,7 a 1 GB en los archivos grandes: tantos a la vez como quepan, dejando un hilo libre.
    static int Compiladores() { return Math.Max(1, (int)Math.Min(Math.Min(16, Environment.ProcessorCount - 1), MemoriaLibre() / (1100L << 20))); }
    static long MemoriaLibre()
    {
        var m = new Memoria { Largo = 64 };
        return GlobalMemoryStatusEx(ref m) ? (long)m.Libre : 4L << 30;
    }
    static void Poner(string de, string a) { File.Copy(de, a, true); File.SetAttributes(a, FileAttributes.Normal); }
    static void CopiarArbol(string de, string a)
    {
        Directory.CreateDirectory(a);
        foreach (string f in Directory.GetFiles(de)) Poner(f, Path.Combine(a, Path.GetFileName(f)));
        foreach (string d in Directory.GetDirectories(de)) CopiarArbol(d, Path.Combine(a, Path.GetFileName(d)));
    }
    static void Borrar(string c)
    {
        for (int i = 0; Directory.Exists(c); i++)
            try { Directory.Delete(c, true); return; } catch (Exception) { if (i == 5) throw; Thread.Sleep(300); }
    }
    [StructLayout(LayoutKind.Sequential)] struct Memoria { public uint Largo, Uso; public ulong Total, Libre, A, B, C, D, E; }
    [DllImport("kernel32.dll")] static extern bool GlobalMemoryStatusEx(ref Memoria m);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern bool GetDiskFreeSpaceEx(string c, out ulong libre, out ulong total, out ulong todo);
}
