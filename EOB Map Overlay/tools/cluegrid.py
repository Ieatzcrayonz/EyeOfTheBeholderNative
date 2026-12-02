"""Clue book map scan -> images with the game's 32x32 grid coordinates drawn on.

python cluegrid.py <pdf> <page 1-based> <half 0|1> <out prefix>
Writes <prefix>_full.png and four quadrant crops <prefix>_q{0..3}.png (16x16 squares each,
with x/y numbers on every square), and prints the detected grid box.
"""
import sys
import pymupdf
from PIL import Image, ImageDraw, ImageFont

pdf, page, half, out = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
d = pymupdf.open(pdf)
p = d[page - 1]; r = p.rect
pm = p.get_pixmap(dpi=260, clip=pymupdf.Rect(r.width * half / 2, 0, r.width * (half + 1) / 2, r.height))
im = Image.frombytes('RGB', (pm.width, pm.height), pm.samples)
g = im.convert('L')
W, H = g.size
px = g.load()
# the grid's outer border: the longest dark vertical/horizontal runs
def col_dark(x):
    return sum(1 for y in range(0, H, 2) if px[x, y] < 90)
def row_dark(y):
    return sum(1 for x in range(0, W, 2) if px[x, y] < 90)
cols = [col_dark(x) for x in range(W)]
rows = [row_dark(y) for y in range(H)]
cm, rm = max(cols), max(rows)
xs = [x for x in range(W) if cols[x] > cm * 0.75]
ys = [y for y in range(H) if rows[y] > rm * 0.75]
x0, x1 = xs[0], xs[-1]
# rows: other long dark lines (the page's brick header) exist, so take the pair of dark rows
# whose distance best matches the (square) grid's width
cand = [y for y in range(H) if rows[y] > (x1 - x0) / 2 * 0.6]
y1 = ys[-1]                                   # bottom border: the last long dark row
y0 = min(cand, key=lambda y: abs((y1 - y) - (x1 - x0)))
print('grid box', x0, y0, x1, y1, 'cell', (x1 - x0) / 32, (y1 - y0) / 32)
cw, ch = (x1 - x0) / 32, (y1 - y0) / 32
dr = ImageDraw.Draw(im)
try:
    f = ImageFont.truetype(r'C:\Windows\Fonts\arial.ttf', int(ch * 0.28))
except OSError:
    f = ImageFont.load_default()
for gy in range(32):
    for gx in range(32):
        dr.text((x0 + gx * cw + 2, y0 + gy * ch + ch * 0.66), '%d,%d' % (gx, gy), fill=(230, 0, 0), font=f)
im.save(out + '_full.png')
for q in range(4):
    qx, qy = q % 2, q // 2
    box = (int(x0 + qx * 16 * cw) - 4, int(y0 + qy * 16 * ch) - 4, int(x0 + (qx + 1) * 16 * cw) + 4, int(y0 + (qy + 1) * 16 * ch) + 4)
    im.crop(box).save('%s_q%d.png' % (out, q))
