# Eye of the Beholder (Amiga) native port: short handoff

Full details, history and fixes: `HANDOFF-full.md`.

## Status (2026-11-29)
Playable in the window build (user created a party and played). Has a live map overlay, clue book notes for all 12 levels, cheats, and an Esc pause menu.

## Build / run
- `sh build.sh` builds `build\eyeofthebeholder.exe` (SDL2, MSYS2 gcc) and `build\eob_headless.exe` (clang). It needs `EyeOfTheBeholder.Slave`, `kick34005.A500` and `Data\`, and it runs `gen_mapdata.py` to make `eobmap.dat`.
- The engine is the Ruff 'n' Tumble port (Musashi 68000 + OCS model) with 16 MB flat memory. CFou's WHDLoad slave boots Kickstart 1.3, with ws_ExpMem set to $FC0000 so no relocation is needed.

## Keys
- **Mouse:** click the window to capture it, F12 releases it.
- **Tab:** map. While it's open: F = explored only, N = notes, I = items.
- **Esc:** pause menu (Resume / Cheats / Exit to Windows). **Insert:** cheats.
- **Other host keys:** F11 fullscreen, PgUp picture, PgDn scaling, End fast-forward.

## Key sources
- `src/main.c`: resload stub; game state (`eob_party`, `eob_maze`, `eob_data_hunk`).
- `src/mapov.c`: the map overlay, plus the `ui_*` drawing helpers.
- `src/menus.c`: pause and cheats menus.
- `src/cheats.c`: cheats. The party record layout is in its header comment.
- `src/fe_sdl.c`: SDL frontend; `menus_modal` pauses the game.

## Game RAM
EOB2's seglist comes from the WHDLTAG_DBGSEG_SET tag. Offsets in data hunk 14:

| Offset | What |
|---|---|
| +$9C7C | level |
| +$9C7E | square (y*32+x) |
| +$9C80 | facing |
| +$C7B0 | pointer to the wall array |
| +$96C4 | party records, 6 x $F4 bytes |

## Map data
`E:\Amiga\EOB Map Overlay`: `tools\extract.py` and `gen_mapdata.py`; notes in `notes\levelN.json` (904 notes); viewer at `maps\eob1_maps.html`.

## Gotchas
- `\n` written through a heredoc turns into a real newline. Use the Edit tool.
- SDL2.dll can't be copied while the game is running. The build ignores that.

## Not yet tested in real play
- The pause menu (paused loop, mouse clicks, Exit to Windows)
- Map level switching on stairs
- Door updates on the map
- Explored mode (F)
- Saving and loading over many sessions

## Next ideas
- Centre the picture if anything sits off.
- Fix whatever the user reports from play.

- Cheat 11 "One of every key" (2026-11-30): KEYS[] in cheats.c, every type-$26 item in ITEM.DAT (the lock checks the value byte). Gives one of each key the party is not carrying, into the first free backpack slots; keys are used up in locks, so it can be run again. Tested headless on the save: EOB1 gave 7 of 8, EOB2 gave 11 of 12, and a second run gave 0. Number keys reach cheats 1-10 only, so it is chosen with the mouse or Up/Down.
- Cheat 12 "Every portal stone" (2026-11-30): STONES[] in cheats.c, the type-$25 items (EOB1 7, EOB2 5), given the same way as the keys (give_set). Headless on the save: EOB1 gave 4 (3 already carried), EOB2 gave 5; a second run gave 0.
