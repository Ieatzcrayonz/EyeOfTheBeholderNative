"""Temple Level 2 (game level 6; same MAZ as level 5). Clue book p.27-30. Main map read with
tools/matchmap.py and checked against the shelves and item piles; sublevel 1 = inset shifted
(-1,0) (its gem niches). Temple level 1's sublevel 1 (bottom left) is on this game level too:
its items belong to level 6. Those carry a "T1-" prefix."""
import json, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
PRIEST1 = "A Darkmoon priest stands guard."
GEMS = "When the blue gem (13B), green gem (16) and red gem (17) are all placed in one of these niches, a secret passage opens."
SEED = "Tropelet seed - plant it in the dent in the floor at 14A to grow a teleporter."
PICK = "A different copper lock with no key - a thief must pick it."
N = [
    ("1", 10, 3, "Stairs down to temple level 1, location 12."),
    ("2", 10, 2, "First time here a Darkmoon priest says you aren't allowed on this level. Leave and come back and he attacks; he must die to go on."),
    ("3", 11, 2, "Copper lock in the north wall: copper key opens the door."),
    ("3", 13, 2, "Copper lock in the north wall: copper key opens the door."),
    ("4", 8, 4, "Copper lock in the west wall: copper key opens the door."),
    ("5", 16, 2, "Shelf on the north wall: mage scroll of Invisibility."),
    ("6", 17, 5, "A Darkmoon priest guards this corridor."),
    ("7", 20, 5, "Shelf on the east wall: a spellbook and lock picks."),
    ("8", 17, 8, "Copper lock in the west wall: copper key opens the door."),
    ("8", 17, 10, "Copper lock in the west wall: copper key opens the door."),
    ("9", 19, 7, "Click the bed: a copper key."),
    ("10", 20, 10, "Three Darkmoon priests; one drops a copper key."),
    ("11", 18, 12, "Magic mouth on the south wall: removes the east wall if you have the Mark of Darkmoon (from silver tower level 3, location 41)."),
    ("12", 15, 16, "Smash the statue: a secret button behind it opens a passage beyond."),
    ("13A", 14, 19, "Alcove with a teleporter to sublevel 1, 13B."),
    ("14B", 15, 19, "You arrive here from the grown teleporter at 14A."),
    ("27A", 15, 20, "Teleporter to 27B."), ("27B", 17, 15, "You arrive here from 27A."),
    ("28A", 16, 19, "Teleporter to 28B."), ("28B", 8, 14, "You arrive here from 28A."),
    ("29", 15, 4, PICK), ("29", 14, 15, PICK),
    ("30", 15, 13, "Shelf on the north wall: two bags of magic dust (cures medusa/basilisk stoning)."),
    ("31", 12, 15, PICK.replace('A different', 'South wall: a different')),
    ("32", 13, 17, "Magic dust, the decomposed body of Amber (Khelben's scout) and her letter to Khelben. Raise her: she knows many spells."),
    ("33", 10, 15, "Crimson lock in the south wall: the crimson key from azure tower level 2, location 48."),
    ("34", 9, 17, "An angry Darkmoon priest rushes out when you near the door."),
    ("35", 8, 15, PICK.replace('A different', 'West wall: a different')),
    ("36", 5, 14, "Portal on the west wall. Stone gem: to catacomb level 3, location 17. Stone dagger: to the frost giant prison level, location 6."),
    ("37", 6, 13, "Shelf on the north wall: a copper key and a mage scroll of Improved Identify."),
    ("38", 8, 11, "Copper lock in the east wall: copper key opens the door."),
    ("38", 8, 13, "Copper lock in the east wall: copper key opens the door."),
    ("39", 6, 11, "Two Darkmoon priests guard the hallway."),
    ("40", 3, 11, "Shelf on the west wall: two cleric scrolls of Create Food."),
    ("41A", 6, 9, "You overhear two priests at 41B - they hear you and attack."),
    ("41B", 4, 9, "Two Darkmoon priests talking (see 41A)."),
    ("42", 21, 13, "The azure seal on the east wall: bash it with the crystal hammer +2 (silver tower level 3, location 22)."),
    ("43A", 28, 15, "Shifting walls. Shortcut: put any small item in this north-wall niche - the west wall goes and a secret button appears at 43B. Leave the item there to keep it open."),
    ("43B", 26, 15, "Secret button (see 43A): opens another passage."),
    ("43C", 22, 17, "Four Darkmoon priests on guard."),
    ("43D", 22, 16, "Stairs up to azure tower level 1, location 1."),
    ("44", 10, 19, "Crimson tower seal on the west wall: put in the Eye, Hilt and Tongue of Talon and the wall melts - Talon, a long sword +4, lies behind it. Pieces can't be taken back out, so have all three first."),
    ("45", 6, 19, "Stairs west down to temple level 1, location 15."),
    ("46A", 6, 17, "Pressure plate: a fireball shoots east from the skull in the west wall at 46B. Resets when you go up the stairs."),
    ("46B", 4, 17, "Skull in the west wall (see 46A)."),
    ("47", 4, 16, "Pit that opens and closes every couple of seconds - drops you to temple level 1, location 16."),
    ("48", 3, 16, "Stairs west up to crimson tower level 1, location 1."),
    ("49A", 6, 21, "Pressure plate: weigh down 49A and 49B and the walls at 49B and 50 vanish."),
    ("49B", 5, 21, "Pressure plate (see 49A)."),
    ("50", 3, 22, "Four Darkmoon priests guard the stairs west and never leave their post. Stairs up to crimson tower level 1, location 5."),
    # sublevel 1
    ("13B", 22, 25, "From 13A. West-wall niche with a blue gem. " + GEMS),
    ("14A", 23, 25, "Dent in the floor: plant a tropelet seed here (not standing on it) and a teleporter grows - to 14B."),
    ("15", 23, 24, "North-wall niche with a copper key. " + GEMS),
    ("16", 24, 25, "East-wall niche with a green gem. " + GEMS + " The room it opens is a TRAP: the way shuts behind you."),
    ("17", 23, 26, "South-wall niche with a red gem. " + GEMS),
    ("18", 19, 29, "Niches in the north and east walls, two iron rations each."),
    ("19", 19, 30, "Niches east and south, two iron rations each. A two-handed sword and a tropelet seed on the floor."),
    ("20", 19, 20, "Invisible plate: poison darts from the south wall, and three Darkmoon priests attack."),
    ("21", 18, 21, SEED + " Plaque on the west wall: you shouldn't be here."),
    ("22", 28, 20, "The trap room: plate mail +3, two-handed sword +2, cleric scroll of Raise Dead, a ring, a tropelet seed, a note... and no way out. Load your save!"),
    ("23", 27, 20, "Plaque on the north wall: so much to take, nowhere to take it."),
    ("24", 28, 30, "Plaque on the east wall: \"Emergency supplies\"."),
    ("25", 27, 29, "North-wall niche: two potions of extra healing, a potion of healing, a potion of vitality."),
    ("26", 28, 29, "North-wall niche: wand of magic missiles (5 charges), mage scroll of Lightning Bolt, a tropelet seed."),
    # temple level 1, sublevel 1
    ("T1-15", 4, 29, "Temple 1 sublevel: stairs up to temple level 2, location 45."),
    ("T1-16", 4, 26, "Temple 1 sublevel: you land here from the pit at 47."),
    ("T1-17", 4, 24, PRIEST1), ("T1-17", 2, 26, PRIEST1), ("T1-17", 6, 26, PRIEST1),
    ("T1-18", 4, 27, "A Darkmoon priest guards a mage scroll of True Seeing on the floor."),
]
json.dump({"level": 6, "name": "Temple Level 2", "summary": "Finely carved, glossy stone. Darkmoon priests anywhere. Many copper locks. T1- notes: temple level 1's sublevel.",
           "source": "Location numbers from the SSI clue book maps (p.27, p.15); notes summarised in our own words. Coordinates matched to the game data.",
           "notes": [{"n": n, "x": x, "y": y, "text": t} for n, x, y, t in N]},
          open(os.path.join(root, 'notes', 'level6.json'), 'w', encoding='utf-8'), indent=1)
print('level 6', len(N), 'notes')
