"""Extract Eye of the Beholder (Amiga, WHDLoad) level data to JSON.

Usage: python -I extract.py <WHDLoad Data dir> <out dir>

File formats (as found in the Amiga WHDLoad install):
  LEVELn.MAZ  - uncompressed, LE header w,h,bytesPerBlock (32,32,4) then
                4 wall-face bytes per block in order N,E,S,W. Block = y*32+x.
  LEVELn.INF  - CPS/LCW (format80) compressed. Holds wall-type mapping
                (0xFB records), monster placements, scripts and triggers.
  ITEM.DAT    - BIG-endian on Amiga. uint16 count, 14-byte records, then
                uint16 nameCount + 35-byte names.
"""
import json, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lcw import cps

# Built-in wall values (ScummVM kEoB1WllFlagPreset + init()):
#   0 empty, 1/2 plain wall, 3-7 / 8-12 / 13-17 / 18-22 door sets
#   (first value of a set = closed, last = open), 23/24 stairs.
FLAG_PRESET = [0x07, 0x00, 0x40, 0xA8, 0x88, 0x88, 0x88, 0x9F, 0xA8, 0x88, 0x88, 0x88,
               0x9F, 0xAA, 0x8A, 0x8A, 0x8A, 0x9F, 0xAA, 0x8A, 0x8A, 0x8A, 0x9F, 0x03, 0x03]
TELEPORTER = 52


