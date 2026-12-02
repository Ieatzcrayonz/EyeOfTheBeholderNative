"""Level 6 clue book notes (positions read from the map with tools/cluegrid.py; sublevel inset at offset (0,-1))."""
import json
L = [('16', 11, 3), ('17', 15, 4), ('20', 5, 7), ('19', 5, 10), ('45', 12, 10), ('48', 15, 10), ('23A', 2, 12), ('22A', 8, 12), ('29', 13, 13), ('52', 14, 15),
     ('2', 24, 1), ('5', 29, 2), ('18', 20, 4), ('3', 24, 4), ('4', 29, 4), ('14', 27, 6), ('15', 24, 8), ('7', 29, 8), ('47', 17, 11), ('11', 29, 13), ('10', 27, 15),
     ('24', 8, 16), ('26', 4, 17), ('25', 5, 17), ('53', 13, 17), ('27', 6, 19), ('46', 2, 20), ('36', 14, 20), ('28', 4, 21), ('30B', 2, 23), ('30A', 7, 23),
     ('30C', 2, 25), ('31', 7, 25), ('35', 9, 25), ('51', 2, 28), ('37', 12, 28), ('38', 14, 28), ('32', 5, 29), ('34', 8, 29), ('39', 15, 29), ('33', 5, 30),
     ('8', 20, 17), ('9', 17, 18), ('12', 19, 21), ('6', 25, 21), ('1', 17, 22), ('13', 19, 22), ('44', 22, 23), ('44', 27, 23), ('44', 19, 24), ('40', 17, 25),
     ('50', 28, 25), ('43', 22, 27), ('49', 26, 28), ('41', 17, 30), ('54', 19, 30), ('42', 22, 30),
     ('21', 4, 1), ('23B', 1, 6), ('22B', 7, 6)]
T = {
    '1': "Stairs up to level 5, location 35. This door opens only from the other side.", '2': "Stairs up to level 5, location 66.",
    '3': "South-wall text: \"Store weapons before proceeding.\" Put a weapon or two on both plates (south and north) to open the east door; take them back after - it stays open.",
    '4': "One kenku.", '5': "One kenku.", '6': "Kenku area.", '7': "A kenku egg.", '8': "Kenku area.", '9': "A kenku egg.",
    '10': "Dark-robed mage: may drop a Hold Person scroll, Potions of Extra Healing and a Wand of Frost.",
    '11': "Step here and four darts fly from the east and west walls.", '12': "A key.", '13': "Button on the west door opens it.",
    '14': "A key in the keyhole opens the west door.", '15': "Two kenku.", '16': "Four kenku guarding a kenku egg.", '17': "Three kenku guarding five eggs.",
    '18': "Three kenku and two eggs.", '19': "Plate in the middle of this area fires four darts.", '20': "Stairs down to 21.", '21': "Sublevel: stairs up to 20.",
    '22A': "Drop through the pit to 22B for a dwarven key.", '22B': "Sublevel: you land here from 22A - a dwarven key.",
    '23A': "Drop through the pit to 23B for a dwarven key.", '23B': "Sublevel: you land here from 23A - a dwarven key.",
    '24': "Kenku patrol.", '25': "Kenku patrol.",
    '26': "26/27/28 are keyholes round a big T-shaped block that turns out of the way: a dwarven key in the south keyhole turns it clockwise to position 1.",
    '27': "After 26 the keyhole moves here: a dwarven key turns the block to position 2. Text south-east: \"Round and Round...\"",
    '28': "After 26 and 27 the keyhole is here: a dwarven key turns the block to position 3, opening the way to the stairs at 46. A kenku attacks when it shifts.",
    '29': "A rock.", '30A': "Dart-trap plate (fires the first two times). 30A fires one last shot when you leave the level.",
    '30B': "Dart-trap plate (fires the first two times).", '30C': "Dart-trap plate (fires the first two times).", '31': "Plate triggers a dart trap.",
    '32': "Wand of Magic Missiles on the east-wall shelf.",
    '33': "East-wall text: \"Silverware rack, be neat.\" Put a dart or dagger on the shelf at 32 and the passage opens to the next shelf - collect 15-20 darts/daggers to fill them all.",
    '34': "Dwarven key - take it before putting an item on the shelf, or it's lost.", '35': "A +1 dwarven shield.",
    '36': "Cleric scrolls of Dispel Magic and Cure Serious Wounds.", '37': "Secret button on the south wall removes the east wall. A +3 mace.",
    '38': "One kenku.", '39': "Plain red-gem ring.", '40': "Pits in the ceiling from level 5, and a rock.",
    '41': "Secret button on the east wall removes the passage wall to the east.", '42': "Cleric scroll of Flame Blade.", '43': "One kenku.",
    '44': "These doors open only from this side.", '45': "Portal on the east wall, opened by the stone ring: to and from level 10, location 9.",
    '46': "Stairs down to level 7, location 1.", '47': "Stone ring - a portal key, keep it.", '48': "Stairs down to level 7, location 9.",
    '49': "Plain bracers. Reached only by falling through the pits near level 5's location 46.",
    '50': "One kenku. Reached only by falling through the pits near level 5's location 46.", '51': "West-wall shelf with a dagger and a dart.",
    '52': "South-wall text: \"Nest.\"", '53': "Two kenku.", '54': "Secret button on the west wall removes the passage wall to the west."}
N = [{"n": n, "x": x, "y": y, "text": T[n]} for n, x, y in L]
print('labels without text:', [n for n, x, y in L if n not in T], ' text without label:', [k for k in T if k not in {n for n, _, _ in L}], len(N))
json.dump({"level": 6, "name": "Bottom Level of Dwarven Ruins", "summary": "Fitted stone. Kenku (bribe the drow below with their eggs) and an evil mage. A rotating T-block and dart traps.",
           "source": "Location numbers from the SSI clue book map (p.21, sublevel inset matched to the game grid); notes summarised in our own words.", "notes": N},
          open('notes/level6.json', 'w', encoding='utf-8'), indent=1)
