"""Write eobmap.dat for the Eye of the Beholder II native port's map overlay (one text file, all levels).

Usage: python -I gen_mapdata.py <out file>

Line format (fields separated by a TAB; the port parses this):
  L  level  name  summary          start of a level
  K  value  kind                   wall value -> kind letter (below)
  F  hex                           4096 bytes of wall faces (N,E,S,W per block), static fallback
  I  x  y  name                    item lying here at level start
  W  x  y                          moving / illusionary wall (changed by a script)
  G  x  y  level  tx  ty           stairs / exit square leading to another level
  N  x  y  label  text             clue book note
Kinds: . open  # wall  D door closed  d door part open  O door open  U stairs up
       V stairs down  A alcove  S switch/feature  c decoration  f floor feature
       T teleporter  ? unknown
"""
import json, os, sys

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.join(here, '..')


def kind_letter(k):
    kd = k['kind']
    if kd == 'open': return '.'
    if kd == 'wall': return '#'
    if kd == 'door':
        st = k.get('state')
        return 'O' if st == 'open' else 'd' if st == 'ajar' else 'D'
    if kd == 'stairs': return 'U' if k.get('dir') == 'up' else 'V'
    if kd == 'alcove': return 'A'
    if kd in ('wall feature', 'lever (up)', 'lever (down)') or kd.startswith('special'): return 'S'
    if kd == 'decoration': return 'c'
    if kd == 'floordeco': return 'f'
    if kd == 'teleporter': return 'T'
    return '?'


def clean(s):
    return s.replace('\t', ' ').replace('\n', ' ')


out = []
for lvl in range(1, 17):
    d = json.load(open(os.path.join(root, 'maps', 'level%d.json' % lvl)))
    npath = os.path.join(root, 'notes', 'level%d.json' % lvl)
    notes = json.load(open(npath, encoding='utf-8')) if os.path.exists(npath) else None
    name = notes['name'] if notes else ''
    summ = notes['summary'] if notes else ''
    out.append('L\t%d\t%s\t%s' % (lvl, clean(name), clean(summ)))
    # every value 0..255 the live maze might hold: known ones from this level's legend + built-ins
    for v in range(256):
        k = d['legend'].get(str(v))
        if k is None:
            if v in (1, 2): k = {'kind': 'wall'}
            elif 3 <= v <= 22:
                st = (v - 3) % 5
                k = {'kind': 'door', 'state': 'closed' if st == 0 else 'open' if st == 4 else 'ajar'}
            elif v == 23: k = {'kind': 'stairs', 'dir': 'up'}
            elif v == 24: k = {'kind': 'stairs', 'dir': 'down'}
            elif v == 0: k = {'kind': 'open'}
            else: continue
        out.append('K\t%d\t%s' % (v, kind_letter(k)))
    out.append('F\t' + ''.join('%02x' % v for f in d['faces'] for v in f))
    for it in d['items']:
        b = it['block']
        out.append('I\t%d\t%d\t%s' % (b % 32, b // 32, clean(it['name'] or it['idName'] or 'item')))
    for m in d.get('movingWalls', []):
        out.append('W\t%d\t%d' % (m['x'], m['y']))
    for t in d['triggers']:
        for g in t.get('goto', []):
            out.append('G\t%d\t%d\t%d\t%d\t%d' % (t['x'], t['y'], g['level'], g['x'], g['y']))
    if notes:
        for n in notes['notes']:
            out.append('N\t%d\t%d\t%s\t%s' % (n['x'], n['y'], clean(n['n']), clean(n['text'])))
open(sys.argv[1], 'w', encoding='latin-1', errors='replace', newline='\n').write('\n'.join(out) + '\n')
print('wrote', sys.argv[1], len(out), 'lines')
