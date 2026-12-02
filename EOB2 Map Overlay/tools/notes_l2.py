"""Catacomb Level 2 (game level 2). Clue book p.20-22. Main map read with tools/matchmap.py and
checked against the item piles; sublevel 1 = inset shifted (+17,-10), sublevel 2 = (+21,-25)."""
import json, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SKEL4 = "Four skeletal warriors - they attack when you come in."
UP = "Button on the north wall raises/lowers the cell door to the south."
DOWN = "Button on the south wall raises/lowers the cell door to the north."
BLOOD = "Blood on the floor. What happened to Wently?"
N = [
    ("1", 10, 12, "Stairs up to catacomb level 1 sublevel 2, location 32."),
    ("2", 6, 13, "Keyhole in the north wall: grey key opens the west door."),
    ("3A", 3, 11, "Lever in the west wall sets off a fireball from 3C - step back after pulling it. When the fireball hits the wall a skull key appears in the niche at 3B."),
    ("3B", 3, 10, "Niche: the skull key appears here (see 3A)."),
    ("3C", 3, 8, "Fireball trap (see 3A)."),
    ("4", 3, 9, "Skull lock: skull key opens the north door."),
    ("5", 2, 4, "Walking in here opens the north door and four skeletal warriors from 6 charge."),
    ("6", 2, 2, "Four skeletal warriors lie in wait (see 5)."),
    ("7", 9, 7, "Walking in here opens the east door: three skeletal warriors and a Darkmoon priest attack."),
    ("8", 11, 7, "Three skeletal warriors and a Darkmoon priest; the priest drops a skull key."),
    ("9", 8, 7, "Skull lock in the west wall: skull key opens the north door."),
    ("10", 8, 5, "Three skeletal warriors and a Darkmoon priest on guard."),
    ("11", 9, 4, "Robe +1, dagger +2 and a skull key."),
    ("12", 8, 4, "Jammed door - force it open."),
    ("13", 5, 1, SKEL4), ("13", 11, 2, SKEL4), ("13", 10, 3, SKEL4), ("13", 11, 3, SKEL4),
    ("14", 12, 3, "Two skeletal warriors and two Darkmoon priests - they attack when you come in."),
    ("14A", 5, 2, "Two skeletal warriors and two Darkmoon priests. Scroll of Neutralize Poison on the floor."),
    ("15", 8, 1, "A pile: axe +2 \"The Bait\", short sword +2 \"Sting\", boots, helmet, two iron rations, two cleric scrolls of Cure Serious Wounds."),
    ("16", 13, 3, "Niche: a darkmoon key and a cleric scroll of Neutralize Poison."),
    ("17", 7, 15, "Secret button on the wall opens a passage west."),
    ("18", 2, 17, "Potion of vitality and a potion of cure poison."),
    ("19", 4, 18, "The south wall is an illusion."),
    ("20", 6, 20, UP), ("21", 7, 23, "A femur."), ("22", 7, 20, DOWN), ("23", 6, 18, "A skull."),
    ("24", 8, 20, UP), ("25", 9, 20, DOWN), ("26", 10, 20, UP),
    ("27", 9, 23, "Shorn Diergar, a dwarven cleric, is locked up here - he may ask to join."),
    ("28", 11, 20, DOWN),
    ("29", 12, 18, "The decomposed body of San-Raal, a drow mage. Raise him: a worthy companion."),
    ("30", 12, 20, UP),
    ("31", 14, 19, "Two Darkmoon priests guard the passage."),
    ("32", 16, 21, "Skull lock: skull key opens the south door."),
    ("33", 13, 25, "Two Darkmoon priests; they drop a holy symbol and a darkmoon key."),
    ("34", 12, 25, "Shield +1, plate mail +2, long sword +1, helm +1, iron ration, a mage spellbook and a skull key."),
    ("35", 14, 26, "Calandra, a female warrior, is chained to the wall. Free her and she asks to join."),
    ("36", 23, 24, "Two Darkmoon priests guard this room."),
    ("37", 22, 21, "Secret button on the north wall opens a passage beyond."),
    ("38", 23, 17, "The north wall is an illusion."),
    ("39", 23, 10, "Darkmoon lock in the north wall: darkmoon key opens its door."),
    ("39", 25, 13, "Darkmoon lock in the north wall: darkmoon key opens its door."),
    ("40", 16, 7, "Niches north and west. North: two potions of healing and a potion of speed. West: horn \"East Wind\" and a page from Wently Kelso's journal."),
    ("41", 25, 8, "Notes from Wently Kelso's journal."),
    ("42", 22, 6, BLOOD), ("42", 22, 7, BLOOD),
    ("43", 22, 5, "What is left of a letter from Wently to Dran."),
    ("44A", 21, 5, "Pressure plate: a fireball from 44B comes at you."),
    ("44B", 19, 5, "Fireball trap (see 44A)."),
    ("45A", 22, 4, "Pressure plate: a fireball from 45B comes at you."),
    ("45B", 22, 2, "Fireball trap (see 45A)."),
    ("45C", 22, 3, "The east wall is frail - bash it down: a rock and stairs down to catacomb level 3, location 1."),
    ("46A", 23, 5, "Pressure plate: a fireball from 46B comes at you."),
    ("46B", 25, 5, "Fireball trap (see 46A)."),
    # sublevel 1
    ("49", 17, 16, "Stairs up to catacomb level 1, location 22."),
    ("50A", 15, 18, "You land here from the pit at catacomb level 1, 20B. Throw a rock or small item through the cell door to hit the button on the west wall at 50B - that raises the door."),
    ("50B", 17, 18, "The button that raises the cell door (see 50A)."),
    ("51", 17, 19, "Lock on the west wall with no key - a thief can pick it to open the east door."),
    ("52", 20, 19, "Mage scroll of Lightning Bolt and a skull."),
    # sublevel 2
    ("47", 28, 1, "Stairs up to catacomb level 1 sublevel 3, location 33."),
    ("48", 29, 3, "Stairs down to catacomb level 3 sublevel 1, location 39."),
]
json.dump({"level": 2, "name": "Catacomb Level 2", "summary": "Fitted stones, dead moss. Darkmoon priests and skeletal warriors. Calandra, Shorn and San-Raal can join here.",
           "source": "Location numbers from the SSI clue book map (p.21); notes summarised in our own words. Coordinates matched to the game data.",
           "notes": [{"n": n, "x": x, "y": y, "text": t} for n, x, y, t in N]},
          open(os.path.join(root, 'notes', 'level2.json'), 'w', encoding='utf-8'), indent=1)
print('level 2', len(N), 'notes')
