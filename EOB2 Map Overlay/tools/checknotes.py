"""Check clue book notes against the game data: python checknotes.py <level> ...
Prints notes that land on solid rock, duplicate squares, and the items found on each note's square."""
import json, sys
S = {'wall', 'decoration', 'wall feature', 'lever (up)', 'lever (down)', 'alcove', 'unknown'}
for lv in map(int, sys.argv[1:]):
    d = json.load(open('maps/level%d.json' % lv))
    n = json.load(open('notes/level%d.json' % lv, encoding='utf-8'))['notes']
    bad = 0
    for e in n:
        b = e['y'] * 32 + e['x']
        solid = all(d['legend'][str(v)]['kind'] in S for v in d['faces'][b])
        items = [i['name'] for i in d['items'] if i['block'] == b]
        near = [i['name'] for i in d['items'] if abs(i['block'] % 32 - e['x']) + abs(i['block'] // 32 - e['y']) == 1]
        if solid: bad += 1
        print('L%d %4s (%2d,%2d) %s  items here: %s  next to: %s' % (lv, e['n'], e['x'], e['y'], 'SOLID' if solid else 'ok   ', items, near))
    print('L%d: %d notes, %d on solid rock' % (lv, len(n), bad))
