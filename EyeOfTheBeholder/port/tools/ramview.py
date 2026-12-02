"""python ramview.py ram.bin out.png [start] [len] [bytes_per_row] -- 1bpp view of memory, split into columns"""
import sys
from PIL import Image
d = open(sys.argv[1], 'rb').read()
st = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0
ln = int(sys.argv[4], 0) if len(sys.argv) > 4 else 0x80000
bpr = int(sys.argv[5], 0) if len(sys.argv) > 5 else 40
rows = ln // bpr
colh = 1024
cols = (rows + colh - 1) // colh
im = Image.new('L', (cols * (bpr * 8 + 4), colh), 40)
px = im.load()
for r in range(rows):
    c, y = divmod(r, colh)
    for b in range(bpr):
        v = d[st + r * bpr + b]
        for k in range(8):
            px[c * (bpr * 8 + 4) + b * 8 + k, y] = 255 if v & (0x80 >> k) else 0
im.save(sys.argv[2])
print(cols, 'columns of', colh, 'rows; row r col c = addr', hex(st), '+ (c*%d + r)*%d' % (colh, bpr))
