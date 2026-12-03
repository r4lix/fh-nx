# fh-nx
<img width="1842" height="749" alt="image" src="https://github.com/user-attachments/assets/7206e8e3-b91e-4977-9908-d3e718b97cb4" />

Fear & Hunger (RPG Maker MV) running natively on the Nintendo Switch.

**No game content is included.** You need your own copy of the game (the PC version, 1.4.1).

## Disclaimer

This project was created **entirely with the help of AI coding tools**.

I am **not a developer**, so the code may contain bugs, security vulnerabilities, mistakes, or unfinished features. fh-nx is a personal project that I decided to share with others who may find it useful.

Use it at your own risk. I cannot guarantee support, stability, compatibility, security, or regular updates.


## What's new in 1.1.2

- **Fixed the grey screen at startup** on consoles without a clock manager (#5). The clock-manager check of 1.1.1 asked sm in the
  wrong protocol, which closed the game's connection to it: graphics never started. The boot log now also names each graphics
  startup step.
- **CPU clock: Off.** A new choice in the menu (hold **-**, System tab): the game never touches the clocks and opens no clock
  service at all, for a sys-clk / Horizon OC profile or anything else that manages them.
- **Widescreen now uses the PC Widescreen Mod** (1280x720) installed as a mod: the System tab's Widescreen button switches it
  on and off, and says so when the mod is missing (setup: `docs/MODS.md`). The port's own 1110x624 mode is gone.
  Tested on a Switch Lite: title, character select, intro video, the character intro and its choices, the save prompt,
  the game-mode choice, the first map with its ambiance lines, and switching it on and off from the menu.
- **The intro video plays straight from the game's `intro.webm`** (FFmpeg on the Switch): no more conversion on a PC.
- **The release is just `fh-nx.nro`:** the port's scripts are built into it. A `js` folder left in `sdmc:/switch/fh-nx/` by an
  earlier release is no longer used and can be deleted.
- **The intro video can be skipped** with A, B or + (the PC game cannot skip it).
- **Apply in the menu asks first:** it restarts the game (back to the title, unsaved progress lost), so a box now says so
  and waits for Restart now; Cancel or B keeps the changes staged.
- Dialog boxes, choices and ambiance (gab) lines behave as on PC again: the port no longer moves centred boxes away from the
  player, moves choices, or hides gab lines while a dialog box is open.
- Widescreen: ambiance (gab) lines sit in the bottom strip of the 720-pixel screen, as they do on the original 624-pixel one,
  instead of over the first line of an open dialog box. In battle they sit right above the command window, as in 4:3.

## What's new in 1.1.1

- **New V8 engine (JIT).** The main `fh-nx.nro` now runs the game on V8 15 with full JIT instead of QuickJS: about 1.5-2x faster script execution.
- **Performance work.** Auto CPU clock (new default: stock clock, steps up only when frames run short), faster light-mask fills, camera-only sprite updates, a tilemap paint cache and a cheaper sort. On a Switch Lite at stock clock the big maps run 11-27% faster per frame (see `docs/perf-headroom.md`).
- **Stability.** The game can restart without running out of memory, a hung session end no longer ignores HOME, MV errors show on screen instead of freezing, and a message appears if V8 is started from the album with too little memory (hold R).
- Many bugs fixed.

## Install

1. Download `fh-nx.nro` from the [latest release](https://github.com/r4lix/fh-nx/releases/latest) and copy it to
   `sdmc:/switch/fh-nx/fh-nx.nro` (create the `fh-nx` folder). It is the whole port: nothing else to install.
2. Copy the game's `www` folder (the one holding `js`, `img`, `audio`, `data`...) to `sdmc:/switch/fh-nx/www`.
3. Launch **Fear & Hunger** from the homebrew menu. For full speed, open the homebrew menu through a game (hold **R** while
   starting any game): the game then runs with V8's JIT. Opened from the album it still works, just slower.
4. Optional: mods, such as the PC Widescreen Mod (1280x720). See [`docs/MODS.md`](docs/MODS.md) for the mods tested on a Switch,
   where to get them and how to install them. Without mods the game is the original 4:3.

Hold **-** for 2 seconds in game for the menu: mods, controls, system settings (CPU clock, widescreen, performance overlay) and
a Debug tab for testing.

Saves are written to `sdmc:/switch/fh-nx/save`.


## Building

Needs devkitPro with FFmpeg for the intro movie (`dkp-pacman -S switch-ffmpeg`). Run `tools/get_switch_v8.sh` once (fetches the switch-v8 libraries), then `make -f Makefile.v8` in `host/`. Notes on the V8 port:
`docs/engine-alternatives.md`.
