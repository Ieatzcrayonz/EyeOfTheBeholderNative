"""Forest Area (game level 4, plus its sublevel 1 on game level 1) and Temple Level 1 (game
level 5). Positions placed from the game data (items, triggers, exits, moving walls) and the
clue book maps (p.14-15); notes summarised in our own words."""
import json, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')


def save(level, name, summary, page, notes):
    json.dump({"level": level, "name": name, "summary": summary,
               "source": "Location numbers from the SSI clue book map (p.%s); notes summarised in our own words. Coordinates matched to the game data." % page,
               "notes": [{"n": n, "x": x, "y": y, "text": t} for n, x, y, t in notes]},
              open(os.path.join(root, 'notes', 'level%d.json' % level), 'w', encoding='utf-8'), indent=1)
    print('level', level, len(notes), 'notes')


ROCK = "A rock."
GRAVE = "Shallow grave: dig it up for a few femurs or skulls."
save(4, "Forest Area", "The small forest around Temple Darkmoon. Wolves and dire wolves roam.", "14", [
    ("X", 11, 5, "Start."),
    ("1", 13, 6, ROCK), ("1", 10, 12, ROCK), ("1", 17, 12, ROCK), ("1", 21, 11, ROCK),
    ("2", 12, 11, "An old woman may be here. Ask about the temple and she leads you to the entrance; attack her and you find a scroll tying her to the temple."),
    ("2", 19, 10, "An old woman may be here (see the other 2)."),
    ("3", 17, 13, "A rusted dagger."),
    ("4", 17, 15, "The trees to the south are an illusion: walk through to stairs down to sublevel 1 (location 5)."),
    ("8", 23, 9, "Two arrows."),
    ("9", 17, 4, GRAVE), ("9", 19, 4, GRAVE), ("9", 16, 6, GRAVE), ("9", 21, 6, GRAVE), ("9", 20, 7, GRAVE),
    ("10", 15, 11, "Entrance to Temple Darkmoon (the gap in the trees to the north)."),
])

PLAQUE = "Wall plaque: it will undo death, but only three times."
HOLY = "Holy symbol on the wall: click it to raise dead or decomposed party members - three in all, then it goes dead."
PRIEST = "A Darkmoon priest stands guard."
save(5, "Temple Level 1", "Finely carved, glossy stone. Darkmoon priests anywhere.", "15-16", [
    ("1", 14, 9, "Temple entrance. The door east leads back to the forest (location 10)."),
    ("2", 13, 8, "Two priests welcome you and swear nothing evil goes on here. Attack them and Ira at 3 won't appear; try the west door or smash windows and they shut the east door and attack. To meet Ira, let them greet you, go straight to 3, then fight. The priests must die before you can go on."),
    ("3", 13, 11, "Ira may be resting here: she tells you about her sister Calandra and leaves to find her."),
    ("4", 12, 8, "Seal of the Four Winds on the north wall. Blow the four horns from catacomb levels 1-4 while facing it (any order, any character) and it vanishes - the way to the silver tower."),
    ("5A", 10, 8, "Secret button in the west wall reveals a teleporter - to sublevel 2, 5B."),
    ("12", 10, 7, "Stairs up to temple level 2, location 1."),
    ("13", 10, 10, "Stairs down to catacomb level 1, location 1."),
    ("14", 13, 6, "Stairs up to silver tower level 1, location 1."),
    # sublevel 2 (top left) and 3 (top right)
    ("6", 3, 1, PLAQUE), ("6", 3, 3, PLAQUE),
    ("7", 2, 2, HOLY),
    ("5B", 3, 2, "You arrive here from 5A."),
    ("8A", 6, 1, "Teleporter to sublevel 3, 8B."),
    ("9", 6, 3, "Teleporter back to 5A."),
    ("10", 24, 2, "Teleporter to sublevel 2, 5B."),
    ("11", 24, 4, "Teleporter back to 5A."),
    ("6", 27, 2, PLAQUE), ("6", 27, 4, PLAQUE),
    ("8B", 27, 3, "You arrive here from 8A."),
    ("7", 28, 3, HOLY),
    # (sublevel 1, bottom left, is on game level 6: see notes_l6.py)
])
