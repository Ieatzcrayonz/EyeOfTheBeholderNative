"""Frost Giant Prison Level (game level 14; same MAZ as azure tower level 3). Clue book p.58-59.
Positions read with tools/matchmap.py and checked against the pits (game triggers to level 11),
the portal (6) and the cone of cold scroll (2). The azure 3 stairs/pit notes 44-53 are added
too: that part of the shared map is used as this level as well."""
import json, os, sys
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from notes_l12 import SHARED
GIANT = "A frost giant - attacks on sight and can hurt several of you at once. Save often."
PIT7, PIT8, PIT9 = "Cycling pit (see 7A). Falls to azure tower level 2, location 79.", "Cycling pit (see 8A). Falls to azure tower level 2, 30A/30B/30D.", "Cycling pit (see 9A). Falls to azure tower level 2, location 80."
N = [
    ("1", 25, 15, "You land here when Dran opens the pit at azure tower level 4, location 42A. SAVE OFTEN on this level."),
    ("2", 26, 15, "A mage scroll of Cone of Cold."),
] + [("3", x, y, GIANT) for x, y in [(13, 1), (16, 1), (20, 1), (23, 1), (28, 1), (30, 1), (15, 3), (18, 3), (28, 3), (30, 3), (31, 4),
                                       (16, 5), (18, 5), (28, 5), (14, 7), (18, 7), (22, 7), (23, 7), (30, 7), (15, 8), (17, 9), (18, 9),
                                       (22, 9), (24, 9), (26, 11), (26, 14)]] + [
    ("4", 21, 1, "The east wall is a one-way illusion: you can walk through going east, not back."),
    ("5", 15, 10, "The Frost Giant King tells how Dran captured his people, then crumbles to dust. The Tongue of Talon lies where it fell."),
    ("6", 14, 14, "Portal: stone dagger - to temple level 2, location 36; stone gem - to catacomb level 3, location 17."),
    ("7A", 26, 5, "Cycling pits 7A-7F. When 7A closes step on; 7B closes soon after - step on. Detour: when 7C closes step onto it and south off the pits; kill the giants to the south. Facing north, wait for 7A-7D to open; after 7A-7C close wait for 7B to open and close again, step to 7B, then onto 7D, 7E, 7F as each closes. Falls to azure tower level 2, location 79."),
    ("7B", 25, 5, PIT7), ("7C", 25, 6, PIT7), ("7D", 24, 5, PIT7), ("7E", 23, 5, PIT7), ("7F", 22, 5, PIT7),
    ("8A", 21, 4, "Cycling pits 8A-8C. When 8A closes step on; when 8B closes go north onto it and on - kill the giant north of 8B. When 8B closes again step on and face west; 8C stays shut a while: open the west door (a giant comes), back off east then north to 4 to fight. Then cross 8B and go through the west door before 8C opens."),
    ("8B", 21, 3, PIT8), ("8C", 20, 3, PIT8),
    ("9A", 26, 3, "Cycling pits 9A-9C. Going west: when 9A closes dash to 9B and into the corridor north of it. Going south: when 9A opens go south then west (or wait for 9C and go south then east). Going east: just follow the closing pits 9C-9A. Falls to azure tower level 2, location 80."),
    ("9B", 25, 3, PIT9), ("9C", 24, 3, PIT9),
] + SHARED
json.dump({"level": 14, "name": "Frost Giant Prison Level", "summary": "Aqua-coloured glossy stone. Frost giants imprisoned by Dran. Cycling pit corridors. Save often.",
           "source": "Location numbers from the SSI clue book maps (p.58, p.51); notes summarised in our own words. Coordinates matched to the game data.",
           "notes": [{"n": n, "x": x, "y": y, "text": t} for n, x, y, t in N]},
          open(os.path.join(root, 'notes', 'level14.json'), 'w', encoding='utf-8'), indent=1)
print('level 14', len(N), 'notes')
