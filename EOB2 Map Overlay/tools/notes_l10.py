"""Azure Tower Level 1 (game level 10). Clue book p.42-43. Positions read with tools/matchmap.py
and checked against the triggers and items; the small top room is drawn shifted (+1,+1)."""
import json, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
def land(loc): return "You land here falling through the pit at azure tower level 2, location %s." % loc
N = [
    ("1", 22, 14, "Stairs south down to temple level 2, location 43D. No monsters on this level."),
    ("2", 21, 24, land("6F")), ("3", 21, 23, land("6E")), ("4", 21, 22, land("6D")),
    ("5", 22, 20, land("6C")), ("6", 22, 19, land("6B")), ("7", 22, 18, land("6A")),
    ("8", 15, 23, "The east wall is an illusion."),
    ("9A", 17, 24, "Teleporter to 9B."), ("9B", 1, 24, "You arrive here from 9A."),
    ("10", 3, 27, "Mage scroll of Hold Monster and a polished chrome shield +2 (+2 saves against basilisk/medusa paralysis) - one of six shields needed to get into azure tower level 4."),
    ("11A", 5, 30, "Teleporter to 11B."), ("11B", 12, 22, "You arrive here from 11A."),
    ("12", 14, 2, land("34")), ("13", 14, 3, land("35")), ("14", 14, 4, land("36")),
    ("15", 14, 5, land("37")), ("16", 14, 6, land("38")), ("17", 14, 7, land("39A")),
    ("18A", 13, 2, "Pressure plate: a button appears in the south wall at 18B - only while the plate is weighed down, so leave an item on it. Then you have about 5 seconds to press the button, which makes a teleporter at 18C (to 23B)."),
    ("18B", 15, 7, "The button appears here (see 18A)."),
    ("18C", 15, 2, "Teleporter to 23B, once made (see 18A)."),
    ("19", 1, 13, land("35B")),
    ("20", 3, 13, "Plaque on the east wall: you will pay for your freedom."),
    ("21", 2, 17, "Plaque on the west wall: one item."),
    ("22", 2, 18, "Button in the west wall opens the east door once an item is in the south-wall niche."),
    ("23A", 5, 19, "Teleporter to 23B."), ("23B", 12, 25, "You arrive here from 23A or 18C."),
    ("24", 19, 30, "Stairs west up to azure tower level 2, location 1."),
]
json.dump({"level": 10, "name": "Azure Tower Level 1", "summary": "Aqua-coloured glossy stone. A receiving level: no monsters; pits from level 2 land here.",
           "source": "Location numbers from the SSI clue book map (p.43); notes summarised in our own words. Coordinates matched to the game data.",
           "notes": [{"n": n, "x": x, "y": y, "text": t} for n, x, y, t in N]},
          open(os.path.join(root, 'notes', 'level10.json'), 'w', encoding='utf-8'), indent=1)
print('level 10', len(N), 'notes')
