#!/usr/bin/env python3
"""Reune lo que el instalador necesita ademas de la ROM del jugador.

    python release/hacer_kit.py <base> <carpeta de compilacion> <kit>

<base> es la carpeta de preparar.ps1, con el juego ya compilado. Al kit
van el motor y el codigo del port ya compilados, el traductor y el compilador recortado, con sus
licencias. Nunca entra nada generado a partir de la ROM: eso lo hace el instalador en cada PC.
"""
import os, re, shutil, subprocess, sys
from pathlib import Path

MSYS = Path(os.environ.get('MSYS2_ROOT', 'C:/msys64')) / 'clang64'
BIN = MSYS / 'bin'
PAQUETES = ['clang', 'clang-libs', 'llvm-libs', 'lld', 'compiler-rt', 'libc++', 'libunwind', 'crt', 'headers',
            'winpthreads', 'libwinpthread', 'zlib', 'zstd', 'libffi', 'libxml2', 'libiconv']
RAIZ = Path(__file__).resolve().parent.parent


def salida(*orden, **o):
    return subprocess.run([str(x) for x in orden], capture_output=True, text=True, check=True, **o).stdout


def poner(origen, destino):
    destino.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(origen, destino)


def dlls(*programas):
    hechas, faltan = [], list(programas)
    while faltan:
        for linea in salida(BIN / 'llvm-objdump.exe', '-p', faltan.pop()).splitlines():
            n = linea.split()[-1] if 'DLL Name' in linea else ''
            if n and (BIN / n).is_file() and n not in hechas:
                hechas.append(n)
                faltan.append(BIN / n)
    return hechas


