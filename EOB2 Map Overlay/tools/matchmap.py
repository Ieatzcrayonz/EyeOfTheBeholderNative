"""Find where a clue book map sits in the game: which level and which x,y offset.

python -I tools/matchmap.py <page 1-based> <half 0|1> <out prefix> [x0 y0 x1 y1] [levels]
  x0..y1: optional crop of the half page (pixels at 200 dpi) holding just the map
  levels: optional comma list of game levels to try (default all 16)

Reads the map's hall cells (white squares on the parchment), finds the grid pitch and
phase, then slides the hall pattern over each game level's open squares. Prints the best
matches and writes <prefix>.png: the map with the game's x,y written in every cell for
the best match, plus <prefix>_q0..3.png zoomed quarters for reading the labels.
"""
import json, os, sys
import numpy as np
import pymupdf
from PIL import Image, ImageDraw, ImageFont

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.join(here, '..')
page, half, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
crop = list(map(int, sys.argv[4:8])) if len(sys.argv) >= 8 else None
levels = list(map(int, sys.argv[8].split(','))) if len(sys.argv) >= 9 else list(range(1, 17))

d = pymupdf.open(os.path.join(root, 'Eye of the Beholder II - Cluebook-ENG.pdf'))
p = d[page - 1]; r = p.rect
pm = p.get_pixmap(dpi=200, clip=pymupdf.Rect(r.width * half / 2, 0, r.width * (half + 1) / 2, r.height))
im = Image.frombytes('RGB', (pm.width, pm.height), pm.samples)
ox0 = oy0 = 0
if not crop or crop == [0, 0, 0, 0]:
    # find the parchment: 8x8 blocks with the dotted texture (mid-light, some spread)
    g = np.asarray(im.convert('L')).astype(float)
    B = 8; hb, wb = g.shape[0] // B, g.shape[1] // B
    blk = g[:hb * B, :wb * B].reshape(hb, B, wb, B)
    mean, std = blk.mean(axis=(1, 3)), blk.std(axis=(1, 3))
    par = (mean > 195) & (mean < 235) & (std > 6) & (std < 30)
    rs = np.where(par.mean(axis=1) > 0.25)[0]; cs = np.where(par.mean(axis=0) > 0.25)[0]
    # the biggest run of parchment rows (maps can share a page with text)
    runs, start = [], rs[0]
    for a_, b_ in zip(rs, rs[1:]):
        if b_ - a_ > 3: runs.append((start, a_)); start = b_
    runs.append((start, rs[-1]))
    which = int(os.environ.get('MAPRUN', '-1'))
    runs.sort(key=lambda t: t[1] - t[0], reverse=True)
    if which >= 0: runs.sort(key=lambda t: t[0]); y0r, y1r = runs[which]
    else: y0r, y1r = runs[0]
    sub = par[y0r:y1r + 1]
    cs = np.where(sub.mean(axis=0) > 0.25)[0]
    crop = [int(cs[0] * B + 30), int(y0r * B + 30), int((cs[-1] + 1) * B - 30), int((y1r + 1) * B - 30)]
    print('auto crop', crop, 'runs', [(int(a_) * B, int(b_) * B) for a_, b_ in runs])
im = im.crop(crop); ox0, oy0 = crop[0], crop[1]
a = np.asarray(im).astype(int)
white = (a.min(axis=2) > 243) & (a.max(axis=2) - a.min(axis=2) < 12)
brown = (a[:, :, 0] > 110) & (a[:, :, 0] < 200) & (a[:, :, 1] < 120) & (a[:, :, 2] < 110)

# pitch from the brown line profile (strong periodic peaks at cell borders)
def best_pitch(profile):
    pr = profile - profile.mean()
    best = None
    for pt in np.arange(22.0, 40.0, 0.05):
        for ph in np.arange(0, pt, 0.5):
            idx = np.round(np.arange(ph, len(pr) - 1, pt)).astype(int)
            s = pr[idx].sum() / len(idx) * np.sqrt(len(idx))
            if best is None or s > best[0]:
                best = (s, pt, ph)
    return best
