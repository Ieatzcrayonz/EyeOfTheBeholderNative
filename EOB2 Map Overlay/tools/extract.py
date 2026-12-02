"""Extract Eye of the Beholder II (Amiga, WHDLoad) level data to JSON.

Usage: python -I extract.py <WHDLoad Data dir> <out dir>

File formats (as found in the Amiga WHDLoad install, worked out 2026-11-30):
  LEVELn.INF  - CPS/LCW (format80) compressed. Starts with two words, then
                EC <maz file name> (13 bytes) <wall set> ... ; each wall set is
                EC <name 13> <dec name 13> then FB records (FB w vmp dec special flags).
                A level may have several wall sets (areas with other graphics).
                Trigger table at the very END of the file: count (LE word), then
                count x 6 bytes (block, flags, script offset; LE words). Script
                offsets are relative to a base that isn't stored where we know of;
                it is found as the only offset where every entry lands on an
                opcode (>= $E0) that follows a $F0 (return).
                Script: EC E5 level sub block(LE) dir = go to another level;
                FF/FE F7 block = set/toggle every face of a block (moving wall).
  LEVELn.MAZ  - uncompressed, LE header w,h,bytesPerBlock (32,32,4) then 4 wall
                bytes per block (N,E,S,W). The INF names its MAZ (LEVEL16 has none
                of its own).
  ITEM.DAT    - BIG-endian: uint16 count, 14-byte records, uint16 nameCount + 35-byte names.
"""
import json, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lcw import cps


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


def find_file(data, name):
    for f in os.listdir(data):
        if f.lower() == name.lower():
            return os.path.join(data, f)
    return None


def parse_inf(inf):
    out = {'wallmap': {}, 'triggers': [], 'sets': [], 'movingWalls': []}
    m = re.match(rb'....\xec([a-zA-Z0-9.]+)\x00', inf, re.S)
    out['maz'] = m.group(1).decode() if m else None
    for m in re.finditer(rb'\xec([a-z0-9]+)\x00', inf):
        p = m.start() + 27
        if p >= len(inf) or inf[p] != 0xFB:
            continue
        out['sets'].append(m.group(1).decode())
        while p + 6 <= len(inf) and inf[p] == 0xFB:
            w, vmp, dec, sp, fl = inf[p + 1:p + 6]
            out['wallmap'].setdefault(w, {'vmp': vmp, 'dec': dec if dec != 0xFF else None, 'special': sp,
                                          'flags': fl, 'set': m.group(1).decode()})
            p += 6
    # trigger table at the end
    cnt = 0
    for c in range(1, 600):
        t = len(inf) - 2 - 6 * c
        if t < 0:
            break
        if struct.unpack('<H', inf[t:t + 2])[0] == c:
            cnt = c
            break
    if not cnt:
        return out
    ents = [struct.unpack('<HHH', inf[t + 2 + k * 6:t + 8 + k * 6]) for k in range(cnt)]
    offs = sorted({o for _, _, o in ents})
    # every entry on an opcode; of those bases, the one where most entries follow a return ($F0)
    cands = [b for b in range(1, t) if all(b + o < t and inf[b + o] >= 0xE0 for o in offs)]
    base = max(cands, key=lambda b: sum(inf[b + o - 1] == 0xF0 for o in offs)) if cands else None
    if base is None:
        print('  (script base not found)')
        return out
    ends = offs[1:] + [t - base]
    for blk, fl, o in ents:
        end = ends[offs.index(o)]
        sc = inf[base + o:base + end]
        goto = []
        for m in re.finditer(rb'\xec\xe5(.)(.)(..)', sc, re.S):
            gb = struct.unpack('<H', m.group(3))[0]
            if gb < 1024:
                goto.append({'level': m.group(1)[0], 'sub': m.group(2)[0], 'x': gb % 32, 'y': gb // 32})
        out['triggers'].append({'x': blk % 32, 'y': blk // 32, 'flags': fl, 'goto': goto})
    moving = set()
    for m in re.finditer(rb'[\xff\xfe]\xf7(..)', inf[base:t], re.S):
        b = struct.unpack('<H', m.group(1))[0]
        if b < 1024:
            moving.add(b)
    out['movingWalls'] = [{'x': b % 32, 'y': b // 32} for b in sorted(moving)]
    return out


def describe(v, wallmap):
    if v in wallmap:
        e = wallmap[v]
        d = {'kind': 'wallmap', 'special': e['special'], 'flags': e['flags'], 'vmp': e['vmp'], 'dec': e['dec']}
        if e['vmp'] == 0:
            d['kind'] = 'floordeco' if e['dec'] is not None else 'open'
        elif e['vmp'] in (4, 5) and e['flags'] & 1:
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
    it = open(find_file(data, 'ITEM.DAT'), 'rb').read()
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
    infos = {}
    for lvl in range(1, 17):
        inf, _ = cps(find_file(data, 'LEVEL%d.INF' % lvl))
        infos[lvl] = parse_inf(inf)
    for lvl in range(1, 17):
        info = infos[lvl]
        # the game loads the MAZ the INF names (its log shows "level2.maz"); triggers and stairs
        # only line up that way. LEVEL6.MAZ is then unused; 6 uses level5, 14 level12, 15 level14, 16 level15.
        maz = open(find_file(data, info['maz'] or 'LEVEL%d.MAZ' % lvl), 'rb').read()
        w, h, bpb = struct.unpack('<HHH', maz[:6])
        faces = [list(maz[6 + i * 4:10 + i * 4]) for i in range(w * h)]
        used = sorted({v for f in faces for v in f})
        # wall values this level's sets don't define: take them from a level on the same MAZ
        # (level 5 leaves many out that level 6 defines)
        for o in range(1, 17):
            if o != lvl and infos[o]['maz'] == info['maz']:
                for v in used:
                    if v not in info['wallmap'] and v in infos[o]['wallmap']:
                        info['wallmap'][v] = infos[o]['wallmap'][v]
        legend = {v: describe(v, info['wallmap']) for v in used}
        lvl_items = [x for x in items if x['level'] == lvl and x['block'] >= 0]
        doc = {'level': lvl, 'w': w, 'h': h, 'faces': faces, 'legend': legend, 'items': lvl_items, **info}
        doc['wallmap'] = {str(k): v for k, v in info['wallmap'].items()}
        json.dump(doc, open(os.path.join(outdir, 'level%d.json' % lvl), 'w'), indent=0)
        kinds = {}
        for v, d in legend.items():
            kinds.setdefault(d['kind'], []).append(v)
        gotos = [(t['x'], t['y'], g['level'], g['x'], g['y']) for t in info['triggers'] for g in t['goto']]
        print('L%d maz=%s sets=%s items=%d triggers=%d moving=%d goto=%s kinds=%s' % (
            lvl, info['maz'], info['sets'], len(lvl_items), len(info['triggers']),
            len(info['movingWalls']), gotos, kinds))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
