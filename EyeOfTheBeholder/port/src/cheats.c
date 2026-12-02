/* Cheats: change the party records in the game's memory.

   Party = 6 records of $F4 bytes at EOB2 data hunk 14 + $96C4 (found from the names in
   a RAM dump of the user's save, 2026-11-29). Record layout (Amiga EOB1):
     +$00 id  +$01 flags (bit 0 = in party)  +$02 name[11]
     +$0D str, strMax, strExt (18/xx), strExtMax, int, intMax, wis, wisMax, dex, dexMax,
          con, conMax, cha, chaMax                                   (bytes)
     +$1B hp (signed byte)  +$1C hpMax  +$1D AC  +$1E disabled slots  +$1F race/sex
     +$20 class  +$21 alignment  +$22 portrait  +$23 food (100 = full)
     +$24 level[3]  +$28 experience[3] (longs)  +$34 face pointer
     +$38 mage spell slots[30]  +$56 cleric spell slots[30]  (6 per spell level 1-5;
          spell number, negative = already cast, 0 = empty)
     +$74 mage spellbook (long, bit n-1 = mage spell n, 25 spells)
     +$78 inventory[27] (words)
   Checked against the save: Liam (mage) has slots 4,4 (Magic Missile) and 10 (Melf's
   Acid Arrow) and spellbook $26C = spells 3,4,6,7,10.

   Items: the game's copy of ITEM.DAT sits at data hunk + $A1BE, 448 records of 14 bytes:
     +0 unidentified name  +1 identified name  +2 flags (wands: low bits = charges)
     +3 icon  +4 type (ITEMTYPE.DAT)  +5 position  +6 block (word; -1 = free record,
     0 = carried)  +8 next  +$A prev (words)  +$C level  +$D value (magic bonus)
   Inventory slots (seen in the save): 0-1 hands, 2-15 backpack, 16 quiver, 17 armour,
   18 bracers, 19 helmet, 20 necklace, 21 boots, 22-24 belt, 25-26 rings. */
#include <string.h>
#include "amiga.h"
#include "cheats.h"

uint32_t eob_data_hunk(void);                   /* main.c */
#define PARTY_OFF 0x96c4u
#define REC       0xf4u

const char *cheat_name[CHEAT_COUNT] = {
    "Heal the party",
    "Infinite hit points",
    "Never hungry",
    "Boost stats to 18 (fighters 18/100)",
    "Raise max hit points to 100",
    "Restore cast spells",
    "Every mage spell in the spellbook",
    "Spellcasters to level 10 (all spell levels)",
    "Best armour, weapons and magic items",
    "Immune to poison, paralysis and stoning",
    "One of every key (into free backpack slots)",
    "Every portal stone",
};
const int cheat_is_toggle[CHEAT_COUNT] = {0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0};
int cheat_on[CHEAT_COUNT];

static uint32_t rec(int i)
{
    uint32_t d = eob_data_hunk();
    return d ? d + PARTY_OFF + (uint32_t)i * REC : 0;
}
static int in_party(uint32_t r) { return r && (mem[r + 1] & 1) && mem[r + 2]; }

int cheat_available(void) { return eob_data_hunk() != 0 && in_party(rec(0)); }

/* class number -> which classes it contains (index into level[]: order as the game's class names) */
static int is_fighter(int c) { return c == 0 || c == 1 || c == 2 || c == 6 || c == 7 || c == 8 || c == 9 || c == 12 || c == 13; }
static int is_mage(int c)    { return c == 3 || c == 8 || c == 9 || c == 10 || c == 12 || c == 14; }
static int is_cleric(int c)  { return c == 2 || c == 4 || c == 6 || c == 11 || c == 12 || c == 13 || c == 14; }
static int n_classes(int c)  { return c <= 5 ? 1 : (c == 9 || c == 12) ? 3 : 2; }

/* --- best gear ------------------------------------------------------------------ */
#define ITEMS_OFF 0xa1beu
#define N_ITEMS   500                           /* ITEMTYPE.DAT's 57 x 16 bytes follow */
#define RESERVE   10                            /* free records left for the game */

/* what the item types allow (ITEMTYPE.DAT byte 5): 1 fighter, 2 mage, 4 cleric, 8 thief.
   Per class, from the game's table at EOB1 $19296. */
static int class_mask(int c)
{
    static const uint8_t t[15] = {1, 1, 5, 2, 4, 8, 5, 9, 3, 11, 10, 12, 7, 5, 6};
    return c < 15 ? t[c] : 0;
}

