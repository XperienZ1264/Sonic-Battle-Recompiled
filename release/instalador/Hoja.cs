// Los dibujos de Super Sonic salen de la hoja "Super Sonic: Battle Style Version 3" de Joe T.E., que el jugador descarga
// (con el boton Activar) o agrega a mano. Ni la hoja ni nada suyo va en este programa: supersonic.receta solo dice que pixel de la hoja (o del cuadro
// de Sonic de la ROM) va en cada sitio. El resultado queda en el PC del jugador, en supersonic.dat.
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Reflection;
using System.Security.Cryptography;

public static class Hoja
{
    public const string Pagina = "https://sgxp.me/mfz/91", Directa = "https://cdn.sgxp.me/mfz/Main/Sonic/Sonic_Super_Advance_V3Joe.gif", Archivo = "supersonic.dat";
    const int An = 670, Al = 1381, Cuadros = 0x47AFD8, Pose = 0x480;
    const string HojaSha1 = "b0b75aaeb178857377278a5feb827b15a928cfcf", DatosSha1 = "372577fc099a28657fac596ab83d894da3196d11";
    // Las piezas de 8x8 de un cuadro de 48x48: x, y, ancho, alto, primera baldosa.
    static readonly int[][] Piezas = { new[] { 0, 0, 32, 32, 0 }, new[] { 0, 32, 32, 16, 16 }, new[] { 32, 0, 16, 32, 24 }, new[] { 32, 32, 16, 16, 32 } };

