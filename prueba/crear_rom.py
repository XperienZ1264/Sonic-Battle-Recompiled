"""Crea una mini ROM propia (sin datos de ningun juego) para probar el proceso."""
import hashlib, struct, sys
from pathlib import Path

out = Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
rom = bytearray(0x10000)
def arm(addr, *ops):
    for i, op in enumerate(ops): struct.pack_into("<I", rom, addr + i * 4, op)
arm(0, 0xEA00002E)                      # b 0xC0
rom[0xA0:0xAC] = b"PRUEBA\0\0\0\0\0\0"; rom[0xAC:0xB2] = b"ZZZE00"; rom[0xB2] = 0x96
rom[0xBD] = (-(sum(rom[0xA0:0xBD]) + 0x19)) & 0xFF
arm(0xC0,
    0xE3A00301,                         # mov r0,#0x04000000
    0xE3A01B01, 0xE3811003,             # mov r1,#0x400 ; orr r1,#3  (modo 3, BG2)
    0xE1C010B0,                         # strh r1,[r0]
    0xE3A02406,                         # mov r2,#0x06000000
    0xE3A03C96,                         # mov r3,#0x9600 (38400 pixeles)
    0xE3A0401F,                         # mov r4,#0x1F (rojo)
    0xE0C240B2,                         # strh r4,[r2],#2
    0xE2533001,                         # subs r3,r3,#1
    0x1AFFFFFC,                         # bne al strh
    0xEAFFFFFE)                         # b .
(out / "prueba.gba").write_bytes(rom)
sha = hashlib.sha1(rom).hexdigest()
(out / "prueba.toml").write_text(f'''[game]
name = "Prueba tecnica"
short_name = "prueba"

[program]
name = "Prueba tecnica"
id = "prueba"
load_address = 0x08000000
size = 0x00010000
entry_pc = 0x08000000

[identity]
sha1 = "{sha}"

[rom]
sha1 = "{sha}"

[save]
type = "sram"
path = "saves/prueba.sav"
''', encoding="utf-8")
print(sha)
