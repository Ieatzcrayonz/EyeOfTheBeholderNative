# Eye of the Beholder I & II: native Windows ports with a launcher

![The launcher](docs/launcher.jpg)

These ports run the Amiga versions of **Eye of the Beholder** (1990) and **Eye of the Beholder II: The Legend of Darkmoon** (1992) as native Windows programs. Each game runs on a built-in 68000/68020 emulator core (Musashi) with a small Amiga chip-set model and the game's WHDLoad slave, so it needs no WinUAE or RetroArch. A launcher with its own artwork starts either game.

**No game files or ROMs are included.** You need your own copies (see [What you need](#what-you-need)).

## Features

- Fullscreen, scaled 4:3 picture with optional smoothing. Alt+Enter or F11 switches fullscreen.
- **Live map overlay** (Tab): explored squares, doors, stairs and items, plus paraphrased clue-book notes (904 for EOB I, 1,089 for EOB II).
- **Pause menu** (Esc): Resume, Cheats, and Main Menu / Quit when started from the launcher.
- **Cheats menu** (Insert):
  - heal the party, infinite hit points, never hungry
  - stats to 18, 100 max hit points, restore spells, full spellbook, raise spellcasters' levels
  - best gear, immunity to poison/paralysis/stoning
  - every key, every portal stone, and in EOB II the Eye of Talon
- EOB II can import an EOB I party: copy the EOB I save, `EOBDATA.SAV`, into EOB II's `Data` folder.

## What you need

### 1. The WHDLoad installs of both games

Get these from [whdload.de](https://www.whdload.de/) and install them from your original disks, or use an existing WHDLoad install of the games you own. From each install you need its **slave** and its **`data` folder**:

| Game | Slave | Version | Size | CRC32 |
|---|---|---|---|---|
| Eye of the Beholder | `EyeOfTheBeholder.Slave` | 1.5 (20.04.2006), by CFou! | 4,872 bytes | `9C0D21D9` |
| Eye of the Beholder II | `EyeOfTheBeholder2.Slave` | 1.1 (17.03.2005), by C-Fou! and Wepl | 4,688 bytes | `CDA4F6DA` |

The ports patch the slaves in memory at fixed offsets, so use these exact versions.

The `data` folders contain the game program and level files. EOB I's has `EOB1`, `eob`, `eob2`, `LEVEL1.MAZ` and others; EOB II's has `EOBII`, `LEVEL1.INF` and others.

### 2. Kickstart ROMs, named as WHDLoad expects

These come from Amiga Forever, or from a dump of your own Amiga:

| Game | File | Kickstart | Size | CRC32 |
|---|---|---|---|---|
| Eye of the Beholder | `kick34005.A500` | 1.3 (34.005), A500 | 262,144 bytes | `C4F0F55F` |
| Eye of the Beholder II | `kick40068.A1200` | 3.1 (40.068), A1200 | 524,288 bytes | `1483A091` |

Use plain, unencrypted ROM images. A `.rom` file from Amiga Forever just needs renaming.

## Installing (ready-built, from the `Play` folder)

1. Copy the `Play` folder anywhere you like.
2. Put the files in like this:

```
Play\
  eoblauncher.exe          <- start this
  games\EOB1\
    eyeofthebeholder.exe
    EyeOfTheBeholder.Slave   <- add
    kick34005.A500           <- add
    Data\                    <- add: the contents of EOB I's WHDLoad "data" folder
  games\EOB2\
    eyeofthebeholder2.exe
    EyeOfTheBeholder2.Slave  <- add
    kick40068.A1200          <- add
    Data\                    <- add: the contents of EOB II's WHDLoad "data" folder
```

3. Run `eoblauncher.exe`. If a game's files are missing, the launcher says so instead of starting it.

Saves are written to each game's `Data` folder, as on the Amiga.

To keep the games somewhere else, edit `launcher.ini` next to the launcher. The launcher writes this file on first run. Its `eob1=` and `eob2=` lines take full paths, or paths relative to the launcher.

## Building from source

Builds run on Windows with:
- MSYS2's MinGW-w64 gcc and SDL2 (`/c/msys64/mingw64`)
- LLVM clang, for the headless test build only
- Python 3 with Pillow

```
sh EOBLauncher/build.sh
sh EyeOfTheBeholder/port/build.sh
sh EyeOfTheBeholder2/port/build.sh
```

- Put each game's slave and Kickstart in its `port/original/` folder, and its data in `EyeOfTheBeholder/Data` or `EyeOfTheBeholder2/Data`. The build copies them into `port/build/`.
- The map overlay data, `eobmap.dat`, is generated from `EOB Map Overlay/` and `EOB2 Map Overlay/`. These folders hold the level maps and the note files.
- `HANDOFF.md` in each port explains how it works: memory layout, party records, the slave patches, and the cheat details.

## Layout

| Folder | What |
|---|---|
| `Play/` | Ready-built launcher and both games (game files not included) |
| `EOBLauncher/` | Launcher source, asset generator, artwork |
| `EyeOfTheBeholder/port/` | EOB I port: `src/` emulator + frontend, `ref/musashi/` CPU core |
| `EyeOfTheBeholder2/port/` | EOB II port, same structure (68EC020) |
| `EOB Map Overlay/`, `EOB2 Map Overlay/` | Map extraction tools, level maps, map notes |

## Credits

- **Eye of the Beholder I & II** © 1990–1992 Westwood Associates / SSI. This project contains none of their game data.
- WHDLoad by Wepl and others; the game slaves by CFou! and Wepl.
- Musashi 68000 emulator core by Karl Stenerud, under its own licence (see the headers in `ref/musashi`). It includes SoftFloat by John R. Hauser.
- The map notes are paraphrased from the official clue books, not copied.
- Launcher artwork: Ieatzcrayonz.
