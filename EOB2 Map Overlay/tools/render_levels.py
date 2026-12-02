"""Draw every extracted level (maps/levelN.json) as a small picture: open squares light,
solid rock dark, stairs green, exits to other levels marked. Writes cluebook/levels.png.
python -I tools/render_levels.py"""
import json, os
from PIL import Image, ImageDraw

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.join(here, '..')
S = {'wall', 'decoration', 'wall feature', 'lever (up)', 'lever (down)', 'alcove', 'unknown'}
C = 9
tiles = []
for lv in range(1, 17):
    d = json.load(open(os.path.join(root, 'maps', 'level%d.json' % lv)))
    im = Image.new('RGB', (32 * C + 20, 32 * C + 30), (255, 255, 255))
    dr = ImageDraw.Draw(im)
    dr.text((4, 2), 'L%d %s' % (lv, d.get('maz')), fill=(200, 0, 0))
    for b in range(1024):
        x, y = b % 32, b // 32
        kinds = [d['legend'][str(v)]['kind'] for v in d['faces'][b]]
        col = (60, 60, 60) if all(k in S for k in kinds) else (225, 215, 190)
        if 'stairs' in kinds: col = (40, 170, 60)
        if 'door' in kinds: col = (200, 140, 60)
        dr.rectangle([10 + x * C, 18 + y * C, 10 + x * C + C - 1, 18 + y * C + C - 1], fill=col)
    for t in d['triggers']:
        if t['goto']:
            dr.ellipse([10 + t['x'] * C + 2, 18 + t['y'] * C + 2, 10 + t['x'] * C + C - 3, 18 + t['y'] * C + C - 3], fill=(0, 0, 255))
    tiles.append(im)
w, h = tiles[0].size
sh = Image.new('RGB', (4 * w, 4 * h), 'white')
for i, t in enumerate(tiles):
    sh.paste(t, ((i % 4) * w, (i // 4) * h))
sh.save(os.path.join(root, 'cluebook', 'levels.png'))
print('wrote cluebook/levels.png')
