/* Cheats: change the party records in the game's memory (Eye of the Beholder II).

   Party = 6 records of $15A bytes at BSS hunk 23 + $46A4 (found from the names in a RAM
   dump of the user's save "Undead Guard", 2026-11-30). Record layout (Amiga EOB2):
     +$00 id  +$01 flags (bit 0 = in party, $02 poisoned, $04 paralyzed, $08 stoned)  +$02 name[11]
     +$0D str, strMax, strExt (18/xx), strExtMax, int, intMax, wis, wisMax, dex, dexMax,
          con, conMax, cha, chaMax                                   (bytes)
     +$1C hp (signed word)  +$1E hpMax (word)  +$20 AC  +$21 disabled slots  +$22 race/sex
     +$23 class  +$24 alignment  +$25 portrait  +$26 food (100 = full)
     +$27 level[3]  +$2A experience[3] (longs)  +$36 face pointer
     +$3A mage spell slots[80]  +$8A cleric spell slots[80]  (10 per spell level;
          spell number, negative = already cast, 0 = empty)
     +$DA mage spellbook (long, bit n-1 = mage spell n; 29 learnable spells,
          Armor .. True Seeing; 30-32 are monster spells)
     +$DE inventory[27] (words)
   Checked against the save: Maxine (mage) has Burning Hands x4, Melf's Acid Arrow x3,
   Fireball x3, Ice Storm x2 and spellbook $81CBE.

   Items: the game's copy of ITEM.DAT sits at BSS + $63A2, 600 records of 14 bytes
   (ITEMTYPE.DAT's 64 x 16 bytes follow, without the count word):
     +0 unidentified name  +1 identified name  +2 flags (wands: low bits = charges)
     +3 icon  +4 type  +5 position  +6 block (word; -1 = free record, 0 = carried)
     +8 next  +$A prev (words)  +$C level  +$D value (magic bonus)
   Inventory slots: 0-1 hands, 2-15 backpack, 16 quiver, 17 armour, 18 bracers,
   19 helmet, 20 necklace, 21 boots, 22-24 belt, 25-26 rings (as EOB1). */
#include <string.h>
#include "amiga.h"
#include "cheats.h"

uint32_t eob_data_hunk(void);                   /* main.c */
#define PARTY_OFF 0x46a4u
#define REC       0x15au
#define O_HP      0x1c
#define O_HPMAX   0x1e
#define O_AC      0x20
#define O_CLASS   0x23
#define O_FOOD    0x26
#define O_LEVEL   0x27
#define O_MSPELL  0x3a                          /* mage then cleric slots, 160 bytes */
#define O_BOOK    0xda
#define O_INV     0xde

const char *cheat_name[CHEAT_COUNT] = {
    "Heal the party",
    "Infinite hit points",
    "Never hungry",
    "Boost stats to 18 (fighters 18/100)",
    "Raise max hit points to 100",
    "Restore cast spells",
    "Every mage spell in the spellbook",
    "Spellcasters to level 13 (all six spell levels)",
    "Best armour, weapons and magic items",
    "Immune to poison, paralysis and stoning",
    "One of every key (into free backpack slots)",
    "Every portal stone",
    "Eye of Talon (into the backpack)",
};
const int cheat_is_toggle[CHEAT_COUNT] = {0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0};
int cheat_on[CHEAT_COUNT];

static uint32_t rec(int i)
{
    uint32_t d = eob_data_hunk();
    return d ? d + PARTY_OFF + (uint32_t)i * REC : 0;
}
static int in_party(uint32_t r) { return r && (mem[r + 1] & 1) && mem[r + 2]; }
static int hp_of(uint32_t r) { return (int16_t)mrw(r + O_HP); }
static int hpmax_of(uint32_t r) { return (int16_t)mrw(r + O_HPMAX); }

int cheat_available(void) { return eob_data_hunk() != 0 && in_party(rec(0)); }

