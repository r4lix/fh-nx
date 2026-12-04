# fh-nx
<img width="1842" height="749" alt="image" src="https://github.com/user-attachments/assets/7206e8e3-b91e-4977-9908-d3e718b97cb4" />

Fear & Hunger (RPG Maker MV) running natively on the Nintendo Switch.

You need your own copy of the game (the PC version, 1.4.1).

## Disclaimer

This project was created **entirely with the help of AI coding tools**.

I am **not a developer**, so the code may contain bugs, security vulnerabilities, mistakes, or unfinished features. fh-nx is a personal project that I decided to share with others who may find it useful.

Use it at your own risk. I cannot guarantee support, stability, compatibility, security, or regular updates.

## Mods

Mods install the same way as on PC: copy the mod's `www` contents into a folder of its own in
`sdmc:/switch/fh-nx/mods/`, then hold **-** in game, tick it in the Mods tab and Apply.  
Translations go in
`sdmc:/switch/fh-nx/languages/<code>/` (`fr`, `de`...) and follow the **Language** setting (System tab).
Mods that replace the PC program (NW.js), such as FPS boosters, do not work. More in
[`docs/MODS.md`](docs/MODS.md). Tried another mod? Open an issue with what worked or not.

## Install

1. Download `fh-nx.nro` from the [latest release](https://github.com/r4lix/fh-nx/releases/latest) and copy it to
   `sdmc:/switch/fh-nx/fh-nx.nro`
2. Copy the game's `www` folder to `sdmc:/switch/fh-nx/www`.
3. Launch **Fear & Hunger** from the homebrew menu.

Hold **-** for 2 seconds in game for the menu: mods, controls, system settings (CPU clock, widescreen, performance overlay) and
a Debug tab for testing.

Saves are written to `sdmc:/switch/fh-nx/save`.


## Building

Needs devkitPro with FFmpeg for the intro movie (`dkp-pacman -S switch-ffmpeg`). Run `tools/get_switch_v8.sh` once (fetches the switch-v8 libraries), then `make -f Makefile.v8` in `host/`.

## Credits

- **Fear & Hunger** by Miro Haverinen (Happy Paintings). This port is unofficial and not affiliated with Happy
  Paintings: please buy the game.
