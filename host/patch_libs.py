#!/usr/bin/env python3
"""Remenda copias de teste das libs do jogo p/ loader armhf/glibc:
- e_flags soft-float -> hard-float (pontes pcs cuidam dos floats)
- entradas 0 em INIT_ARRAY/FINI_ARRAY -> gadget bx lr da propria lib
  (Bionic ignora 0; glibc chama 0 e tambem -1, segfault PC=0)
Uso: patch_libs.py libtintin.so libStormGLOFT.so ..."""
import struct, sys

def patch(path):
    d = bytearray(open(path, 'rb').read())
    assert d[:4] == b'\x7fELF' and d[4] == 1 and d[5] == 1, path
    fl = struct.unpack('<I', d[36:40])[0]
    d[36:40] = struct.pack('<I', (fl & ~0x200) | 0x400)
    phoff = struct.unpack('<I', d[28:32])[0]
    phentsize, phnum = struct.unpack('<HH', d[42:46])
    loads, dyn = [], None
    for i in range(phnum):
        o = phoff + i * phentsize
        p_type, p_off, p_vaddr, _, p_filesz = struct.unpack('<IIIII', d[o:o+20])
        if p_type == 1:
            loads.append((p_vaddr, p_off, p_filesz))
        elif p_type == 2:
            dyn = (p_off, p_filesz)
    def v2o(v):
        for va, off, sz in loads:
            if va <= v < va + sz:
                return off + (v - va)
        return None
    tags = {}
    if dyn:
        for o in range(dyn[0], dyn[0] + dyn[1], 8):
            tag, val = struct.unpack('<iI', d[o:o+8])
            if tag == 0:
                break
            tags[tag] = val
    # gadget bx lr (ARM) num segmento executavel p/ entradas 0
    gadget = None
    for va, off, sz in loads:
        i = d.find(b'\x1e\xff\x2f\xe1', off, off + sz)
        if i >= 0:
            gadget = va + (i - off)
            break
    n = 0
    # Entrada 0 final sem relocacao: encolhe INIT/FINI_ARRAYSZ (glibc chama
    # 0/-1/endereco sem relocacao e segfaulta; Bionic ignora o 0).
    for addr_tag, size_tag in ((25, 27), (26, 28)):
        if addr_tag not in tags or size_tag not in tags:
            continue
        base = v2o(tags[addr_tag])
        if base is None:
            continue
        size = tags[size_tag]
        while size >= 4:
            v = struct.unpack('<I', d[base+size-4:base+size])[0]
            if v in (0, 0xffffffff, gadget):
                size -= 4
                n += 1
            else:
                break
        if size != tags[size_tag]:
            # regrava o valor do tag no segmento dinamico
            for o in range(dyn[0], dyn[0] + dyn[1], 8):
                tag, val = struct.unpack('<iI', d[o:o+8])
                if tag == size_tag:
                    d[o+4:o+8] = struct.pack('<I', size)
        open(path, 'wb').write(d)
    print(f"{path}: e_flags {fl:#x} -> {(fl & ~0x200) | 0x400:#x}, {n} entradas finais 0 cortadas (arraysz)")

for p in sys.argv[1:]:
    patch(p)