/* class number -> which classes it contains (index into level[]: order as the game's class names) */
static int is_fighter(int c) { return c == 0 || c == 1 || c == 2 || c == 6 || c == 7 || c == 8 || c == 9 || c == 12 || c == 13; }
static int is_mage(int c)    { return c == 3 || c == 8 || c == 9 || c == 10 || c == 12 || c == 14; }
static int is_cleric(int c)  { return c == 2 || c == 4 || c == 6 || c == 11 || c == 12 || c == 13 || c == 14; }
static int n_classes(int c)  { return c <= 5 ? 1 : (c == 9 || c == 12) ? 3 : 2; }

/* --- best gear ------------------------------------------------------------------ */
#define ITEMS_OFF 0x63a2u
#define N_ITEMS   600                           /* ITEMTYPE.DAT's 64 x 16 bytes follow */
#define RESERVE   10                            /* free records left for the game */

/* what the item types allow (ITEMTYPE.DAT byte 5): 1 fighter, 2 mage, 4 cleric, 8 thief,
   16 paladin, 32 ranger. Per class, from the game's table at EOBII file offset $356CC. */
static int class_mask(int c)
{
    static const uint8_t t[15] = {1, 32, 16, 2, 4, 8, 5, 9, 3, 11, 10, 12, 7, 5, 6};
    return c < 15 ? t[c] : 0;
}

/* item records (unidentified name index, identified name, flags, icon, type, bonus, allow);
   names and icons as in EOB2's ITEM.DAT */
typedef struct { uint8_t unid, idn, flags, icon, type, value, allow; } gear_t;
static const gear_t G_SWORD     = {0x1e, 0x01, 0x80, 0x01, 0x01, 5, 0x39};   /* long sword +5 */
static const gear_t G_DAGGER    = {0x05, 0x01, 0x80, 0x0f, 0x05, 5, 0x3b};   /* dagger +5 */
static const gear_t G_MACE      = {0x16, 0x01, 0x80, 0x04, 0x0b, 3, 0x3d};   /* mace +3 */
static const gear_t G_PLATE     = {0x20, 0x01, 0x80, 0x4f, 0x18, 3, 0x35};   /* plate mail +3 (records 287, 431) */
static const gear_t G_ROBE      = {0x03, 0x01, 0x80, 0x20, 0x29, 4, 0x3f};   /* robe +4 (record 360) */
static const gear_t G_SHIELD    = {0x1b, 0x01, 0x80, 0x4a, 0x1b, 3, 0x3d};   /* shield +3 (record 368) */
static const gear_t G_BRACERS   = {0x31, 0x01, 0x80, 0x48, 0x2b, 5, 0x3f};   /* bracers of protection +5 (record 206) */
static const gear_t G_HELMET    = {0x1f, 0x01, 0x80, 0x4b, 0x15, 1, 0x3d};   /* helmet +1 (record 152) */
static const gear_t G_RING      = {0x51, 0x01, 0x80, 0x51, 0x2a, 3, 0x3f};   /* ring of protection +3 */

static uint32_t items(void)
{
    uint32_t d = eob_data_hunk();
    if (!d) return 0;
    uint32_t t = d + ITEMS_OFF;
    return (mem[t + 14 + 3] == 0x1f && mem[t + 14 + 4] == 0x16) ? t : 0;   /* record 1 = leather armour */
}
static uint32_t item(int i) { return items() + (uint32_t)i * 14; }

static void write_item(int i, const gear_t *g)
{
    uint32_t a = item(i);
    mem[a] = g->unid; mem[a + 1] = g->idn; mem[a + 2] = g->flags; mem[a + 3] = g->icon;
    mem[a + 4] = g->type; mem[a + 5] = 0;
    mww(a + 6, 0); mww(a + 8, 0); mww(a + 10, 0);                 /* carried: block 0, no links */
    mem[a + 12] = 0; mem[a + 13] = g->value;
}
/* a new carried item in a free record; 0 if that would leave fewer than RESERVE free */
static int new_item(const gear_t *g)
{
    int nfree = 0, first = 0;
    for (int i = 1; i < N_ITEMS; i++)
        if ((int16_t)mrw(item(i) + 6) == -1) { nfree++; if (!first) first = i; }
    if (nfree <= RESERVE) return 0;
    write_item(first, g);
    return first;
}
/* item types a worn or held item may be upgraded over (its record is reused) */
static int replaceable(int s, int type)
{
    if (s == 0 || s == 1)
        return type <= 2 || type == 4 || type == 5 || type == 7 || (type >= 9 && type <= 15) || type == 27;
    if (s == 25 || s == 26) return type == 42;    /* other rings may be special: keep them */
    if (s == 17) return type >= 18 && type <= 25 || type == 41;   /* plain armour and robes, not special cloaks */
    return 1;                                     /* bracers, helmet */
}
static int inv(uint32_t r, int s) { return mrw(r + O_INV + 2 * s); }
static void set_inv(uint32_t r, int s, int it) { mww(r + O_INV + 2 * s, (uint16_t)it); }
static int free_pack(uint32_t r) { for (int s = 2; s < 16; s++) if (!inv(r, s)) return s; return -1; }