    static string Sha1(byte[] b) { using (var s = SHA1.Create()) return BitConverter.ToString(s.ComputeHash(b)).Replace("-", "").ToLowerInvariant(); }
    // Pixeles en RGB, con lo transparente en blanco: da igual que la hoja sea GIF o este guardada como PNG.
    static byte[] Leer(string ruta)
    {
        if (new FileInfo(ruta).Length > 16 << 20) return null;
        using (var f = new MemoryStream(File.ReadAllBytes(ruta))) using (var i = new Bitmap(f))
        {
            if (i.Width != An || i.Height != Al) return null;
            var r = new byte[An * Al * 3];
            BitmapData d = i.LockBits(new Rectangle(0, 0, An, Al), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
            try
            {
                var fila = new byte[An * 4];
                for (int y = 0, k = 0; y < Al; y++)
                {
                    System.Runtime.InteropServices.Marshal.Copy(new IntPtr(d.Scan0.ToInt64() + (long)y * d.Stride), fila, 0, fila.Length);
                    for (int x = 0; x < An; x++) for (int c = 2; c >= 0; c--) r[k++] = fila[x * 4 + 3] < 128 ? (byte)255 : fila[x * 4 + c];
                }
            }
            finally { i.UnlockBits(d); }
            return r;
        }
    }
    // null si es la hoja buena; si no, la clave del aviso.
    public static string Examinar(string ruta)
    {
        try { byte[] p = Leer(ruta); return p != null && Sha1(p) == HojaSha1 ? null : "mal_hoja"; }
        catch { return "mal_imagen"; }
    }
    // Donde queda la hoja descargada mientras el instalador esta abierto.
    public static readonly string Temporal = Path.Combine(Path.GetTempPath(), "SonicBattle-hoja-" + System.Diagnostics.Process.GetCurrentProcess().Id, Path.GetFileName(Directa));
    // Baja la hoja del archivo de The Mystical Forest Zone. null si ha llegado y es la buena; si no, la clave del aviso.
    public static string Descargar(string url)
    {
        try
        {
            ServicePointManager.SecurityProtocol |= (SecurityProtocolType)3072;      // TLS 1.2, que .NET 4 no activa solo
            var p = (HttpWebRequest)WebRequest.Create(url);
            p.UserAgent = "Installer/1.0"; p.Timeout = p.ReadWriteTimeout = 20000;
            Directory.CreateDirectory(Path.GetDirectoryName(Temporal));
            using (WebResponse r = p.GetResponse()) using (Stream s = r.GetResponseStream()) using (FileStream f = File.Create(Temporal))
            {
                var b = new byte[16384];
                for (int n, total = 0; (n = s.Read(b, 0, b.Length)) > 0; f.Write(b, 0, n)) if ((total += n) > 4 << 20) return "mal_descarga";
            }
            return Examinar(Temporal) == null ? null : "mal_descarga";
        }
        catch { return "mal_descarga"; }
    }
    public static void Limpiar() { try { if (Directory.Exists(Path.GetDirectoryName(Temporal))) Directory.Delete(Path.GetDirectoryName(Temporal), true); } catch { } }
    public static bool Hecha(string carpeta)
    {
        try { return Sha1(File.ReadAllBytes(Path.Combine(carpeta, Archivo))) == DatosSha1; } catch { return false; }
    }

    public static byte[] Convertir(string ruta, byte[] rom)
    {
        byte[] hoja = Leer(ruta), b;
        if (hoja == null || Sha1(hoja) != HojaSha1) throw new ErrorInstalacion("mal_hoja", ruta);
        using (Stream s = Assembly.GetExecutingAssembly().GetManifestResourceStream("supersonic.receta")) using (var z = new DeflateStream(s, CompressionMode.Decompress)) using (var m = new MemoryStream()) { z.CopyTo(m); b = m.ToArray(); }
        int p = 4;
        byte[] paleta = Trozo(b, ref p, 32), oro = Trozo(b, ref p, 16);
        var color = new System.Collections.Generic.Dictionary<int, byte>();
        for (int n = b[p++]; n > 0; n--, p += 4) color[b[p] << 16 | b[p + 1] << 8 | b[p + 2]] = b[p + 3];
        byte[] icono = Trozo(b, ref p, 0x80);
        var cual = new ushort[284];
        for (int i = 0; i < 284; i++) cual[i] = 65535;
        var poses = new System.Collections.Generic.List<byte[]>();
        for (int n = Media(b, ref p); n > 0; n--)
        {
            int cuadro = Media(b, ref p);
            var im = new byte[48, 48];
            for (int t = Media(b, ref p); t > 0; t--)
            {
                int x = b[p], y = b[p + 1], l = b[p + 2], modo = b[p + 3], dx = (modo >> 2 & 3) - 1, dy = (modo >> 4 & 3) - 1;
                p += 4;
                int u = Media(b, ref p), v = Media(b, ref p);
                for (; l > 0; l--, x++, u += dx, v += dy)
                {
                    if ((modo & 3) == 0) { int k = (v * An + u) * 3; im[y, x] = color[hoja[k] << 16 | hoja[k + 1] << 8 | hoja[k + 2]]; }
                    else if ((modo & 3) == 3) im[y, x] = (byte)u;
                    else { byte c = DeRom(rom, cuadro, u, v); im[y, x] = (modo & 3) == 2 ? oro[c] : c; }
                }
            }
            var pose = new byte[Pose];
            foreach (int[] z in Piezas)
                for (int y = 0; y < z[3]; y++) for (int x = 0; x < z[2]; x++) pose[(z[4] + y / 8 * (z[2] / 8) + x / 8) * 32 + y % 8 * 4 + x % 8 / 2] |= (byte)(im[z[1] + y, z[0] + x] << 4 * (x & 1));
            int j = poses.FindIndex(delegate(byte[] o) { for (int i = 0; i < Pose; i++) if (o[i] != pose[i]) return false; return true; });
            if (j < 0) { j = poses.Count; poses.Add(pose); }
            cual[cuadro] = (ushort)j;
        }
        using (var m = new MemoryStream())
        {
            m.Write(new byte[] { 83, 66, 83, 49 }, 0, 4);       // "SBS1"
            m.Write(paleta, 0, 32);
            foreach (ushort c in cual) { m.WriteByte((byte)c); m.WriteByte((byte)(c >> 8)); }
            foreach (byte[] o in poses) m.Write(o, 0, Pose);
            m.Write(icono, 0, icono.Length);
            byte[] r = m.ToArray();
            if (Sha1(r) != DatosSha1) throw new ErrorInstalacion("fallo", "Super Sonic " + Sha1(r));
            return r;
        }
    }
    static byte DeRom(byte[] rom, int cuadro, int x, int y)
    {
        foreach (int[] z in Piezas)
        {
            int a = x - z[0], c = y - z[1];
            if (a < 0 || c < 0 || a >= z[2] || c >= z[3]) continue;
            byte o = rom[Cuadros + cuadro * Pose + (z[4] + c / 8 * (z[2] / 8) + a / 8) * 32 + c % 8 * 4 + a % 8 / 2];
            return (byte)((a & 1) == 1 ? o >> 4 : o & 15);
        }
        return 0;
    }
    static int Media(byte[] b, ref int p) { p += 2; return b[p - 2] | b[p - 1] << 8; }
    static byte[] Trozo(byte[] b, ref int p, int n) { var r = new byte[n]; Array.Copy(b, p, r, 0, n); p += n; return r; }

    // Deja la carpeta con Super Sonic o sin el. Sin datos nuevos se conserva lo que hubiera.
    public static void Poner(string carpeta, bool activo, byte[] datos)
    {
        string en = Path.Combine(carpeta, Archivo);
        if (!activo) { if (File.Exists(en)) File.Delete(en); }
        else if (datos != null) File.WriteAllBytes(en, datos);
    }
}
