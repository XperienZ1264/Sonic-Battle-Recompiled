# Saca de la ROM el programa del minijuego Mine Hunt (comprimido con LZ77) para traducirlo.
#   python minijuego.py ROM.gba salida.bin
import hashlib, sys
from pathlib import Path

SHA1 = '71eb016d5aec98653fcfb82664fbf6275f57ae45'
rom, salida = Path(sys.argv[1]).read_bytes(), Path(sys.argv[2])
p = 0xF81D10
total = int.from_bytes(rom[p + 1:p + 4], 'little')
p += 4
b = bytearray()
while len(b) < total:
    marcas = rom[p]
    p += 1
    for k in range(7, -1, -1):
        if len(b) >= total:
            break
        if marcas >> k & 1:
            atras = ((rom[p] & 15) << 8 | rom[p + 1]) + 1
            for _ in range((rom[p] >> 4) + 3):
                b.append(b[-atras])
            p += 2
        else:
            b.append(rom[p])
            p += 1
if hashlib.sha1(b).hexdigest() != SHA1:
    sys.exit('El programa de Mine Hunt no coincide con el esperado')
if not salida.exists() or salida.read_bytes() != b:
    salida.write_bytes(b)