colp = brown.sum(axis=0).astype(float); rowp = brown.sum(axis=1).astype(float)
_, px_, phx = best_pitch(colp)
_, py_, phy = best_pitch(rowp)
pitch = (px_ + py_) / 2
print('pitch x %.2f y %.2f phase %.1f %.1f' % (px_, py_, phx, phy))
H, W = white.shape
nc, nr = int((W - phx) // px_), int((H - phy) // py_)
frac = np.zeros((nr, nc))
for j in range(nr):
    for i in range(nc):
        x0 = int(phx + i * px_ + px_ * 0.2); x1 = int(phx + (i + 1) * px_ - px_ * 0.2)
        y0 = int(phy + j * py_ + py_ * 0.2); y1 = int(phy + (j + 1) * py_ - py_ * 0.2)
        # hall cells are plain white (labels are dark, so look at the bright 80th percentile);
        # the dotted parchment's lightest pixels stay well below that
        mn = a[y0:y1, x0:x1].min(axis=2)
        frac[j, i] = np.percentile(mn, 80) if mn.size else 0
hall = frac > float(os.environ.get("HALL_T", "238"))
# trim empty border
rows = np.where(hall.any(axis=1))[0]; cols = np.where(hall.any(axis=0))[0]
r0, r1, c0, c1 = rows[0], rows[-1] + 1, cols[0], cols[-1] + 1
hall = hall[r0:r1, c0:c1]
print('map cells %d x %d' % (hall.shape[1], hall.shape[0]))
for row in hall: print(''.join('#' if h else '.' for h in row))

S = {'wall', 'decoration', 'wall feature', 'lever (up)', 'lever (down)', 'alcove', 'unknown'}
res = []
hr, hc = hall.shape
for lv in levels:
    dj = json.load(open(os.path.join(root, 'maps', 'level%d.json' % lv)))
    g = np.zeros((32 + 2 * hr, 32 + 2 * hc), bool)
    for b in range(1024):
        if not all(dj['legend'][str(v)]['kind'] in S for v in dj['faces'][b]):
            g[hr + b // 32, hc + b % 32] = True
    for oy in range(0, 32 + hr):
        for ox in range(0, 32 + hc):
            win = g[oy:oy + hr, ox:ox + hc]
            tp = (win & hall).sum(); fp = (~win & hall).sum(); fn = (win & ~hall).sum()
            res.append((tp - 2 * fp - 0.5 * fn, tp, fp, lv, ox - hc, oy - hr))
res.sort(reverse=True)
print('best (score, hits, misses, level, x off, y off):')
for x in res[:6]: print('  %.1f %d %d L%d (%d,%d)' % x)
best = res[0]
lv, bx, by = best[3], best[4], best[5]
if os.environ.get('FORCE'):                  # FORCE=level,x,y: draw this alignment instead
    lv, bx, by = map(int, os.environ['FORCE'].split(','))
    hall[:] = True                           # label every cell (hall detection may be poor)
# game coordinate of map cell (c, r) in the trimmed grid: (bx + c, by + r)
out_im = im.copy(); dr = ImageDraw.Draw(out_im)
try:
    f = ImageFont.truetype(r'C:\Windows\Fonts\arial.ttf', int(py_ * 0.3))
except OSError:
    f = ImageFont.load_default()
for j in range(hr):
    for i in range(hc):
        gx, gy = bx + i, by + j
        if 0 <= gx < 32 and 0 <= gy < 32 and hall[j, i]:
            X = phx + (c0 + i) * px_; Y = phy + (r0 + j) * py_
            dr.text((X + 2, Y + py_ * 0.62), '%d,%d' % (gx, gy), fill=(0, 0, 230), font=f)
out_im.save(out + '.png')
X0 = int(phx + c0 * px_); Y0 = int(phy + r0 * py_); X1 = int(phx + c1 * px_); Y1 = int(phy + r1 * py_)
mx, my = (X0 + X1) // 2, (Y0 + Y1) // 2
for q, box in enumerate([(X0, Y0, mx + 20, my + 20), (mx - 20, Y0, X1, my + 20), (X0, my - 20, mx + 20, Y1), (mx - 20, my - 20, X1, Y1)]):
    c = out_im.crop(box)
    c = c.resize((c.width * 3 // 2, c.height * 3 // 2))
    c.save('%s_q%d.png' % (out, q))
json.dump({'page': page, 'half': half, 'crop': crop, 'level': lv, 'off': [bx, by], 'pitch': [px_, py_],
           'phase': [phx, phy], 'c0r0': [int(c0), int(r0)]}, open(out + '.json', 'w'))
