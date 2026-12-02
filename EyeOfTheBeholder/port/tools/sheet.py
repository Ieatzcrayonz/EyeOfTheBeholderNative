"""python sheet.py out.png cols file1.ppm file2.ppm ... -- contact sheet with frame labels"""
import sys
from PIL import Image, ImageDraw
out, cols = sys.argv[1], int(sys.argv[2])
ims = [(f, Image.open(f).convert('RGB')) for f in sys.argv[3:]]
w, h = ims[0][1].size
rows = (len(ims) + cols - 1) // cols
sh = Image.new('RGB', (cols * w, rows * (h + 14)), (40, 40, 40))
d = ImageDraw.Draw(sh)
for i, (f, im) in enumerate(ims):
    x, y = (i % cols) * w, (i // cols) * (h + 14)
    sh.paste(im, (x, y + 14)); d.text((x + 2, y + 1), __import__('os').path.basename(f), fill=(255, 255, 0))
sh.save(out)
