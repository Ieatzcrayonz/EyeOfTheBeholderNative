"""Level 11 clue book notes (positions read from the map with tools/cluegrid.py)."""
import json
L = [('14', 1, 1), ('38', 14, 3), ('35', 2, 4), ('15', 12, 4), ('36', 1, 5), ('34', 3, 5), ('33', 2, 6), ('37', 5, 6), ('9', 14, 6), ('31', 2, 8), ('5', 14, 8),
     ('32', 1, 9), ('30', 3, 9), ('29', 2, 10), ('1', 14, 10), ('16', 6, 11), ('10', 9, 11), ('7', 11, 11), ('2', 13, 11), ('3', 15, 11), ('24', 2, 12), ('23', 3, 8),
     ('4', 14, 12), ('25', 2, 14), ('6', 14, 14),
     ('43', 25, 1), ('42', 23, 2), ('44', 28, 2), ('39', 24, 9), ('45', 28, 9), ('8', 19, 11), ('49', 22, 11), ('48', 26, 15), ('47', 28, 15), ('46', 30, 15),
     ('26', 2, 16), ('11', 14, 16), ('27', 3, 17), ('28', 2, 18), ('13', 9, 18), ('12', 14, 19), ('17', 4, 22), ('18', 3, 25), ('19', 4, 27), ('20', 9, 27),
     ('21', 10, 28), ('22', 14, 29),
     ('41', 23, 16), ('40', 24, 16), ('50', 26, 17), ('53', 30, 18), ('51', 18, 21), ('52', 22, 21), ('58', 27, 23), ('57', 16, 24), ('54', 30, 24), ('55', 30, 25),
     ('60', 16, 27), ('59', 17, 27), ('56', 28, 30)]
STAR = "\"Celestial Star of Navigation\" button/opening (see 3)."
T = {
    '1': "Reached only by falling through the pit at level 10, location 41.", '2': "West-wall text: \"Your fate lies in the stars.\"",
    '3': "West-wall portal, key = stone holy symbol (blank brick): to level 7, location 67. Also part of the Celestial Stars of Navigation: three concentric rings (1-11) - the perimeter buttons turn a ring's opening 90 degrees clockwise. Line them up from the inner ring outwards, again for each section.",
    '4': STAR, '5': "Text: \"Leave no stone unturned.\"", '6': STAR, '7': STAR, '8': STAR, '9': STAR, '10': "A mossy rock.",
    '11': "South-wall text: \"Alignment must be true.\"", '12': "An ordinary door - no key needed.", '13': "South-wall keyhole: a drow key opens the west door.",
    '14': "+3 banded armour and a +4 long sword \"Slasher\".", '15': "A plain ring.", '16': "An ordinary door - no key needed.",
    '17': "Secret button on the south wall opens a way south.", '18': "South-wall keyhole: a drow key opens the south door. Two xorn.",
    '19': "A mind flayer. South-wall portal, key = stone orb (blank brick): to level 12, location 1.", '20': "Secret button on the west wall opens a way west.",
    '21': "One mind flayer.", '22': "One mind flayer.", '23': "A Wand of Lightning Bolt. (The book prints 23 at (3,12); the game has the wand here.)", '24': "Teleports you to 31.", '25': "Arrival from 28.",
    '26': "Arrival from 35.", '27': "Mage scroll of Hold Monster.", '28': "Teleports you to 25.", '29': "Arrival from 33.", '30': "Teleports you to 34.",
    '31': "Arrival from 24.", '32': "Teleports you to 36.", '33': "Teleports you to 29.", '34': "Arrival from 30.", '35': "Teleports you to 26.", '36': "Arrival from 32.",
    '37': "Luckstone Medallion and a cleric scroll of Raise Dead.", '38': "An ordinary door - no key needed.",
    '39': "Levers all down the east wall of this hall: keep walking up and down pushing every lever up (some flip back) until all stay up - a Wand of Frost appears on the shelf at 40.",
    '40': "South shelf: a dwarven Potion of Healing - take it to the dwarves on level 5 to wake their king. The Wand of Frost appears here once the levers at 39 are done.",
    '41': "Cleric scroll of Cure Serious Wounds.", '42': "Three xorn.", '43': "A mossy rock and a cleric scroll of Raise Dead.",
    '44': "Seven xorn patrol the maze between 44 and 45.", '45': "Xorn patrol.", '46': "South-wall text: \"Room of the Key.\"",
    '47': "Secret button on the west wall opens a way west.", '48': "A drow key and the stone orb portal key.", '49': "An ordinary door - no key needed.",
    '50': "One mind flayer.", '51': "East-wall text: \"Chwat.\"", '52': "Secret button on the west wall opens a way south. One xorn.",
    '53': "One mind flayer.", '54': "One mind flayer.", '55': "Secret button on the south wall opens a hidden way south.", '56': "An Orb of Power.",
    '57': "One mind flayer guards this room, and a drow key.", '58': "One mind flayer.", '59': "One mind flayer, and a stone holy symbol.",
    '60': "Bones of the mage Kirath, a spellbook, +2 Bracers of Defense, +2 Ring of Protection, +5 dagger \"Flicka\" and a Robe of Protection +5."}
N = [{"n": n, "x": x, "y": y, "text": T[n]} for n, x, y in L]
print('labels without text:', [n for n, x, y in L if n not in T], ' text without label:', [k for k in T if k not in {n for n, _, _ in L}], len(N))
json.dump({"level": 11, "name": "Xanathar's Outer Sanctum, Lower Reaches", "summary": "Mossy, slimy fitted stone. Mind flayers and xorn. The Celestial Stars rings 1-11, teleporter pairs 24-36.",
           "source": "Location numbers from the SSI clue book map (p.26); notes summarised in our own words.", "notes": N},
          open('notes/level11.json', 'w', encoding='utf-8'), indent=1)
