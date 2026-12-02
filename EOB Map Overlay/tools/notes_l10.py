"""Level 10 clue book notes (positions read from the map with tools/cluegrid.py)."""
import json
L = [('47', 1, 11), ('46', 4, 11), ('40', 13, 11), ('41', 14, 11), ('42', 15, 11), ('36', 3, 12), ('35', 6, 12), ('38', 13, 14), ('39', 15, 14), ('34', 10, 15),
     ('43', 19, 13),
     ('28', 3, 16), ('27', 2, 17), ('37', 14, 17), ('23', 7, 20), ('29', 1, 22), ('24', 9, 22), ('30', 1, 23), ('25', 12, 23), ('31', 1, 24), ('26', 15, 24),
     ('32', 2, 26), ('33', 5, 26), ('14', 14, 27), ('2', 2, 28), ('1', 5, 28), ('3', 5, 30),
     ('44', 27, 18), ('18', 19, 19), ('19', 20, 19), ('20', 22, 19), ('21', 23, 19), ('22', 16, 20), ('17', 20, 21), ('45', 25, 22), ('16', 21, 24), ('10', 25, 24),
     ('11', 26, 25), ('48', 21, 26), ('7', 19, 27), ('9', 23, 27), ('12', 26, 27), ('15', 17, 28), ('6', 19, 28), ('8', 23, 28), ('13', 26, 29), ('4', 20, 30), ('5', 21, 30)]
T = {
    '1': "Stairs up to level 9, location 84.", '2': "A suit of plate mail.",
    '3': "The hall between 3 and 4 is full of teleporters that bounce you around; the plate here switches off all the teleporters down the east wall. Easy way: see 4.",
    '4': "South-wall text: \"Proper sequence.\" To skip the hall: step into the first teleporter west of 4, turn around where you land, and step into the next one - you arrive at 3.",
    '5': "South-wall text: \"Thirteen.\"", '6': "Cleric scrolls of Remove Paralysis and Flame Blade.",
    '7': "West-wall portal, key = stone sceptre (blank brick): one way to level 8, location 72.", '8': "Nothing here.",
    '9': "East-wall portal, key = stone ring (blank brick): to and from level 6, location 45.", '10': "Four mantis warrior guardians in the four eastern alcoves.",
    '11': "A poison potion.", '12': "A Wand of Frost.", '13': "Cleric scrolls of Cure Critical Wounds and Flame Blade.",
    '14': "The west-wall button makes a mantis warrior appear behind you (east). A useless wand.",
    '15': "Prince Keirgar - take him back to the dwarven camp on level 5.", '16': "East-wall text \"Welcome.\" A Magic Missile trap fires when you step here.",
    '17': "South-wall keyhole: a skull key opens the south door.", '18': "North-wall text: \"In case of fire...\"",
    '19': "Opening this door shows a north-wall button - it sets off a Magic Missile trap.", '20': "Opening this door shows a north-wall button - it hits the party with a Fireball.",
    '21': "North-wall text: \"In case of flood...\"", '22': "Two mantis warriors.", '23': "North and south walls: \"Hive.\"", '24': "Two mantis warriors guard here.",
    '25': "A mantis warrior.", '26': "An arrow.", '27': "A mantis warrior in this room.", '28': "Ceiling pit from level 9, location 75.",
    '29': "If you came in at 33: put weapons on the plates at 29, 30 and 31 (\"slow\" them) to open the north door.",
    '30': "Leave this plate alone unless you came in at 33.", '31': "Leave this plate alone unless you came in at 33.",
    '32': "Wall text to the north: \"Slow yer weapons.\" A mantis warrior guards here.", '33': "Stairs up to level 9, location 77.",
    '34': "Three mantis warriors.", '35': "Mantis warriors patrol.", '36': "Remains of the ranger Tyrra (the dwarven cleric can raise him) and a skull key.",
    '37': "Sliding block in the corridor north, moved by the levers at 37, 38 and 39. Push the south-wall lever twice: the block moves north, opening 38 and 39.",
    '38': "Push the west-wall lever twice: the block moves south, opening the room with 40, 41 and 42.",
    '39': "Push the east-wall lever twice: the block moves north and opens the south corridor again.",
    '40': "North-wall text: \"Jump.\" A Potion of Giant Strength.", '41': "Pit down to level 11, location 1 - the only way to level 11.",
    '42': "North-wall text: \"Jump.\" A Ring of Feather Fall.", '43': "Cleric scroll of Neutralize Poison.",
    '44': "Secret button on the west wall opens the way south.", '45': "Mage scroll of Cone of Cold.", '46': "An arrow.",
    '47': "Stairs up to level 9, location 76.", '48': "Shindia, Xanathar's drow spy - choose \"Hear her out\" for more information."}
N = [{"n": n, "x": x, "y": y, "text": T[n]} for n, x, y in L]
print('labels without text:', [n for n, x, y in L if n not in T], ' text without label:', [k for k in T if k not in {n for n, _, _ in L}], len(N))
json.dump({"level": 10, "name": "Xanathar's Outer Sanctum, Mantis Hive", "summary": "Mossy, slimy fitted stone. Mantis warriors. Prince Keirgar, the sliding block, the pit to level 11.",
           "source": "Location numbers from the SSI clue book map (p.25); notes summarised in our own words.", "notes": N},
          open('notes/level10.json', 'w', encoding='utf-8'), indent=1)
