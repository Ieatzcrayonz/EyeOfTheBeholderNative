"""Find where a clue book inset map (sublevel) sits in the game's 32x32 level grid.

python insetmatch.py <grid full png> <level json> x0 y0 x1 y1 cols rows
  x0..y1: the inset's outer border in the _full.png image (pixels)
Classifies each inset cell as hall (light) or wall (grey) and slides that pattern over the
game's open/solid squares; prints the best offsets. Also writes <png>_inset.png with the
cells it read (and their game coordinates for the best offset).
"""
import json, sys
from PIL import Image, ImageDraw

png, lj = sys.argv[1], sys.argv[2]
x0, y0, x1, y1, cols, rows = map(int, sys.argv[3:9])
im = Image.open(png).convert('L')
cw, ch = (x1 - x0) / cols, (y1 - y0) / rows
cells = []
for r in range(rows):
    row = []
    for c in range(cols):
        # sample the middle of the cell, away from labels in the corners
        bx, by = x0 + c * cw, y0 + r * ch
        box = (int(bx + cw * 0.25), int(by + ch * 0.25), int(bx + cw * 0.75), int(by + ch * 0.75))
        px = list(im.crop(box).getdata())
        px.sort()
        row.append(px[len(px) * 3 // 4])             # bright quantile: labels are dark, ignore them
    cells.append(row)
flat = sorted(v for r in cells for v in r)
thr = (flat[len(flat) // 4] + flat[-1]) / 2
hall = [[v > thr for v in r] for r in cells]
d = json.load(open(lj))
solid_kinds = {'wall', 'decoration', 'wall feature', 'lever (up)', 'lever (down)', 'alcove', 'unknown'}
def solid(b):
    return all(d['legend'][str(v)]['kind'] in solid_kinds for v in d['faces'][b])
game = [[not solid(y * 32 + x) for x in range(32)] for y in range(32)]
res = []
for oy in range(-rows + 1, 32):
    for ox in range(-cols + 1, 32):
        score = 0; n = 0
        for r in range(rows):
            for c in range(cols):
                gx, gy = ox + c, oy + r
                g = game[gy][gx] if 0 <= gx < 32 and 0 <= gy < 32 else False
                n += 1; score += (g == hall[r][c]) * (3 if hall[r][c] else 1)
        res.append((score, ox, oy))
res.sort(reverse=True)
best = res[0]
print('inset read as (# = hall):')
for r in hall: print(''.join('#' if h else '.' for h in r))
print('best offsets (score, x, y):', res[:5])
ox, oy = best[1], best[2]
out = Image.open(png).convert('RGB'); dr = ImageDraw.Draw(out)
for r in range(rows):
    for c in range(cols):
        bx, by = x0 + c * cw, y0 + r * ch
        dr.text((bx + 3, by + ch * 0.62), '%d,%d' % (ox + c, oy + r), fill=(0, 0, 230))
out.crop((x0 - 10, y0 - 10, x1 + 10, y1 + 10)).save(png.replace('_full.png', '_inset_%d_%d.png' % (x0, y0)))