/* put g in slot s. A worn weapon/armour/etc. is upgraded in place (the old item is gone);
   anything else there (a key in a hand, say) goes to the backpack, or the slot is skipped. */
static int equip(uint32_t r, int s, const gear_t *g)
{
    int old = inv(r, s), p = -1;
    if (old) {
        uint32_t a = item(old);
        if (mem[a] == g->unid && mem[a + 4] == g->type && mem[a + 13] == g->value) return 0;   /* already has it */
        if (replaceable(s, mem[a + 4])) { write_item(old, g); return 1; }
        if ((p = free_pack(r)) < 0) return 0;
    }
    int it = new_item(g);
    if (!it) return 0;
    if (old) set_inv(r, p, old);
    set_inv(r, s, it);
    return 1;
}

/* armour class as EOB1 works it out (EOB1 code at $34B70; assumed the same in EOB2):
   10 + dexterity bonus; then armour (17), both hands (shields only) and bracers (18), each
   only if the class may use it and its type has no special property: + type AC - bonus.
   Rings count only when the armour has no magic bonus: minus the best ring's bonus.
   The game redoes it all whenever the inventory changes. */
static int ac_item(uint32_t r, int s, int *val)
{
    uint32_t types = items() + N_ITEMS * 14;
    int it = inv(r, s); if (!it) return 0;
    uint32_t a = item(it), ty = types + mem[a + 4] * 16u;
    if (!(mem[ty + 5] & class_mask(mem[r + O_CLASS])) || (mem[ty + 15] & 0x7f)) return 0;
    *val = (int8_t)mem[a + 13];
    return 1;
}
static void recalc_ac(uint32_t r)
{
    static const int8_t dexadj[26] = {0,4,4,4,3,2,1,0,0,0,0,0,0,0,0,-1,-2,-3,-4,-4,-4,-5,-5,-5,-6,-6};
    uint32_t types = items() + N_ITEMS * 14;
    int dex = mem[r + 0x15], ac = 10 + dexadj[dex > 25 ? 25 : dex], v;
    static const int slots[] = {17, 0, 1, 18};
    for (int k = 0; k < 4; k++) {
        if (!ac_item(r, slots[k], &v)) continue;
        int t = mem[item(inv(r, slots[k])) + 4];
        if (slots[k] <= 1 && t != 27) continue;                       /* hands: shields only */
        ac += (int8_t)mem[types + t * 16 + 4] - v;
    }
    int arm = inv(r, 17);
    if (!arm || mem[item(arm) + 13] == 0) {
        int best = 0;
        for (int s = 25; s <= 26; s++) if (ac_item(r, s, &v) && v > best) best = v;
        ac -= best;
    }
    mem[r + O_AC] = (uint8_t)(int8_t)ac;
}

