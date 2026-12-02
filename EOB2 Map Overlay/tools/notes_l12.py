"""Azure Tower Level 3 (game level 12; the frost giant prison, game level 14, shares its MAZ).
Clue book p.50-55. Positions read with tools/matchmap.py (zoomed quarters), corrected with the
item piles (32, 37, 40, 54) and the pits/stairs (game triggers). The stairs and pit section
44-53 alternates between game levels 12 and 14 (43 -> level 14 at 44, 52 on level 14 -> 53),
so those notes go on both (SHARED, also used by notes_l14.py)."""
import json, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SHIELD = "Polished chrome shield +2 (+2 saves against basilisk/medusa paralysis) - one of six shields needed for azure tower level 4."
RING21 = "Fireball ring (see 21A)."
PLATE38 = "Pressure plate (see 38A)."
TARGET38 = "Plate behind the transparent wall - an item must land here (see 38A)."
PIT48 = "Pit that keeps opening and closing (see 48A)."
PIT10 = "Moving pit (see 10A)."
GGD = "A greater guardian daemon."
SHARED = [
    ("44", 6, 2, "Stairs south up to azure tower level 3, location 43."),
    ("45", 11, 4, "You end up in this room falling through the pits at 48A-48L."),
    ("46", 12, 8, "Stairs south up to location 47."),
    ("47", 31, 19, "Stairs north down to location 46."),
    ("48A", 29, 15, "Pits 48A-48L keep opening and closing. When 48B closes step onto it; 48E and 48H close soon after - go north two onto 48H. When 48K closes step onto it, then onto 48L when it closes, and north to 49. Falling in drops you to 45. (The pits at 51 land you in this room.)"),
    ("48B", 30, 15, PIT48), ("48C", 31, 15, PIT48), ("48D", 29, 14, PIT48), ("48E", 30, 14, PIT48), ("48F", 31, 14, PIT48),
    ("48G", 29, 13, PIT48), ("48H", 30, 13, PIT48), ("48I", 31, 13, PIT48), ("48J", 29, 12, PIT48), ("48K", 30, 12, PIT48), ("48L", 31, 12, PIT48),
    ("49", 31, 10, "Stairs north up to location 50."),
    ("52", 3, 16, "Stairs south down to location 53."),
    ("53", 30, 24, "Stairs north up to location 52."),
]
N = [
    ("1", 28, 23, "Stairs south down to azure tower level 2, location 78. Greater guardian daemons on this level."),
    ("2", 26, 25, "The west wall is an illusion."),
    ("3", 23, 25, "A pressure plate that does nothing. The button in the west wall opens the southernmost door (after using the teleporter at 7A it opens the northernmost one)."),
    ("4", 23, 24, "Pressure plate - does nothing."), ("4", 23, 26, "Pressure plate - does nothing."),
    ("5", 23, 23, "Plaque on the north wall: \"Guards and wards\"."),
    ("6", 23, 27, "Plaque on the south wall: \"Short cut...\""),
    ("7A", 20, 27, "Teleporter to 7B."), ("7B", 18, 27, "Arrival from 7A."),
    ("8", 19, 30, "A shell key."),
    ("9A", 20, 30, "Teleporter to 9B."), ("9A", 24, 30, "Teleporter to 9B."), ("9A", 6, 31, "Teleporter to 9B."), ("9B", 24, 25, "Arrival from 9A."),
    ("10A", 22, 21, "Moving pits 10C -> 10B -> 10A. When 10A closes, step between 10A and 10B; wait for 10B to open and close, then go north of 10C. They drop to azure tower level 2, 24/25/26."),
    ("10B", 24, 21, PIT10), ("10C", 25, 21, PIT10),
    ("11A", 25, 17, "Teleporter to 11B."), ("11B", 5, 31, "Arrival from 11A."),
    ("12", 5, 28, GGD + " Attack one and the ones at 13 come from east and west. One drops a crystal key."),
    ("12", 6, 28, GGD + " (see the other 12)."),
    ("13", 2, 26, GGD + " - joins in when 12 is attacked."), ("13", 3, 26, GGD), ("13", 3, 27, GGD),
    ("13", 2, 29, GGD), ("13", 2, 30, GGD), ("13", 9, 29, GGD), ("13", 9, 30, GGD),
    ("14", 10, 31, SHIELD),
    ("15", 6, 26, "Crystal lock in the north wall: crystal key."),
    ("16", 1, 29, "The north wall is an illusion."),
    ("17", 4, 24, "Magic mouth on the south wall yells for help - if the daemons in the room to the south-west are alive, they come out and attack."),
    ("18", 5, 21, "Magic glyph in the floor: serious damage, opens the door, and a greater guardian daemon from 20 attacks."),
    ("19", 7, 21, "Pressure plate: closes the west door; stepping off opens the north door."),
    ("20", 8, 21, GGD + " (see 18)."), ("20", 7, 22, GGD + " (see 18)."),
    ("21A", 9, 23, "Pressure plate weighed down by a mage scroll of Ice Storm and Brahma's boots, with two fireballs circling it - time the gap. Take the items and walls appear at 21F-21I and fireballs shoot from the holes 21B-21E at you."),
    ("21B", 9, 21, RING21), ("21C", 11, 23, RING21), ("21D", 9, 25, RING21), ("21E", 7, 23, RING21),
    ("21F", 8, 22, RING21), ("21G", 10, 22, RING21), ("21H", 8, 24, RING21), ("21I", 10, 24, RING21),
    ("22", 8, 19, "Two greater guardian daemons guard the room."),
    ("23A", 7, 19, "Secret button low on the west wall: opens a hidden passage at 23B."), ("23B", 7, 18, "Hidden passage (23A)."),
    ("24A", 7, 13, "Pressure plate: a fireball from 24B in the south wall, stepping on and off. Use it: open the door, step on, then hop into the alcove east - fireballs hit the daemon at 25, and the daemons at 26 set it off again. Afterwards stand on the plate and press the west-wall button to shut the door."),
    ("24B", 7, 16, "Fireball hole (see 24A)."),
    ("25", 7, 11, GGD + " The plate here does nothing."),
    ("26", 5, 11, "Six greater guardian daemons."), ("26", 9, 11, "Six greater guardian daemons."),
    ("27A", 4, 10, "Lever in the north wall: the north walls at 27B vanish - you can reach the transparent walls by 27C, and the nine daemons at 29 can reach you. Hit a transparent wall 4 times to break it."),
    ("27B", 5, 10, "This north wall vanishes (27A)."), ("27B", 9, 10, "This north wall vanishes (27A)."),
    ("27C", 7, 9, "The starfire scepter (some protection from Dran's fire) and a mage scroll of Stone to Flesh."),
    ("28", 5, 14, SHIELD),
    ("29", 7, 6, "Nine greater guardian daemons - they rush out when the walls at 27B go."),
    ("30", 11, 15, "Put the starfire scepter into the odd hole in the south wall (then take it back): the door opens."),
    ("31", 13, 27, "The west wall is an illusion."),
    ("32", 8, 27, "Jhona's cloak of protection +2 (speeds a fighter's combat recovery), a partial map of azure tower level 4 and a polished chrome shield +2 (one of the six)."),
    ("33", 13, 28, "\"Khelben\" contacts you - it's Dran in disguise. He gives you a talisman and says to let the daemons next door kill you. A LIE: don't. The east-wall button opens the door."),
    ("34", 13, 30, "Pressure plate shuts the door behind you; the west-wall button opens the east door."),
    ("35", 15, 28, "Four greater guardian daemons rush out when the door opens; one drops a tooth key. A sling +1 on the floor."),
    ("36", 16, 27, "Tooth lock in the north wall: tooth key opens a passage. Dran gloats again."),
    ("37", 19, 24, "A rock."),
    ("38A", 18, 18, "Plates 38A-38E steer what the teleporters 39A/39B send to plates 38F-38K; all six must be weighted to open the north door. Recipe: on 38A step off west; on 38D face 39A and throw (-> 38F). 38D->38B->38D, throw (-> 38G). North, east onto 38C, back west, south onto 38D, throw (-> 38H). South, onto 38A, east, north onto 38E, throw into 39B (-> 38K). 38E->38B->38E, throw (-> 38J). North, west onto 38C, east, south onto 38E, throw (-> 38I). Items come back when the door opens."),
    ("38B", 18, 17, PLATE38), ("38C", 18, 16, PLATE38), ("38D", 17, 17, PLATE38), ("38E", 19, 17, PLATE38),
    ("38F", 15, 19, TARGET38), ("38G", 15, 17, TARGET38), ("38H", 15, 15, TARGET38),
    ("38I", 21, 15, TARGET38), ("38J", 21, 17, TARGET38), ("38K", 21, 19, TARGET38),
    ("39A", 17, 21, "Item teleporter (see 38A)."), ("39B", 19, 13, "Item teleporter (see 38A)."),
    ("40", 15, 16, "A mage scroll of Wall of Force."),
    ("41", 17, 20, "Pit down to azure tower level 2, location 20."),
    ("42", 19, 14, "Pit down to azure tower level 2, location 19."),
    ("43", 24, 13, "Stairs north down to location 44."),
    ("54", 23, 30, "Niche in the west wall: a ring of feather falling and a crystal key."),
    ("55A", 26, 26, "Shell lock in the south wall. A shell key here and a crystal key at 55B remove the transparent wall at 55C."),
    ("55B", 28, 26, "Crystal lock in the south wall (see 55A)."),
    ("55C", 27, 26, "Transparent wall (see 55A); the stairs beyond lead up to azure tower level 4, location 1."),
] + SHARED
if __name__ == '__main__':
    json.dump({"level": 12, "name": "Azure Tower Level 3", "summary": "Aqua-coloured glossy stone. Greater guardian daemons. Get the six chrome shields and the shell/crystal keys for level 4.",
               "source": "Location numbers from the SSI clue book map (p.51); notes summarised in our own words. Coordinates matched to the game data.",
               "notes": [{"n": n, "x": x, "y": y, "text": t} for n, x, y, t in N]},
              open(os.path.join(root, 'notes', 'level12.json'), 'w', encoding='utf-8'), indent=1)
    print('level 12', len(N), 'notes')
