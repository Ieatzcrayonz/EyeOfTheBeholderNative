/* cheats: party record changes (cheats.c) */
#ifndef CHEATS_H
#define CHEATS_H
enum { CHEAT_HEAL, CHEAT_GODMODE, CHEAT_FOOD, CHEAT_STATS, CHEAT_MAXHP, CHEAT_SPELLS, CHEAT_BOOK, CHEAT_LEVEL, CHEAT_GEAR, CHEAT_IMMUNE, CHEAT_KEYS, CHEAT_STONES, CHEAT_TALON, CHEAT_COUNT };
extern const char *cheat_name[CHEAT_COUNT];
extern const int cheat_is_toggle[CHEAT_COUNT];
extern int cheat_on[CHEAT_COUNT];
int  cheat_available(void);          /* the game is running with a party */
int  cheat_apply(int n);             /* one-shot cheat n; returns how many things it changed */
void cheat_frame(void);              /* call every frame: applies the switched-on toggles */
int  cheat_member(int i, char *name, int *hp, int *hpmax, int *food);
#endif
