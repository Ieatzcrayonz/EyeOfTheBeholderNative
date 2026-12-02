"""Crimson Tower Level 2 (game level 16). Clue book p.63-64. Positions read with
tools/matchmap.py, checked against the amulet niches (7A/7B), the stairs 9 -> 10 (game trigger)
and the crystal ball plate (5)."""
import json, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SAL = "A salamander - attacks when the illusionary walls 2A-2D vanish."
ILL2 = "Illusionary wall (see 1): pass through one and they all vanish - salamanders attack from 3."
FLAY = "Two mind flayers released by the plate at 4A (more of them if you rested on this level)."
N = [
    ("1", 16, 8, "You arrive here and the hole closes - no turning back. Rest BEFORE coming up: resting on this level brings more mind flayers at 4B. Salamanders and mind flayers here; Dran too."),
    ("2A", 16, 6, ILL2), ("2B", 14, 8, ILL2), ("2C", 18, 8, ILL2), ("2D", 16, 10, ILL2),
    ("3", 16, 4, SAL), ("3", 12, 8, SAL), ("3", 20, 8, SAL), ("3", 16, 12, SAL),
    ("4A", 8, 8, "Invisible pressure plate: the door shuts and two mind flayers come out at each 4B."),
    ("4B", 7, 5, FLAY), ("4B", 9, 5, FLAY), ("4B", 5, 7, FLAY), ("4B", 5, 9, FLAY), ("4B", 7, 11, FLAY), ("4B", 9, 11, FLAY),
    ("5", 5, 8, "A big crystal ball fixed in the floor shows visions of your past and future."),
    ("6A", 16, 3, "Invisible pressure plate: the door opens and salamanders from 6B come out."),
    ("6B", 15, 1, "Salamanders (6A)."), ("6B", 16, 1, "Salamanders (6A)."), ("6B", 17, 1, "Salamanders (6A)."),
    ("7A", 21, 7, "Triangular niche in the east wall with the Amulet of Life (one raise: hold it and use it like a weapon). Dispel Magic on both niches opens the east door."),
    ("7B", 21, 9, "Triangular niche in the east wall with the Amulet of Death (kills whoever uses it - don't). Dispel Magic on both niches opens the east door."),
    ("8", 23, 9, "One of Dran's servants, dying: Dran is in a foul mood. He vanishes in black smoke, leaving the stone cross portal key."),
    ("9", 24, 8, "Stairs east up to location 10."),
    ("10", 27, 8, "The door behind you shuts - no going back."),
    ("11", 28, 2, "Dran Draggore at his altar - the final battle. Rest, cast your protective spells and SAVE. Ready the starfire scepter (renew its fire protection when it runs out). He has a surprise when you first beat him. Wear him down rather than trade blows."),
]
json.dump({"level": 16, "name": "Crimson Tower Level 2", "summary": "Brass walls, carpets. Salamanders, mind flayers - and Dran Draggore. Rest before you come up.",
           "source": "Location numbers from the SSI clue book map (p.64); notes summarised in our own words. Coordinates matched to the game data.",
           "notes": [{"n": n, "x": x, "y": y, "text": t} for n, x, y, t in N]},
          open(os.path.join(root, 'notes', 'level16.json'), 'w', encoding='utf-8'), indent=1)
print('level 16', len(N), 'notes')
