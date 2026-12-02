"""python ppm2png.py in.ppm out.png [scale] -- minimal converter, no PIL needed"""
import sys, zlib, struct
d = open(sys.argv[1], 'rb').read()
parts = d.split(b'\n', 3)
w, h = map(int, parts[1].split()); px = parts[3]
s = int(sys.argv[3]) if len(sys.argv) > 3 else 2
rows = []
for y in range(h):
    row = px[y * w * 3:(y + 1) * w * 3]
    big = b''.join(row[x * 3:x * 3 + 3] * s for x in range(w))
    rows += [b'\0' + big] * s
def chunk(t, b): return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b) & 0xffffffff)
png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w * s, h * s, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(b''.join(rows))) + chunk(b'IEND', b'')
open(sys.argv[2], 'wb').write(png)