def main():
    base, obra, kit = (Path(a).resolve() for a in sys.argv[1:4])
    if kit.exists():
        if any(kit.iterdir()) and not (kit / 'compilar.txt').is_file():
            sys.exit(f'{kit} no parece un kit: no se borra')
        shutil.rmtree(kit)
    os.environ['PATH'] = f"{BIN}{os.pathsep}{base / 'deps/bin'}{os.pathsep}{os.environ['PATH']}"
    ninja = BIN / 'ninja.exe'
    tools, motor, juego = kit / 'toolchain', kit / 'motor', kit / 'juego'

    # Cabeceras que usa el codigo traducido, segun el propio compilador.
    deps = salida(ninja, '-C', obra, '-t', 'deps')
    cabeceras, actual = set(), ''
    for linea in deps.splitlines():
        if not linea.startswith(' '):
            actual = linea
        elif '/generated/' in actual.split(':')[0]:
            r = Path(linea.strip())
            r = r if r.is_absolute() else obra / r
            if 'generated' not in r.relative_to(obra).parts[:1] if r.is_relative_to(obra) else True:
                cabeceras.add(r.resolve())
    for r in cabeceras:
        if r.is_relative_to(MSYS):
            poner(r, tools / r.relative_to(MSYS))
        elif r.is_relative_to(base):
            poner(r, motor / 'include' / r.relative_to(base))
        else:
            sys.exit(f'cabecera inesperada: {r}')

    ordenes = salida(ninja, '-C', obra, '-t', 'commands', 'SonicBattlePC.exe').splitlines()
    una = next(l for l in ordenes if 'SonicBattlePC/recompiled_000.cpp.obj' in l and ' -c ' in l)
    opciones = [d for d in re.findall(r'(?<=\s)-D\S+', una) if '"' not in d]
    for d in re.findall(r'(?<=\s)-I(\S+)', una):
        d = Path(d)
        if d.is_relative_to(base) and (motor / 'include' / d.relative_to(base)).is_dir():
            opciones.append('-Imotor/include/' + d.relative_to(base).as_posix())
    opciones += ['-O1', '-std=gnu++20', '-w']
    (kit / 'compilar.txt').write_text('\n'.join(opciones) + '\n', newline='\n')

    # Lo que se enlaza y no sale de la ROM.
    # CMake solo lo pone en un .rsp cuando la orden es muy larga (depende de la ruta de la carpeta).
    rsp = obra / 'CMakeFiles/SonicBattlePC.rsp'
    for viejo in (rsp, obra / 'SonicBattlePC.exe'):
        viejo.unlink(missing_ok=True)
    salida(ninja, '-C', obra, '-d', 'keeprsp', 'SonicBattlePC.exe')
    if rsp.exists():
        enlace = rsp.read_text()
    else:
        enlace = ordenes[-1][ordenes[-1].index(' CMakeFiles/SonicBattlePC.dir/'):].split(' && ')[0]
        enlace = re.sub(r'\s-o\s+\S+|\s-Wl,--(?:out-implib|major|minor)\S*', ' ', enlace)
    partes, usados = [], {}
    for p in enlace.split():
        p = p.strip('"')
        if '/generated/' in p:
            continue
        if p.endswith(('.obj', '.a', '.res')):
            r = Path(p) if Path(p).is_absolute() else obra / p
            nombre = r.name
            if usados.setdefault(nombre, r) != r:
                sys.exit(f'nombre repetido: {nombre}')
            poner(r, motor / 'lib' / nombre)
            partes.append('motor/lib/' + nombre)
        else:
            partes.append(p)
    pila = ['-Xlinker', '--stack', '-Xlinker', '16777216']
    (kit / 'enlazar.txt').write_text('\n'.join(pila + partes) + '\n', newline='\n')

    # Compilador: programas, y las bibliotecas que el mismo dice que abre al enlazar.
    poner(BIN / 'clang.exe', tools / 'bin/clang++.exe')
    poner(BIN / 'ld.lld.exe', tools / 'bin/ld.lld.exe')
    traductor = base / 'gbarecomp/bc/gba_recompile.exe'
    poner(traductor, tools / 'bin/gba_recompile.exe')
    for n in dlls(BIN / 'clang.exe', BIN / 'ld.lld.exe', traductor):
        poner(BIN / n, tools / 'bin' / n)
    orden = subprocess.run([str(BIN / 'clang++.exe'), 'x.o', *[p for p in partes if p.startswith('-l')], '-###'], capture_output=True, text=True).stderr
    for p in re.findall(r'"([^"]+)"', orden):
        r = Path(p.replace('\\\\', '\\'))
        if p.startswith('-l'):
            r = next((MSYS / 'lib' / f'lib{p[2:]}{e}' for e in ('.dll.a', '.a') if (MSYS / 'lib' / f'lib{p[2:]}{e}').is_file()), r)
        if r.suffix in ('.o', '.a') and r.is_file():
            r = Path(os.path.normpath(r))
            poner(r, tools / r.relative_to(MSYS))

    # Lo que acompana al juego instalado.
    for n in ('game.toml', 'minijuego.toml'):
        poner(RAIZ / n, motor / n)
    poner(RAIZ / 'game.toml', juego / 'game.toml')
    poner(base / 'deps/bin/SDL2.dll', juego / 'SDL2.dll')
    for n in ('libc++.dll', 'libunwind.dll', 'libwinpthread-1.dll'):
        if (BIN / n).is_file():
            poner(BIN / n, juego / n)
    shutil.copytree(obra / 'assets', juego / 'assets')

    lic = kit / 'licencias'
    for n in PAQUETES:
        d = MSYS / 'share/licenses' / n
        if d.is_dir():
            shutil.copytree(d, lic / 'compilador' / n)
    m = base / 'gbarecomp'
    for n in ('LICENSE', 'PERMISSIONS.md', 'THIRD_PARTY_ATTRIBUTION.md', 'third_party/MPL-2.0.txt'):
        poner(m / n, lic / 'gbarecomp' / Path(n).name)
    for r in sorted(m.glob('external/**/LICENSE*')) + sorted(m.glob('external/**/PROVENANCE.md')) + sorted(m.glob('external/**/licenses/*')) + sorted(m.glob('third_party/*/LICENSE*')) + sorted(m.glob('third_party/*/COPYING*')):
        if '.git' not in r.parts and r.is_file():
            poner(r, lic / 'gbarecomp' / r.relative_to(m))
    poner(base / 'recomp-ui/LICENSE', lic / 'recomp-ui/LICENSE')
    shutil.copytree(base / 'recomp-ui/licenses', lic / 'recomp-ui/fuentes')
    otros = base / 'recomp-ui/src/third_party'
    poner(otros / 'imgui/LICENSE.txt', lic / 'recomp-ui/Dear ImGui.txt')
    avisos = []
    for n in ('stb_image.h', 'stb_image_write.h', 'stb_truetype.h'):
        t = (otros / n).read_text(encoding='utf-8', errors='replace')
        avisos.append(f"== {n}\n" + t[t.rindex('This software is available under 2 licenses'):].replace('*/', ''))
    t = (otros / 'tinyfiledialogs.c').read_text(encoding='utf-8', errors='replace')
    avisos.append('== tinyfiledialogs\n' + t[:t.index('*/', t.lower().index('license'))])
    (lic / 'recomp-ui/stb y tinyfiledialogs.txt').write_text('\n'.join(avisos), encoding='utf-8')
    (lic / 'recomp-ui/OpenMoji.txt').write_text('OpenMoji (https://openmoji.org), CC BY-SA 4.0: https://creativecommons.org/licenses/by-sa/4.0/\n', encoding='utf-8')
    poner(m / 'platform/android/third_party/SDL/LICENSE.txt', lic / 'SDL2/LICENSE.txt')
    poner(base / 'zlib/LICENSE', lic / 'zlib/LICENSE')

    # Ninguna ruta de quien prepara el kit.
    casa = Path.home()
    malas = [str(casa).lower().encode(), casa.as_posix().lower().encode(), str(casa).lower().encode('utf-16-le')]
    for r in kit.rglob('*'):
        if r.is_file():
            d = r.read_bytes().lower()
            if any(x in d for x in malas):
                sys.exit(f'{r} contiene la carpeta personal de este PC')
    print(f"kit: {sum(r.stat().st_size for r in kit.rglob('*') if r.is_file()) / 1e6:.0f} MB, {sum(1 for r in kit.rglob('*') if r.is_file())} archivos")


if __name__ == '__main__':
    main()