static int give_gear(uint32_t r)
{
    int cls = mem[r + O_CLASS], m = class_mask(cls), done = 0;
    const gear_t *w = (m & G_SWORD.allow) ? &G_SWORD : (m & 2) ? &G_DAGGER : &G_MACE;
    /* a spellbook or holy symbol in the weapon hand moves to the other hand if it's free */
    int h0 = inv(r, 0);
    if (h0) { int t = mem[item(h0) + 4]; if ((t == 29 || t == 30) && !inv(r, 1)) { set_inv(r, 1, h0); set_inv(r, 0, 0); } }
    done += equip(r, 0, w);
    int h1 = inv(r, 1), t1 = h1 ? mem[item(h1) + 4] : -1;
    if ((m & G_SHIELD.allow) && t1 != 29 && t1 != 30) done += equip(r, 1, &G_SHIELD);   /* casters keep book/symbol */
    done += equip(r, 17, (m & G_PLATE.allow) ? &G_PLATE : &G_ROBE);
    done += equip(r, 18, &G_BRACERS);
    if (m & G_HELMET.allow) done += equip(r, 19, &G_HELMET);
    int r26 = inv(r, 26);                         /* only the best ring counts, so one is enough */
    if (!(r26 && mem[item(r26) + 4] == 42 && (int8_t)mem[item(r26) + 13] >= 3)) done += equip(r, 25, &G_RING);
    if (done) recalc_ac(r);
    return done;
}

/* --- every key ------------------------------------------------------------------- */
/* all the key-type items (type $26) in ITEM.DAT, the Tuning Fork and the Tooth included;
   the lock checks the key's value byte */
static const gear_t KEYS[] = {
    {0x0e, 0x01, 0, 0x30, 0x26, 1, 0},          /* Grey Key */
    {0x0f, 0x01, 0, 0x31, 0x26, 3, 0},          /* Copper Key */
    {0x1a, 0x01, 0, 0x5a, 0x26, 4, 0},          /* Dark Moon Key */
    {0x19, 0x01, 0, 0x59, 0x26, 5, 0},          /* Skull Key */
    {0x22, 0x01, 0, 0x40, 0x26, 6, 0},          /* Spider Key */
    {0x49, 0x01, 0, 0x68, 0x26, 7, 0},          /* Crimson Key */
    {0x39, 0x01, 0, 0x32, 0x26, 8, 0},          /* Bone Key */
    {0x3a, 0x01, 0, 0x32, 0x26, 9, 0},          /* Tuning Fork */
    {0x41, 0x01, 0, 0x33, 0x26, 10, 0},         /* Mantis Key */
    {0x46, 0x01, 0, 0x3c, 0x26, 11, 0},         /* Crystal Key */
    {0x47, 0x01, 0, 0x2f, 0x26, 12, 0},         /* Shell Key */
    {0x48, 0x01, 0, 0x3a, 0x26, 13, 0},         /* Tooth */
};
/* the portal stones (type $25); the portal checks the stone's value byte */
static const gear_t STONES[] = {
    {0x23, 0x01, 0x80, 0x3b, 0x25, 1, 0},       /* Stone Gem */
    {0x24, 0x01, 0x80, 0x3e, 0x25, 2, 0},       /* Stone Dagger */
    {0x25, 0x01, 0x80, 0x3f, 0x25, 3, 0},       /* Stone Sphere */
    {0x26, 0x01, 0x80, 0x41, 0x25, 4, 0},       /* Stone Cross */
    {0x27, 0x01, 0x80, 0x42, 0x25, 5, 0},       /* Stone Necklace */
};
/* the Eye of Talon (ITEM.DAT records 76 and 392; the second lies on level 11) */
static const gear_t TALON_EYE[] = {{0x45, 0x45, 0x80, 0x45, 0x2e, 1, 0}};
#define N_OF(a) (int)(sizeof a / sizeof a[0])

/* one of each item in set[] the party isn't already carrying (same type and value), into
   the first free backpack slots, member by member; keys are used up in their locks, so it
   can be run again */
static int give_set(const gear_t *set, int n)
{
    int done = 0;
    for (int k = 0; k < n; k++) {
        const gear_t *g = &set[k];
        int have = 0;
        for (int i = 0; i < 6 && !have; i++) {
            uint32_t r = rec(i);
            if (!in_party(r)) continue;
            for (int s = 0; s < 27; s++) {
                int it = inv(r, s); if (!it) continue;
                uint32_t a = item(it);
                if (mem[a + 4] == g->type && mem[a + 13] == g->value) { have = 1; break; }
            }
        }
        if (have) continue;
        for (int i = 0; i < 6; i++) {
            uint32_t r = rec(i); int p, it;
            if (!in_party(r) || (p = free_pack(r)) < 0) continue;
            if ((it = new_item(g))) { set_inv(r, p, it); done++; }
            break;
        }
    }
    return done;
}

