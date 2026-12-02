# Eye of the Beholder II (Amiga, 1992) native port: handoff

Made from the EOB1 port (`E:\Amiga\EyeOfTheBeholder\port`, see its HANDOFF-full.md for the engine, input, picture modes, menus and the debug env vars; they are the same here, with `eob2_headless.exe` in place of `eob_headless.exe`).

## Status (2026-11-30)
- Boots Kickstart 3.1, plays the whole intro, reaches the main menu, and loads the user's save "Undead Guard" (level 2). Ran 12000 frames in game headless with no crash.
- Live map overlay (Tab) works in the window build, on level 2 (`analysis/mapshot.png`). Cheats rebuilt for EOB2's records; the best-gear cheat was checked in Nicky's inventory (`analysis/gear_nicky.png`).
- User played it (2026-11-30): EOB1 party transfer and saving work.
- **Clue book notes done (2026-11-30):** 1089 notes for all 16 levels (`E:\Amiga\EOB2 Map Overlay\notes\levelN.json`, written by `tools\notes_lN.py`; capture `analysis/mapnotes.png`). MAXN in mapov.c raised to 200 (level 11 has 147).

## Build / run
- `sh build.sh` builds `build\eyeofthebeholder2.exe` (SDL2) and `build\eob2_headless.exe`. It needs `original\EyeOfTheBeholder2.Slave` and `original\kick40068.A1200` (the user's own ROM, from `D:\Amiga\roms\amiga-data\_BootWHD\Devs\Kickstarts`) and `..\Data`. It runs `E:\Amiga\EOB2 Map Overlay\tools\gen_mapdata.py` to make `build\eobmap.dat`.
- Musashi is built with `-DM68K_EMULATE_EC020=1` etc. The CPU is a 68EC020 (24-bit bus), as in the A1200.
- Saves live in `build\Data\EOBDATAn.SAV` + `LEVELS.TMP`. The user's three RetroArch saves (Nick Woods, Temple, Undead Guard) were copied there from `E:\RetroArch-Win64\saves\PUAE 2021\WHDSaves\EyeOfTheBeholderII(LegendOfDarkmoon)`.
- Display settings: `build\eyeofthebeholder2.cfg`, first copied from EOB1's (fullscreen, picture 2, smooth).
- Test input to load "Undead Guard" (3rd slot): `EOB_INPUT="1700:B,1706:b,2100:k44,2200:k4d,2220:k4d,2240:k44"`. Menu at ~2000, in game at ~2600. Keys: cursor keys move/strafe, keypad 7/9 ($3D/$3F) turn.

## How it boots (src/main.c)
- Slave: CFou/Wepl v1.1 (2005), WHDLoad, BaseMem $80000 (512K chip), ExpMem $100000, kick "40068.a1200" (CRC $9FF5) or a4000, no DBGSEG tag.
- WHDLoad would relocate the ROM into ExpMem with the .RTB file. We put **ws_ExpMem = $F80000** (the ROM's own address) and write **ws_kickcrc = $9FF5** at slave+$30 (otherwise the slave picks the A4000 patch list).
- The slave puts fast RAM at ExpMem+$80000 = $1000000, beyond 24 bits. **Slave patch:** at slave $2E6, `adda.l #$80000,a0` becomes `suba.l`, so fast RAM is $F00000-$F7FFFF.
- ATTNFLAGS = 3 (68010|68020). DENISEID ($DFF07C) reads $FFFF (OCS Denise), so graphics.library stays OCS.
- New resload calls: DiskLoad ($28, files `Disk.N`, not used so far) and CRC16 ($30).
- The game is `Data\EOBII` (overlay executable, 50 root hunks). It is found in fast RAM by 16 bytes of its first code hunk (file offset $124); the seglist is then walked to BSS hunk 23 ($9534 bytes). Rescanned every 50 frames when lost.
- The EOB1 GetMsg hook (KS 1.3 bug) is not needed or used here.

## Game RAM (BSS hunk 23)
| Offset | What |
|---|---|
| +$1BDC | wall array, 1024 squares x **10** bytes (first 4 = N E S W, as LEVELn.MAZ) |
| +$46A4 | party records, 6 x $15A bytes (layout in cheats.c) |
| +$4EC0 | level (word) |
| +$4EC4 | square y*32+x |
| +$4EC6 | facing 0-3 |
| +$63A2 | item table, 600 x 14 bytes, then ITEMTYPE (64 x 16) |

EOB2 records vs EOB1: hp and hpMax are words (+$1C/+$1E), class +$23, food +$26, spell slots 10 per level (80 mage at +$3A, 80 cleric at +$8A), spellbook +$DA (29 mage spells), inventory +$DE. Item class bits add 16 paladin and 32 ranger (game table at EOBII file $356CC).

## Map data (E:\Amiga\EOB2 Map Overlay)
- `tools\extract.py` (EOB2 version) -> `maps\levelN.json` for 16 levels. Formats are in its docstring: wall sets with 13-byte names, trigger table at the end of the .INF, script base found by search, level change `EC E5 level sub block dir`.
- Several levels share a MAZ (6 uses level5.maz, 14 level12, 15 level14, 16 level15). Level 5 has many unmapped wall values (it may be an unused or odd level; check in play).
- Level 5 borrows wall values it leaves out from level 6 (same MAZ); the extractor does this for any levels that share a MAZ.
- Game level -> clue book: 1-3 Catacomb 1-3 (catacomb 4 is the west part of level 3, notes "C4-"), 4 Forest (its sublevel is on level 1, "F5-F7"), 5 Temple 1, 6 Temple 2 (temple 1's sublevel 1 is on level 6, "T1-"), 7-9 Silver Tower 1-3, 10-13 Azure Tower 1-4, 14 Frost Giant Prison (shares azure 3's MAZ; azure 3 notes 44-53 are on both 12 and 14), 15-16 Crimson Tower 1-2.
- Notes tools: `tools\matchmap.py <page> <half> <out> [crop] [levels]` finds the level and offset of a clue book map and writes it with game x,y in every cell (`FORCE=level,x,y` labels all cells); `tools\ascii.py N` prints a level as text; `tools\render_levels.py` draws all levels; `tools\checknotes.py N` lists notes on solid squares. Sublevel insets are drawn apart from their real place, so each was placed by its stairs/items/triggers (see each notes_lN.py docstring). Azure 3 locations 50/51 aren't on any map and have no note.

## Next
1. Check the notes in play, especially sublevel placements and levels 11-15 (dense maps, a few positions may be a square off).
2. Stairs/level changes on the live map; sound over long play.
3. "Transfer EOB 1 party" works: it reads `Data\EOBDATA.SAV`, the EOB1 port's save file name. On 2026-11-30 a copy of `E:\Amiga\EyeOfTheBeholder\port\build\Data\EOBDATA.SAV` was put in `build\Data`; the picker lists the 6 characters (`analysis/transfer_sheet.png`). To refresh it, copy the file again.

- Cheat 11 "One of every key" (2026-11-30): KEYS[] in cheats.c, every type-$26 item in ITEM.DAT (the lock checks the value byte). Gives one of each key the party is not carrying, into the first free backpack slots; keys are used up in locks, so it can be run again. Tested headless on the save: EOB1 gave 7 of 8, EOB2 gave 11 of 12, and a second run gave 0. Number keys reach cheats 1-10 only, so it is chosen with the mouse or Up/Down.
- Cheat 12 "Every portal stone" (2026-11-30): STONES[] in cheats.c, the type-$25 items (EOB1 7, EOB2 5), given the same way as the keys (give_set). Headless on the save: EOB1 gave 4 (3 already carried), EOB2 gave 5; a second run gave 0.
- Cheat 13 "Eye of Talon" (2026-11-30): TALON_EYE[] in cheats.c, copy of ITEM.DAT record 76/392 (type $2E, value 1), given with give_set. Headless: gave 1, a second run 0.
