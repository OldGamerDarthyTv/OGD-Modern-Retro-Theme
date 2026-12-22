#!/usr/bin/env python3
# OGD Modern Retro Theme - icons and wallpapers of the themes (Prisma, Metro, Aurora, Orizzonte) from the two packs
# made with ChatGPT for #OGD Productions (22/12/2026). Standard library only.
#   python -I Crea-Icone-Temi.py <folder of OGD-Collezione-Completa> <folder of OGD-Collezione> <Patch/Assets>
# Icons: renamed like Win10Modern and rewritten in the Windows format (frames under 256 px as 32-bit bitmaps, like
# Fix-IcoFrames.py; the pictures stay identical). What a pack does not have falls back to Win10Modern in Win10Icons.ps1.
# Left out on purpose:
#   - collegamento.ico: it fills the middle of the frame, as an overlay it would cover every shortcut's icon
#   - cartella-aperta.ico: always yellow, it does not match the closed folder (the closed one is used for both)
#   - marchio-ogd.ico and the wallpapers with that mark: it is not the #OGD logo
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio) - GPL-3.0-or-later
import json, pathlib, shutil, struct, sys, zlib

STYLES = {'10-Prisma': 'Prisma', '8-Metro': 'Metro', '7-Aurora': 'Aurora', 'XP-Orizzonte': 'Orizzonte'}
BASE = {   # OGD-Collezione (16 icons)
    'cartella': ['Cartelle/Cartella', 'Esplora-file/Cartella-aperta'], 'desktop': ['Cartelle/Desktop'],
    'documenti': ['Cartelle/Documenti'], 'download': ['Cartelle/Download'], 'immagini': ['Cartelle/Immagini'],
    'musica': ['Cartelle/Musica'], 'video': ['Cartelle/Video'], 'cestino-pieno': ['Dispositivi/Cestino-pieno'],
    'cestino-vuoto': ['Dispositivi/Cestino-vuoto'], 'disco': ['Dispositivi/Disco-locale'],
    'questo-pc': ['Dispositivi/Questo-PC'], 'rete': ['Dispositivi/Rete'], 'ricerca': ['Comandi/Cerca'],
    'impostazioni': ['Comandi/Impostazioni', 'Comandi/Pannello-di-controllo'], 'terminale': ['Comandi/Terminale'],
}
FULL = {   # OGD-Collezione-Completa (38 icons)
    'disco-sistema': ['Dispositivi/Disco-di-sistema'], 'unita-rete': ['Dispositivi/Unita-di-rete'],
    'unita-rete-scollegata': ['Dispositivi/Unita-di-rete-scollegata'], 'accesso-rapido': ['Esplora-file/Accesso-rapido'],
    'galleria': ['Esplora-file/Galleria'], 'home': ['Esplora-file/Home'], 'raccolte': ['Esplora-file/Raccolte'],
    'recenti': ['Esplora-file/Recenti'], 'accessibilita': ['Pannello/Accessibilita'],
    'area-geografica': ['Pannello/Area-geografica'], 'caratteri': ['Pannello/Caratteri'],
    'cronologia-file': ['Pannello/Cronologia-file'], 'data-ora': ['Pannello/Data-e-ora'],
    'credenziali': ['Pannello/Gestione-credenziali'], 'gestione-dispositivi': ['Pannello/Gestione-dispositivi'],
    'internet': ['Pannello/Opzioni-Internet'], 'programmi-predefiniti': ['Pannello/Programmi-predefiniti'],
    'ripristino': ['Pannello/Ripristino'], 'sistema': ['Pannello/Sistema'], 'strumenti': ['Pannello/Strumenti-di-Windows'],
    'archivio': ['Tipi-di-file/Archivio', 'Cartelle/Archivio-ZIP'], 'codice': ['Tipi-di-file/Codice'],
    'configurazione': ['Tipi-di-file/Configurazione'], 'documento': ['Tipi-di-file/Documento', 'Cartelle/File-di-testo'],
    'audio': ['Tipi-di-file/File-audio'], 'registro': ['Tipi-di-file/File-di-registro'],
    'file-sistema': ['Tipi-di-file/File-di-sistema'], 'video': ['Tipi-di-file/File-video'],
    'foglio-calcolo': ['Tipi-di-file/Foglio-di-calcolo'], 'font': ['Tipi-di-file/Font'],
    'immagine-disco': ['Tipi-di-file/Immagine-disco'], 'immagine': ['Tipi-di-file/Immagine'],
    'installazione': ['Tipi-di-file/Installazione'], 'log': ['Tipi-di-file/Log'],
    'presentazione': ['Tipi-di-file/Presentazione'], 'script': ['Tipi-di-file/Script'],
}