int cheat_apply(int n)
{
    int done = 0;
    if ((n == CHEAT_GEAR || n == CHEAT_KEYS || n == CHEAT_STONES || n == CHEAT_TALON) && !items()) return 0;
    if (n == CHEAT_KEYS) return give_set(KEYS, N_OF(KEYS));
    if (n == CHEAT_STONES) return give_set(STONES, N_OF(STONES));
    if (n == CHEAT_TALON) return give_set(TALON_EYE, 1);
    for (int i = 0; i < 6; i++) {
        uint32_t r = rec(i);
        if (!in_party(r)) continue;
        int cls = mem[r + O_CLASS];
        int hp = hp_of(r);
        switch (n) {
        case CHEAT_HEAL:
            if (hp > 0 && hp < hpmax_of(r)) { mww(r + O_HP, (uint16_t)hpmax_of(r)); done++; }   /* the dead stay dead (raise them) */
            break;
        case CHEAT_STATS:
            for (int s = 0; s < 14; s += 2) {
                if (s == 2) continue;                                           /* exceptional strength below */
                if (mem[r + 0x0d + s] < 18) mem[r + 0x0d + s] = 18;
                if (mem[r + 0x0e + s] < 18) mem[r + 0x0e + s] = 18;
            }
            if (is_fighter(cls)) { mem[r + 0x0f] = 100; mem[r + 0x10] = 100; }
            done++;
            break;
        case CHEAT_MAXHP:
            if (hpmax_of(r) < 100) mww(r + O_HPMAX, 100);
            if (hp > 0) mww(r + O_HP, (uint16_t)hpmax_of(r));
            done++;
            break;
        case CHEAT_SPELLS:
            for (int s = 0; s < 160; s++) {
                int8_t v = (int8_t)mem[r + O_MSPELL + s];
                if (v < 0) { mem[r + O_MSPELL + s] = (uint8_t)(-v); done++; }
            }
            break;
        case CHEAT_BOOK:
            if (is_mage(cls)) { mwl(r + O_BOOK, mrl(r + O_BOOK) | 0x1fffffffu); done++; }
            break;
        case CHEAT_LEVEL:
            if (is_mage(cls) || is_cleric(cls)) {
                /* the game's slot tables (EOBII $30124 cleric, $30274 mage, levels 1-17): 6th-level
                   spells start at cleric 11 / mage 12; 13 gives two of them for both */
                for (int k = 0; k < n_classes(cls); k++) if (mem[r + O_LEVEL + k] < 13) mem[r + O_LEVEL + k] = 13;
                done++;
            }
            break;
        case CHEAT_GEAR:
            done += give_gear(r);
            break;
        default: break;
        }
    }
    return done;
}

/* every frame: the toggles */
void cheat_frame(void)
{
    if (!cheat_available()) return;
    for (int i = 0; i < 6; i++) {
        uint32_t r = rec(i);
        if (!in_party(r)) continue;
        int hp = hp_of(r), mx = hpmax_of(r);
        if (cheat_on[CHEAT_GODMODE] && hp > 0 && hp < mx) mww(r + O_HP, (uint16_t)mx);
        if (cheat_on[CHEAT_FOOD] && mem[r + O_FOOD] < 100) mem[r + O_FOOD] = 100;
        /* flags +$01: $02 poisoned, $04 paralyzed, $08 stoned (the game's cure spells bclr
           bits 1 and 2 of it, stoning bsets bit 3) */
        if (cheat_on[CHEAT_IMMUNE] && (mem[r + 1] & 0x0e)) mem[r + 1] &= (uint8_t)~0x0e;
    }
}

/* the party, for the menu: name, hp, hp max, food of member i (0 if not in the party) */
int cheat_member(int i, char *name, int *hp, int *hpmax, int *food)
{
    uint32_t r = rec(i);
    if (!in_party(r)) return 0;
    memcpy(name, mem + r + 2, 11); name[10] = 0;
    *hp = hp_of(r); *hpmax = hpmax_of(r); *food = mem[r + O_FOOD];
    return 1;
}
