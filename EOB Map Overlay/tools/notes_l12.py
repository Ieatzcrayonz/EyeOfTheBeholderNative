"""Level 12 clue book notes (positions read from the map with tools/cluegrid.py)."""
import json
L = [('16', 1, 1), ('17', 3, 2), ('18', 6, 2), ('19', 9, 2), ('28B', 12, 2), ('28A', 13, 2), ('29', 14, 3), ('22', 8, 4), ('20', 9, 4), ('21', 10, 4), ('23', 9, 7),
     ('8', 1, 10), ('7', 7, 10), ('2', 13, 10), ('6', 5, 11), ('5', 7, 11), ('4', 11, 11), ('3', 13, 11), ('1', 15, 11), ('9', 4, 14), ('12', 8, 14), ('10', 4, 15),
     ('13', 7, 15),
     ('30', 18, 1), ('32', 24, 1), ('34', 28, 1), ('35', 30, 2), ('43', 17, 3), ('31', 19, 3), ('37', 27, 3), ('33', 22, 4), ('36', 29, 4), ('42', 17, 5), ('44', 29, 6),
     ('38', 21, 7), ('39', 22, 7), ('45', 29, 7), ('40', 21, 8), ('41', 22, 8), ('46', 29, 9), ('52', 27, 10), ('24', 19, 11), ('50', 24, 11), ('51', 26, 11),
     ('53', 27, 11), ('54', 27, 12), ('25', 20, 14), ('55', 25, 14), ('26', 20, 15), ('56', 25, 15),
     ('11', 4, 16), ('14', 7, 16), ('15', 7, 17), ('58', 10, 21), ('60', 9, 22), ('59', 11, 22), ('G', 10, 23), ('G', 10, 24), ('G', 10, 25),
     ('27', 20, 16), ('57', 25, 16), ('48', 27, 16), ('47', 29, 16), ('49', 28, 17)]
SHELF = "One of four turning shelves (34-37) that hand out four iron rations between them."
PLATE = "One of the plates 38-41: stepping on it shuts every door of this room."
T = {
    '1': "West-wall portal, key = stone orb (blank brick): to level 11, location 19.", '2': "A hole in the west wall that reeks of smoke.",
    '3': "Push the wall ornament: a hidden way opens west.", '4': "West-wall sign: \"Turn back, no trespassing.\"", '5': "An ordinary door.",
    '6': "Plate shuts the east door. Four stone golems here - one carries a skull key.", '7': "East-wall button opens the way north.",
    '8': "This door opens only from the other side.",
    '9': "East-wall button teleports you one square east, into the wall: step forward into the room with 12-15, or back.",
    '10': "East-wall button teleports you to 26.", '11': "East-wall button teleports you to 57.", '12': "This door opens only with a skull key in the keyhole.",
    '13': "Plain ring and Potion of Healing on a pedestal. Walk straight over and take them and other items are stolen from the party for good - drop your own small items first.",
    '14': "A skull key.", '15': "Plain necklace and Potion of Healing on a pedestal - same trap as 13.",
    '16': "Where the stone golem made at 17 appears.",
    '17': "Three pedestals on the north wall, signed \"Stone for substance\", \"Potion for strength\", \"Sphere for animation\": a rock, a potion and an orb, then the north-wall button, make a stone golem at 16 - only if you want more fights and XP.",
    '18': "This door opens only from the east.", '19': "This room can only be entered from the south; its east and west doors open only from inside.",
    '20': "Pedestal with a large eye. Put an Orb of Power on the pedestals at 21 (east) and 22 (west): they and the eye vanish. An orb on 20 makes it vanish too.",
    '21': "Pedestal: put an Orb of Power on it (see 20).", '22': "Pedestal: put an Orb of Power on it (see 20).", '23': "West-wall text: \"Room of the spheres.\"",
    '24': "Plate shuts the east door. Opening it shows an east-wall button that makes a Wand of Fireballs in a shelf in the south alcove.",
    '25': "East-wall button teleports you to 9.",
    '26': "East-wall button teleports you one square east, into the wall: step forward into the room with 55-57, or back.",
    '27': "East-wall button teleports you to 57.", '28A': "Three Orbs of Power.", '28B': "This door opens only from the other side.",
    '29': "Secret button on the south wall opens the south door.", '30': "South-wall button opens the south door.", '31': "One stone golem.",
    '32': "South-wall keyhole: a skull key opens the south door, revealing a Wand of Magic Missiles.",
    '33': "North-wall keyhole: a skull key opens the north door and reveals a Wand of Magic Missiles.",
    '34': SHELF, '35': SHELF, '36': SHELF, '37': SHELF, '38': PLATE, '39': PLATE, '40': PLATE, '41': PLATE,
    '42': "Secret button on the west wall opens the alcove to the north.", '43': "Two Potions of Invisibility.",
    '44': "Hole in the north wall that reeks of smoke - it launches Fireballs south.",
    '45': "Xanathar lives here - BEWARE! Best way: the Wand of Silvias (from the dwarves, once their king is revived) to push him into his spike trap at 49.",
    '46': "Light-beam projectors east and west: breaking the hidden beam while visible fires a Fireball from 44. Safe if every character is invisible.",
    '47': "A large eye on the pedestal.", '48': "A large eye on the pedestal.",
    '49': "Light-beam projectors east and west: break the beam while visible and spikes fire at the party - go in with everyone invisible. South shelf: copies of all seven stone portal keys.",
    '50': "Plate shuts the east door.", '51': "Plate shuts the west door.", '52': "East-wall button makes a north-wall shelf with a Potion of Speed.",
    '53': "East-wall button fires two Fireballs from holes west of 52 and 54 - they fly one square, then turn to hit you here.",
    '54': "East-wall button makes a south-wall shelf with an Orb of Power.", '55': "East-wall button teleports you to 9.",
    '56': "East-wall button teleports you to 26.",
    '57': "East-wall button teleports you one square east, into the wall: you see into the room with 47-49 but must step back.",
    '58': "Pedestals with large eyes either side: unless everyone is invisible they release 3 stone golem guards from the south.",
    '59': "Potion of Vitality and Potion of Invisibility.", '60': "Potion of Vitality and Potion of Invisibility.",
    'G': "Stone golem guard (released by the eyes at 58)."}
N = [{"n": n, "x": x, "y": y, "text": T[n]} for n, x, y in L]
print('labels without text:', [n for n, x, y in L if n not in T], ' text without label:', [k for k in T if k not in {n for n, _, _ in L}], len(N))
json.dump({"level": 12, "name": "Xanathar's Inner Sanctum", "summary": "Opulent decor. Stone golems and Xanathar himself. Orb pedestals, invisibility traps, the spike trap at 49.",
           "source": "Location numbers from the SSI clue book map (p.27); notes summarised in our own words.", "notes": N},
          open('notes/level12.json', 'w', encoding='utf-8'), indent=1)
