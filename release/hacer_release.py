#!/usr/bin/env python3
"""Hace el release: kit, instalador, ZIP de Windows, ZIP del codigo y SHA256SUMS.

    python release/hacer_release.py <base> <salida> [carpeta de compilacion]
"""
import hashlib, os, re, shutil, struct, subprocess, sys, tempfile, zipfile
from pathlib import Path

AQUI = Path(__file__).resolve().parent
RAIZ = AQUI.parent
VERSION = re.search(r'Version = "([\d.]+)"', (AQUI / 'instalador/Instalador.cs').read_text(encoding='utf-8'))[1]
CSC = 'C:/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe'
# Lo unico que entra en el repositorio y en el ZIP del codigo.
PUBLICO = ['.gitignore', '.gitattributes', 'CMakeLists.txt', 'CREDITOS.md', 'LICENSE', 'README.md', 'game.toml', 'minijuego.toml', 'preparar.ps1',
           'Documentation/LEEME.md', 'Documentation/TECNICO.md', 'Documentation/instalador.png', 'Documentation/logo.jpg', 'parches/pantalla.patch', 'prueba/crear_rom.py',
           'release/README.md', 'release/hacer_kit.py', 'release/hacer_release.py', 'release/docs/*.txt', 'release/instalador/*.cs', 'release/instalador/supersonic.receta', 'src/*.cpp', 'src/*.h', 'src/*.py']
VETADO = {'supersonic_datos.h', 'supersonic.dat', 'juego.gba', 'mine.bin'}
VETADAS = {'.gba', '.agb', '.sav', '.bin', '.ss0', '.cfg', '.gif'}


def publicos():
    for p in PUBLICO:
        hay = sorted(RAIZ.glob(p))
        if not hay:
            sys.exit(f'falta {p}')
        yield from (r for r in hay if r.name not in VETADO)


def revisar(carpeta, rom=None):
    casa = Path.home()
    malas = [x.lower().encode() for x in (str(casa), casa.as_posix())]
    trozos = []
    if rom:      # trozos del juego que no deben aparecer en ningun archivo
        d = rom.read_bytes()
        trozos = [d[i:i + 48] for i in range(0x1000, len(d) - 48, 0x9001) if len(set(d[i:i + 48])) > 20]
    for r in sorted(carpeta.rglob('*')):
        if not r.is_file():
            continue
        d = r.read_bytes()
        if r.name in VETADO or r.suffix.lower() in VETADAS or r.name.startswith(('recompiled_', 'mine_recompiled')):
            sys.exit(f'{r} no se puede publicar')
        if any(m in d.lower() for m in malas):
            sys.exit(f'{r} contiene la carpeta personal de este PC')
        for t in trozos:
            if t in d:
                sys.exit(f'{r} contiene datos de la ROM')


def icono(destino):
    """Un rombo partido por un rayo, en cuatro tamanos."""
    fotos = []
    for n in (16, 32, 48, 256):
        filas = b''
        for y in reversed(range(n)):
            for x in range(n):
                r = v = a = o = 0
                for sy in (.17, .5, .83):
                    for sx in (.17, .5, .83):
                        px, py = (x + sx) / n * 2 - 1, (y + sy) / n * 2 - 1
                        d = abs(px) + abs(py)
                        if d > .98:
                            continue
                        raya = px + (.22 if py < -.02 else -.22) * (1 if abs(py) < .8 else .4) - py * -.35
                        c = (20, 14, 34) if d > .84 else (255, 236, 150) if abs(raya) < .11 else (38, 176, 160) if raya < 0 else (150, 78, 214)
                        r, v, a, o = r + c[0], v + c[1], a + c[2], o + 1
                filas += bytes((a // o, v // o, r // o, o * 255 // 9)) if o else b'\0\0\0\0'
        mascara = b'\0' * (((n + 31) // 32 * 4) * n)
        fotos.append((n, struct.pack('<IiiHHIIiiII', 40, n, n * 2, 1, 32, 0, len(filas), 0, 0, 0, 0) + filas + mascara))
    cabeza, en = struct.pack('<HHH', 0, 1, len(fotos)), 6 + 16 * len(fotos)
    for n, d in fotos:
        cabeza += struct.pack('<BBBBHHII', n % 256, n % 256, 0, 0, 1, 32, len(d), en)
        en += len(d)
    destino.write_bytes(cabeza + b''.join(d for _, d in fotos))


def comprimir(carpeta, zip_, dentro):
    with zipfile.ZipFile(zip_, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for r in sorted(carpeta.rglob('*')):
            if r.is_file():
                z.write(r, f'{dentro}/{r.relative_to(carpeta).as_posix()}')


def main():
    base, salida = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    obra = Path(sys.argv[3]).resolve() if len(sys.argv) > 3 else base / 'build'
    rom = os.environ.get('ROM')
    repo, zips = salida / 'repositorio', salida / 'GitHub'
    for c in (repo, zips):
        if c.exists():
            sys.exit(f'{c} ya existe: elige otra salida o quitala')
    with tempfile.TemporaryDirectory(prefix='release-') as t:
        app = Path(t) / 'app'
        subprocess.run([sys.executable, AQUI / 'hacer_kit.py', base, obra, app / 'kit'], check=True)
        icono(Path(t) / 'icono.ico')
        subprocess.run([CSC, '/nologo', '/optimize', '/target:winexe', '/platform:x64', '/codepage:65001', f"/win32icon:{Path(t) / 'icono.ico'}",
                        f"/resource:{AQUI / 'instalador/supersonic.receta'},supersonic.receta", f"/out:{app / 'SonicBattle.exe'}", *map(str, sorted((AQUI / 'instalador').glob('*.cs')))], check=True)
        for n in ('LEEME.txt', 'README.txt'):
            (app / n).write_text((AQUI / 'docs' / n).read_text(encoding='utf-8'), encoding='utf-8-sig', newline='\r\n')
        shutil.copy2(RAIZ / 'LICENSE', app / 'LICENSE.txt')
        shutil.copy2(RAIZ / 'CREDITOS.md', app / 'CREDITOS.md')
        for r in publicos():
            d = repo / r.relative_to(RAIZ)
            d.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(r, d)
        for c in (app, repo):
            revisar(c, Path(rom) if rom else None)
        zips.mkdir(parents=True)
        w, s = zips / f'SonicBattleRecompiled-{VERSION}-windows.zip', zips / f'SonicBattleRecompiled-{VERSION}-source.zip'
        comprimir(app, w, 'Sonic Battle Recompiled')
        comprimir(repo, s, f'sonic-battle-recompiled-{VERSION}')
    (zips / 'SHA256SUMS.txt').write_text(''.join(f'{hashlib.sha256(z.read_bytes()).hexdigest()}  {z.name}\n' for z in (w, s)), newline='\n')
    for z in (w, s):
        print(f'{z.name}: {z.stat().st_size / 1e6:.1f} MB')


if __name__ == '__main__':
    main()
