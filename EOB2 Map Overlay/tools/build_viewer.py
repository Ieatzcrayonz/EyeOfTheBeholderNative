"""Bundle maps/level*.json into a single self-contained maps/eob1_maps.html."""
import json, os, sys

here = os.path.dirname(os.path.abspath(__file__))
mapdir = os.path.join(here, '..', 'maps')
levels = []
for i in range(1, 13):
    p = os.path.join(mapdir, 'level%d.json' % i)
    if os.path.exists(p):
        d = json.load(open(p))
        d.pop('wallmap', None)
        npath = os.path.join(here, '..', 'notes', 'level%d.json' % i)
        if os.path.exists(npath):
            d['clue'] = json.load(open(npath, encoding='utf-8'))
        levels.append(d)
tpl = open(os.path.join(here, 'viewer_template.html'), encoding='utf-8').read()
out = tpl.replace('/*__DATA__*/null', json.dumps(levels, separators=(',', ':')))
open(os.path.join(mapdir, 'eob1_maps.html'), 'w', encoding='utf-8').write(out)
print('wrote', len(levels), 'levels')
