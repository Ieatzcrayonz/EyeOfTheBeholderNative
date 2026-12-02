"""Print a level as text: python -I tools/ascii.py <level> [x0 y0 x1 y1]
. open  # solid  D door  U/V stairs up/down  T trigger square  i item  > exit to another level"""
import json, os, sys
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
lv = int(sys.argv[1])
x0, y0, x1, y1 = map(int, sys.argv[2:6]) if len(sys.argv) >= 6 else (0, 0, 31, 31)
d = json.load(open(os.path.join(root, 'maps', 'level%d.json' % lv)))
S = {'wall', 'decoration', 'wall feature', 'lever (up)', 'lever (down)', 'alcove', 'unknown'}
trig = {(t['x'], t['y']): bool(t['goto']) for t in d['triggers']}
items = {(i['block'] % 32, i['block'] // 32) for i in d['items']}
print('    ' + ''.join('%-2d' % (x % 100) if x % 2 == 0 else '' for x in range(x0, x1 + 1)))
for y in range(y0, y1 + 1):
    row = ''
    for x in range(x0, x1 + 1):
        b = y * 32 + x
        k = [d['legend'][str(v)] for v in d['faces'][b]]
        kinds = [e['kind'] for e in k]
        if all(e in S for e in kinds): c = '#'
        elif 'stairs' in kinds: c = 'U' if any(e.get('dir') == 'up' for e in k) else 'V'
        elif 'door' in kinds: c = 'D'
        elif trig.get((x, y)): c = '>'
        elif (x, y) in items: c = 'i'
        elif (x, y) in trig: c = 'T'
        else: c = '.'
        row += c
    print('%2d  %s' % (y, row))