/* copies of the best items in ITEM.DAT (record number there in the comment) */
typedef struct { uint8_t unid, idn, flags, icon, type, value, allow; } gear_t;
static const gear_t G_SEVERIOUS = {0x5a, 0x01, 0x80, 0x01, 0x01, 5, 0x09};   /* 349 long sword +5 */
static const gear_t G_FLICKA    = {0x58, 0x01, 0x80, 0x0c, 0x05, 5, 0x0b};   /* 336 dagger +5 */
static const gear_t G_MACE      = {0x23, 0x01, 0xc0, 0x04, 0x0b, 3, 0x0d};   /* 208 mace +3 */
static const gear_t G_PLATE     = {0x3f, 0x01, 0x00, 0x1a, 0x18, 0, 0x05};   /* 171 plate mail (AC 3; plain, so the ring counts) */
static const gear_t G_ROBE      = {0x03, 0x57, 0x80, 0x20, 0x29, 5, 0x0f};   /* 335 Robe of Defense */
static const gear_t G_SHIELD    = {0x53, 0x01, 0x80, 0x4a, 0x1b, 3, 0x0d};   /* 294 Drow shield +3 */
static const gear_t G_BRACERS   = {0x44, 0x01, 0x80, 0x48, 0x2b, 3, 0x0f};   /* 232 bracers +3 */
static const gear_t G_HELMET    = {0x1f, 0x01, 0x00, 0x14, 0x15, 0, 0x0d};   /* 350 helmet */
static const gear_t G_LUCK      = {0x38, 0x48, 0x80, 0x22, 0x2e, 1, 0x0f};   /* 225 Luck Stone Medallion */
static const gear_t G_BOOTS     = {0x4f, 0x01, 0x00, 0x47, 0x20, 0, 0x0f};   /* 265 Drow boots */
static const gear_t G_RING      = {0x13, 0x01, 0x80, 0x51, 0x2a, 3, 0x0f};   /* 129 ring of protection +3 */
static const gear_t G_FIREWAND  = {0x11, 0x5b, 0x94, 0x36, 0x30, 4, 0x02};   /* 390 Wand of Fireballs, 20 charges */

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
    return 1;                                     /* armour, bracers, helmet, necklace, boots */
}
static int inv(uint32_t r, int s) { return mrw(r + 0x78 + 2 * s); }
static void set_inv(uint32_t r, int s, int it) { mww(r + 0x78 + 2 * s, (uint16_t)it); }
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
static int has_item(uint32_t r, const gear_t *g)
{
    for (int s = 0; s < 27; s++) {
        int it = inv(r, s); if (!it) continue;
        uint32_t a = item(it);
        if (mem[a] == g->unid && mem[a + 4] == g->type) return 1;
    }
    return 0;
}

/* armour class as the game works it out (EOB1 code at $34B70, read 2026-11-30):
   10 + dexterity bonus; then armour (17), both hands (shields only) and bracers (18), each
   only if the class may use it and its type has no special property: + type AC - bonus.
   Rings count only when the armour has no magic bonus: minus the best ring's bonus.
   Helmets don't count. (The tail of the routine, spell effects, is left out; the game
   redoes it all whenever the inventory changes.) */
static int ac_item(uint32_t r, int s, int *val)
{
    uint32_t types = items() + N_ITEMS * 14;
    int it = inv(r, s); if (!it) return 0;
    uint32_t a = item(it), ty = types + mem[a + 4] * 16u;
    if (!(mem[ty + 5] & class_mask(mem[r + 0x20])) || (mem[ty + 15] & 0x7f)) return 0;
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
    mem[r + 0x1d] = (uint8_t)(int8_t)ac;
}

static int give_gear(uint32_t r)
{
    int cls = mem[r + 0x20], m = class_mask(cls), done = 0;
    const gear_t *w = (m & 9) ? &G_SEVERIOUS : (m & 2) ? &G_FLICKA : &G_MACE;
    /* a spellbook or holy symbol in the weapon hand moves to the other hand if it's free */
    int h0 = inv(r, 0);
    if (h0) { int t = mem[item(h0) + 4]; if ((t == 29 || t == 30) && !inv(r, 1)) { set_inv(r, 1, h0); set_inv(r, 0, 0); } }
    done += equip(r, 0, w);
    int h1 = inv(r, 1), t1 = h1 ? mem[item(h1) + 4] : -1;
    if ((m & G_SHIELD.allow) && t1 != 29 && t1 != 30) done += equip(r, 1, &G_SHIELD);   /* casters keep book/symbol */
    done += equip(r, 17, (m & G_PLATE.allow) ? &G_PLATE : &G_ROBE);
    done += equip(r, 18, &G_BRACERS);
    if (m & G_HELMET.allow) done += equip(r, 19, &G_HELMET);
    done += equip(r, 20, &G_LUCK);
    done += equip(r, 21, &G_BOOTS);
    int r26 = inv(r, 26);                         /* only the best ring counts, so one is enough */
    if (!(r26 && mem[item(r26) + 4] == 42 && (int8_t)mem[item(r26) + 13] >= 3)) done += equip(r, 25, &G_RING);
    if ((m & 2) && !has_item(r, &G_FIREWAND)) {
        int p = free_pack(r), it;
        if (p >= 0 && (it = new_item(&G_FIREWAND))) { set_inv(r, p, it); done++; }
    }
    if (done) recalc_ac(r);
    return done;
}

