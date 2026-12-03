# fh-nx
<img width="1842" height="749" alt="image" src="https://github.com/user-attachments/assets/7206e8e3-b91e-4977-9908-d3e718b97cb4" />

Fear & Hunger (RPG Maker MV) running natively on the Nintendo Switch.

**No game content is included.** You need your own copy of the game (the PC version, 1.4.1).

## Disclaimer

This project was created **entirely with the help of AI coding tools**.

I am **not a developer**, so the code may contain bugs, security vulnerabilities, mistakes, or unfinished features. fh-nx is a personal project that I decided to share with others who may find it useful.

Use it at your own risk. I cannot guarantee support, stability, compatibility, security, or regular updates.

## Mods

PC mods for Fear & Hunger work through the port's mod support: put each one in its own folder in `sdmc:/switch/fh-nx/mods/`,
then switch it on in the menu (hold **-**, Mods tab, Apply). Translations follow the menu's **Language** setting (System tab),
which by default matches the console's language.

[`docs/MODS.md`](docs/MODS.md) lists the mods tested on a Switch, where to get them and any extra file they need from this repository.

| Mod | Status |
|---|---|
| [Widescreen Mod](https://www.nexusmods.com/fearandhunger/mods/9) by yungrakin (16:9, 1280x720) | Works, [setup](docs/MODS.md#widescreen-mod) |

Tried another mod? Open an issue with what worked or not, and it will be added to the list.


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