def builtin(v):
    if v == 0:
        return {'kind': 'open'}
    if v in (1, 2):
        return {'kind': 'wall'}
    if 3 <= v <= 22:
        base = 3 + (v - 3) // 5 * 5
        st = v - base
        return {'kind': 'door', 'set': (v - 3) // 5, 'state': 'closed' if st == 0 else 'open' if st == 4 else 'ajar'}
    if v == 23:
        return {'kind': 'stairs', 'dir': 'up'}
    if v == 24:
        return {'kind': 'stairs', 'dir': 'down'}
    return None


SPECIAL_NAMES = {0: 'decoration', 1: 'door', 2: 'wall feature', 3: 'lever (up)', 4: 'lever (down)',
                 10: 'alcove'}


def parse_inf(inf):
    out = {'wallmap': {}, 'monsters': [], 'triggers': [], 'monsterTypes': []}
    # wall mapping: EC <13 name><13 dat> then FB w vmp dec special flags ...
    for m in re.finditer(rb'\xec([a-z0-9]+)\x00', inf):
        p = m.start() + 25
        while p + 6 <= len(inf) and inf[p] == 0xFB:
            w, vmp, dec, sp, fl = inf[p + 1:p + 6]
            out['wallmap'][w] = {'vmp': vmp, 'dec': dec if dec != 0xFF else None, 'special': sp, 'flags': fl,
                                 'set': m.group(1).decode()}
            p += 6
    # monster records: 14 bytes, first byte runs 1,2,3...
    start = None
    for p in range(0x20, 0x200):
        if inf[p] == 1 and inf[p + 14] in (2, 0) and inf[p + 1] < 4:
            blk = struct.unpack('<H', inf[p + 2:p + 4])[0]
            if 0 < blk < 1024:
                start = p
                break
    # monster type names (before monster records)
    if start:
        hdr = inf[0x29:start]
        out['monsterTypes'] = [s.decode() for s in re.findall(rb'([a-z][a-z0-9]{2,})\x00', hdr) if s != b'maz']
        p, idx = start, 1
        while inf[p] == idx:
            r = inf[p:p + 14]
            blk = struct.unpack('<H', r[2:4])[0]
            out['monsters'].append({'x': blk % 32, 'y': blk // 32, 'pos': r[4], 'dir': r[5], 'type': r[6],
                                    'carries': r[12] or None})
            p += 14
            idx += 1
    # triggers: table at offset in first uint16
    toff = struct.unpack('<H', inf[:2])[0]
    cnt = struct.unpack('<H', inf[toff:toff + 2])[0]
    ents = []
    for k in range(cnt):
        e = inf[toff + 2 + k * 5:toff + 7 + k * 5]
        b = struct.unpack('<H', e[:2])[0]
        ents.append((b, e[2], struct.unpack('<H', e[3:5])[0]))
    offs = sorted({o for _, _, o in ents} | {toff})
    for b, fl, o in ents:
        end = offs[offs.index(o) + 1]
        texts = [t.decode('latin1') for t in re.findall(rb'\xf8([ -~]{3,}?)\x00', inf[o:end])]
        goto = []
        for m in re.finditer(rb'\xec\xe5(.)(..)', inf[o:end], re.S):
            gb = struct.unpack('<H', m.group(2))[0]
            goto.append({'level': m.group(1)[0], 'x': gb % 32, 'y': gb // 32})
        out['triggers'].append({'x': b % 32, 'y': b // 32, 'flags': fl, 'text': texts, 'goto': goto})
    # moving / illusionary walls: script opcodes FF/FE (set/toggle wall) with
    # sub-command F7 (= every face of a block). Matches the clue book's
    # hatched "Illusionary or Moveable Wall" squares exactly on level 1.
    script_start = min(offs)
    moving = set()
    for m in re.finditer(rb'[\xff\xfe]\xf7(..)', inf[script_start:toff], re.S):
        b = struct.unpack('<H', m.group(1))[0]
        if b < 1024:
            moving.add(b)
    out['movingWalls'] = [{'x': b % 32, 'y': b // 32} for b in sorted(moving)]
    return out


def describe(v, wallmap):
    if v in wallmap:
        e = wallmap[v]
        d = {'kind': 'wallmap', 'special': e['special'], 'flags': e['flags'], 'vmp': e['vmp'], 'dec': e['dec']}
        if v == TELEPORTER:
            d['kind'] = 'teleporter'
        elif e['vmp'] == 0:
            d['kind'] = 'floordeco' if e['dec'] is not None else 'open'
        elif e['vmp'] in (4, 5) and e['flags'] & 1:   # stairs graphics (levels 4-11 mark them special 2, no decoration)
            d['kind'] = 'stairs'
            d['dir'] = 'up' if e['vmp'] == 4 else 'down'
        elif e['special'] == 1:
            d['kind'] = 'door'
        else:
            d['kind'] = SPECIAL_NAMES.get(e['special'], 'special %d' % e['special'])
        return d
    b = builtin(v)
    return b or {'kind': 'unknown'}


def main(data, outdir):
    it = open(os.path.join(data, 'ITEM.DAT'), 'rb').read()
    n = struct.unpack('>H', it[:2])[0]
    off = 2 + n * 14
    nn = struct.unpack('>H', it[off:off + 2])[0]
    names = [it[off + 2 + i * 35:off + 37 + i * 35].split(b'\0')[0].decode('latin1') for i in range(nn)]
    items = []
    for i in range(n):
        r = it[2 + i * 14:16 + i * 14]
        blk = struct.unpack('>h', r[6:8])[0]
        items.append({'id': i, 'name': names[r[0]], 'idName': names[r[1]], 'flags': r[2], 'type': r[4],
                      'pos': r[5], 'block': blk, 'level': r[12], 'value': r[13] - 256 if r[13] > 127 else r[13]})
    os.makedirs(outdir, exist_ok=True)
    for lvl in range(1, 13):
        maz = open(os.path.join(data, 'LEVEL%d.MAZ' % lvl), 'rb').read()
        w, h, bpb = struct.unpack('<HHH', maz[:6])
        inf, _ = cps(os.path.join(data, 'LEVEL%d.INF' % lvl))
        info = parse_inf(inf)
        faces = [list(maz[6 + i * 4:10 + i * 4]) for i in range(w * h)]
        used = sorted({v for f in faces for v in f})
        legend = {v: describe(v, info['wallmap']) for v in used}
        lvl_items = [x for x in items if x['level'] == lvl and x['block'] >= 0]
        for m in info['monsters']:
            if m['carries']:
                m['carriesName'] = items[m['carries']]['name']
        doc = {'level': lvl, 'w': w, 'h': h, 'faces': faces, 'legend': legend,
               'items': lvl_items, **info}
        doc['wallmap'] = {str(k): v for k, v in info['wallmap'].items()}
        json.dump(doc, open(os.path.join(outdir, 'level%d.json' % lvl), 'w'), indent=0)
        kinds = {}
        for v, d in legend.items():
            kinds.setdefault(d['kind'], []).append(v)
        print('L%d items=%d monsters=%d triggers=%d types=%s kinds=%s' % (
            lvl, len(lvl_items), len(info['monsters']), len(info['triggers']), info['monsterTypes'], kinds))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