/* --- every key ------------------------------------------------------------------- */
/* all the key-type items (type $26) in ITEM.DAT; the lock checks the key's value byte */
static const gear_t KEYS[] = {
    {0x21, 0x01, 0, 0x30, 0x26, 1, 0},          /* Silver Key */
    {0x31, 0x01, 0, 0x31, 0x26, 2, 0},          /* Gold Key */
    {0x37, 0x01, 0, 0x32, 0x26, 3, 0},          /* Dwarven Key */
    {0x19, 0x01, 0, 0x33, 0x26, 4, 0},          /* Key */
    {0x10, 0x01, 0, 0x34, 0x26, 5, 0},          /* Skull Key */
    {0x4b, 0x01, 0, 0x35, 0x26, 6, 0},          /* Drow Key */
    {0x0d, 0x01, 0, 0x11, 0x26, 7, 0},          /* Jeweled Key */
    {0x4c, 0x01, 0, 0x18, 0x26, 8, 0},          /* Ruby Key */
};
/* the portal stones (type $25); the portal checks the stone's value byte. Stones aren't
   used up. (A second Stone Ring on level 12 has value 6, like the Scepter; this is the
   level 6 one.) */
static const gear_t STONES[] = {
    {0x54, 0x01, 0x80, 0x41, 0x25, 1, 0},       /* Stone Holy Symbol */
    {0x3e, 0x01, 0x80, 0x42, 0x25, 2, 0},       /* Stone Necklace */
    {0x55, 0x01, 0x80, 0x3f, 0x25, 3, 0},       /* Stone Orb */
    {0x33, 0x01, 0x80, 0x3e, 0x25, 4, 0},       /* Stone Dagger */
    {0x2d, 0x01, 0x80, 0x3c, 0x25, 5, 0},       /* Stone Medallion */
    {0x3b, 0x01, 0x80, 0x3d, 0x25, 6, 0},       /* Stone Scepter */
    {0x43, 0x01, 0x80, 0x40, 0x25, 7, 0},       /* Stone Ring */
};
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
    if ((n == CHEAT_GEAR || n == CHEAT_KEYS || n == CHEAT_STONES) && !items()) return 0;
    if (n == CHEAT_KEYS) return give_set(KEYS, N_OF(KEYS));
    if (n == CHEAT_STONES) return give_set(STONES, N_OF(STONES));
    for (int i = 0; i < 6; i++) {
        uint32_t r = rec(i);
        if (!in_party(r)) continue;
        int cls = mem[r + 0x20];
        int8_t hp = (int8_t)mem[r + 0x1b];
        switch (n) {
        case CHEAT_HEAL:
            if (hp > 0 && hp < mem[r + 0x1c]) { mem[r + 0x1b] = mem[r + 0x1c]; done++; }   /* the dead stay dead (raise them) */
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
            if (mem[r + 0x1c] < 100) mem[r + 0x1c] = 100;
            if (hp > 0) mem[r + 0x1b] = mem[r + 0x1c];
            done++;
            break;
        case CHEAT_SPELLS:
            for (int s = 0; s < 60; s++) {
                int8_t v = (int8_t)mem[r + 0x38 + s];
                if (v < 0) { mem[r + 0x38 + s] = (uint8_t)(-v); done++; }
            }
            break;
        case CHEAT_BOOK:
            if (is_mage(cls)) { mwl(r + 0x74, mrl(r + 0x74) | 0x01ffffffu); done++; }
            break;
        case CHEAT_LEVEL:
            if (is_mage(cls) || is_cleric(cls)) {
                for (int k = 0; k < n_classes(cls); k++) if (mem[r + 0x24 + k] < 10) mem[r + 0x24 + k] = 10;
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
        int8_t hp = (int8_t)mem[r + 0x1b];
        if (cheat_on[CHEAT_GODMODE] && hp > 0 && hp < mem[r + 0x1c]) mem[r + 0x1b] = mem[r + 0x1c];
        if (cheat_on[CHEAT_FOOD] && mem[r + 0x23] < 100) mem[r + 0x23] = 100;
        /* flags +$01: $02 poisoned, $04 paralyzed, $08 stoned (the cure spells in the game
           program, Data\eob2, bclr bits 1 and 2 of it; same as in Eye of the Beholder II) */
        if (cheat_on[CHEAT_IMMUNE] && (mem[r + 1] & 0x0e)) mem[r + 1] &= (uint8_t)~0x0e;
    }
}

/* the party, for the menu: name, hp, hp max, food of member i (0 if not in the party) */
int cheat_member(int i, char *name, int *hp, int *hpmax, int *food)
{
    uint32_t r = rec(i);
    if (!in_party(r)) return 0;
    memcpy(name, mem + r + 2, 11); name[10] = 0;
    *hp = (int8_t)mem[r + 0x1b]; *hpmax = mem[r + 0x1c]; *food = mem[r + 0x23];
    return 1;
}
