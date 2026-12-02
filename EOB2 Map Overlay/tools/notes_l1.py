"""Catacomb Level 1 (game level 1), with the Forest's sublevel 1. Clue book p.17-19.
Main map read with tools/matchmap.py; the sublevel insets placed by their stairs and items:
sublevel 1 = inset shifted (-2,-2), sublevel 2 = the area at x 3-10, y 25-29, sublevel 3 =
x 23-27, y 0-1, forest sublevel 1 = row 15, x 22-30."""
import json, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
ROCK1, ROCK2 = "A rock.", "Two rocks."
NICHE = "Wall niche (two of them hold iron rations). A Darkmoon guard attacks when the door opens."
BARREL = "Frail iron-bound barrel: hack it apart, sometimes rations inside."
SPIDER = "A giant spider appears here when you step on 16B."
N = [
    ("1", 10, 12, "Stairs up to temple level 1, location 13."),
    ("2", 6, 13, ROCK1), ("2", 11, 15, ROCK1), ("2", 22, 6, ROCK1), ("2", 22, 9, ROCK1), ("2", 21, 11, ROCK1),
    ("3", 9, 15, ROCK2), ("3", 14, 13, ROCK2),
    ("4", 6, 10, "Pressure plate: any weight opens the north door, once - it stays open."),
    ("5", 4, 7, "Two Darkmoon guards; one drops a grey key."),
    ("6", 4, 5, "Lever: opens the north door."),
    ("7", 4, 2, NICHE), ("7", 4, 3, NICHE), ("7", 5, 3, NICHE),
    ("8", 5, 2, BARREL), ("8", 15, 1, BARREL), ("8", 14, 2, BARREL), ("8", 15, 2, BARREL),
    ("8A", 16, 2, "This barrel holds 3 pouches of magic dust - cures being turned to stone by a medusa or basilisk."),
    ("9", 11, 8, "Pressure plate opens the east door - keep weight on it to hold it open."),
    ("10", 14, 9, "Niche with a grey key."),
    ("11", 15, 9, "Keyhole: grey key opens the south door."),
    ("12", 14, 11, "Insal the halfling thief is locked up here and asks to join. If he does, he steals some items and runs off the first time you rest."),
    ("13", 15, 3, "A Darkmoon guard patrols here."),
    ("14", 15, 5, "Secret button in the east wall: stairs down to sublevel 1, location 15."),
    ("18", 11, 14, "Keyhole: grey key opens the north door."),
    ("19", 13, 13, "Two temple guards."),
    ("20A", 14, 16, "Lever: closes the pit at 20B."),
    ("20B", 14, 17, "Pit down to catacomb level 2 sublevel 1, location 50A."),
    ("20C", 15, 17, "Stepping here opens the pit at 20B and the east door - four temple guards wait behind it (two drop grey keys)."),
    ("20D", 18, 17, "Lever: closes the pit at 20B."),
    ("21", 18, 18, "Secret button on the east wall opens a passage east."),
    ("22", 17, 14, "Stairs down to catacomb level 2 sublevel 1, location 49."),
    ("23", 11, 17, "Keyhole: grey key opens the south door."),
    ("24", 6, 17, "South keyhole: grey key opens the south door. The north keyhole has no key - pick it with a thief, or step on 28."),
    ("25", 6, 20, "Four temple guards."), ("25", 10, 20, "Four temple guards."),
    ("26", 10, 22, "Water basin in the south wall holds a dagger +1."),
    ("27", 5, 22, "Horn \"North Wind\" (one of the four for the Seal of the Four Winds) and a scroll of orders for the temple guards."),
    ("28", 4, 17, "Stepping here opens the north door at 24."),
    ("29", 6, 15, "Two temple guards; one drops a grey key."),
    ("30", 3, 14, "Stairs down to sublevel 2, location 31."),
    # sublevel 1
    ("15", 20, 5, "Stairs back up to location 14."),
    ("16A", 28, 5, SPIDER), ("16A", 28, 9, SPIDER),
    ("16B", 29, 7, "Stepping here brings giant spiders to both 16A."),
    ("17", 23, 11, "Elf remains crumble to dust when touched. Underneath: cleric scroll of Neutralize Poison, mage scroll of Magic Missile, copper key, and a partial map of this level."),
    ("35", 20, 1, "Stairs down to sublevel 3, location 34."),
    ("36", 18, 1, "Cursed mace -2 \"Thumper\", long sword -3 and dagger -2 \"Yargon\" - only Remove Curse lets you drop them."),
    ("37A", 21, 3, "A large spider appears here when the secret passage at 37B is entered."),
    ("37A", 22, 7, "A large spider appears here (see 37B)."), ("37A", 24, 7, "A large spider appears here (see 37B)."),
    ("37B", 27, 3, "A darkmoon key in the south-wall lock opens a secret passage."),
    # sublevel 2
    ("31", 3, 28, "Stairs up to location 30. Secret button in the east wall: a niche with a sling and a cleric scroll of Raise Dead."),
    ("32", 10, 26, "Stairs down to catacomb level 2, location 1."),
    # sublevel 3
    ("34", 24, 1, "Stairs up to sublevel 1, location 35."),
    ("33", 26, 1, "Stairs down to catacomb level 2 sublevel 2, location 47."),
    # the forest's sublevel 1
    ("F5", 29, 15, "Forest sublevel: stairs back up to the forest, location 4."),
    ("F6", 23, 15, "Forest sublevel: leather armour +2 with some rotten food."),
    ("F7", 22, 15, "Forest sublevel: mage scroll of Blur."),
]
json.dump({"level": 1, "name": "Catacomb Level 1", "summary": "Large fitted stones, dead moss. Temple Darkmoon guards.",
           "source": "Location numbers from the SSI clue book map (p.17); notes summarised in our own words. Coordinates matched to the game data. F5-F7: the forest's sublevel 1 (p.14).",
           "notes": [{"n": n, "x": x, "y": y, "text": t} for n, x, y, t in N]},
          open(os.path.join(root, 'notes', 'level1.json'), 'w', encoding='utf-8'), indent=1)
print('level 1', len(N), 'notes')