def png_rgba(data):
    """8-bit, non-interlaced RGBA PNG -> (width, height, rows top to bottom)."""
    pos, idat, w, h = 8, b'', 0, 0
    while pos < len(data):
        size, kind = struct.unpack('>I4s', data[pos:pos + 8]); body = data[pos + 8:pos + 8 + size]; pos += 12 + size
        if kind == b'IHDR':
            w, h, depth, color, _c, _f, inter = struct.unpack('>IIBBBBB', body)
            if (depth, color, inter) != (8, 6, 0): raise ValueError(f'PNG non RGBA a 8 bit: {depth},{color},{inter}')
        elif kind == b'IDAT': idat += body
    raw, stride, prev, rows = zlib.decompress(idat), w * 4, bytearray(w * 4), []
    for y in range(h):
        f = raw[y * (stride + 1)]; line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - 4] if i >= 4 else 0; b = prev[i]; c = prev[i - 4] if i >= 4 else 0
            if f == 1: line[i] = (line[i] + a) & 255
            elif f == 2: line[i] = (line[i] + b) & 255
            elif f == 3: line[i] = (line[i] + (a + b) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(line); prev = line
    return w, h, rows


def convert(data):
    n = struct.unpack_from('<H', data, 4)[0]; out = []
    for i in range(n):
        size, off = struct.unpack_from('<II', data, 14 + 16 * i); blob = data[off:off + size]
        w, h = struct.unpack('>II', blob[16:24])
        if w < 256:
            _, _, rows = png_rgba(blob); px = bytearray()
            for r in reversed(rows):
                r[0::4], r[2::4] = r[2::4], r[0::4]; px += r
            mask = bytes(((w + 31) // 32) * 4 * h)
            blob = struct.pack('<IiiHHIIiiII', 40, w, h * 2, 1, 32, 0, len(px) + len(mask), 0, 0, 0, 0) + px + mask
        out.append((w, h, blob))
    head, off, body = struct.pack('<HHH', 0, 1, n), 6 + 16 * n, b''
    for w, h, b in sorted(out, key=lambda x: x[0]):
        head += struct.pack('<BBBBHHII', w % 256, h % 256, 0, 0, 1, 32, len(b), off + len(body)); body += b
    return head + body


if __name__ == '__main__':
    full, base, assets = map(pathlib.Path, sys.argv[1:4])
    walls = assets / 'OGD-Sfondi-Temi'; walls.mkdir(exist_ok=True)
    for src, style in STYLES.items():
        done = []
        for names, folder in ((BASE, base / src / 'icone-ico'), (FULL, full / src / 'ico')):
            for name, targets in names.items():
                ico = convert((folder / (name + '.ico')).read_bytes())
                for t in targets:
                    to = assets / 'OGD-Icone-Temi' / style / (t + '.ico'); to.parent.mkdir(parents=True, exist_ok=True)
                    to.write_bytes(ico); done.append(t + '.ico')
        for tone in ('chiaro', 'scuro'):
            shutil.copyfile(base / src / 'wallpapers' / f'{src}-{tone}-4K.jpg', walls / f'OGD-Stile-{style}-{tone}.jpg')
        info = {'Name': f'Icone {style} di #OGD Productions, generate con ChatGPT (22/12/2026); per le altre si usa il set moderno', 'Icons': sorted(done)}
        (assets / 'OGD-Icone-Temi' / style / 'icons-manifest.json').write_text(json.dumps(info, indent=1, ensure_ascii=True) + '\n', encoding='ascii', newline='\n')
        print(style, len(done), 'icone')
