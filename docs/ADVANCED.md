# fh-nx: advanced notes

## How it works

The Switch has no browser, so fh-nx is a native host that runs the game's own RPG Maker MV JavaScript:

- **QuickJS-ng** runs `rpg_*.js` and the plugins unmodified, except for a set of performance patches applied at load time in `host/js/boot.js` (numbered 0 to 14 in the comments).
- `host/js/env.js` is the browser shim: `window`, `document`, XHR, `Image`, Web Audio, gamepad.
- **WebGL1** is mapped onto GLES2 (`host/src/js_gl.c`). The logical game size comes from `Graphics.width/height`, letterboxed to 1280x720.
- **Canvas2D** is a software implementation (`host/src/js_canvas.c`) with the composite modes, gradients, `getImageData`, blur and tone adjustment that MV and its plugins use.
- Audio is decoded with libvorbis and mixed in software (`host/src/audio_*.c`).
- Sound, images and fonts are read from `sdmc:/switch/fh-nx/www` through a layered virtual file system (`src/vfs`) so that mods can override any file.

`env.js` and `boot.js` are built into the NRO (`host/src/js_embed.S`). For development, put them in `sdmc:/switch/fh-nx/js/`
with an empty file `js/use_sd_js` next to them: the NRO then runs those instead, so they can be edited without rebuilding.

## SD layout

```
sdmc:/switch/fh-nx/
  fh-nx.nro            the whole port (its scripts are built in)
  www/                 the game (MV "www" folder)
  mods/<id>/           one folder per mod
  languages/<code>/    a translation (fr, de...), its 16:9 pictures in languages/<code>/widescreen/
  mods.ini             which mods are enabled
  log.txt              last run's log
```

## Mods

Mods tested on a Switch, where to get them and what each needs: [`docs/MODS.md`](MODS.md).

Hold **−** for two seconds to open the mods menu (D-pad/stick or touch, A toggles, Apply restarts the game). A mod is a folder
in `mods/` holding the mod's files the way they sit in the game's `www` folder (`img/`, `audio/`, `data/`, `js/plugins/`...),
as on PC. There is no description file: the menu shows the folder name.

- Files shadow the game's own. Later mods win. Images and audio can be plain `.png` / `.ogg`; they are wrapped into MV's
  encrypted format on the fly using the key in `System.json`.
- A mod's `js/plugins.js` is not used in place of the game's: it is compared with it. Plugins the game does not have are
  added, changed parameters and on/off states of the game's plugins are applied. So mods that each ship a full
  `plugins.js` (a widescreen mod and a translation) work together.
- A mod without a `plugins.js` gets every plugin file in its `js/plugins/` that the game does not list added, switched on.
  With one, a file it does not list does not run, as on PC; the port's own plugins (`@author fh-nx`) are the exception.
- A mod with files in `data/` is marked **(saves)** in the menu: toggling it can break existing saves.

Translations go in `languages/<code>/` (`fr`, `de`...) the same way, and pictures made for the Widescreen Mod in
`languages/<code>/widescreen/`. The **Language** setting (System tab) switches them: **Auto** follows the console's language.

## Widescreen

Widescreen is the PC Widescreen Mod (1280x720) installed as a mod: setup in [`docs/MODS.md`](MODS.md#widescreen-mod).

## Intro video

The game's own `www/movies/intro.webm` (VP9 + Opus) plays as it is: the host decodes it with FFmpeg (`host/src/video.c`), at
the movie's 25 fps while the game keeps 60. Nothing to convert.


## Building

Needs devkitPro (`switch-dev`, libnx, the Switch portlibs: mesa / `libdrm_nouveau`, and FFmpeg for the intro movie:
`dkp-pacman -S switch-ffmpeg`).

```sh
tools/get_switch_v8.sh          # once: fetches the switch-v8 libraries (V8 15 with JIT)
cd host
make -f Makefile.v8             # -> host/build_v8/fh-nx.nro
```

`env.js` and `boot.js` are built into the NRO, so a change to them needs a rebuild (or `js/use_sd_js`, see above).
`host/src/gl_consts.inc` comes from `tools/gen_gl_consts.py`.

### PC tests

`make test` builds and runs the C++ unit tests (JSON, file overlay and mod manager, menu model and languages, the ImGui
menu drawn headless) with g++ on a PC.

## Performance

At stock clocks on a Switch Lite the teleport survey of 17 maps stays above 30 fps (worst map about 33 ms per frame). Big lit
maps are the tightest. Overclocking is the user's choice and is not required.
