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
with an empty file `js/use_sd_js` next to them: the NRO then runs those instead, so they can be edited without rebuilding
(the `tools/dev_*.sh` uploads do this).

## SD layout

```
sdmc:/switch/fh-nx/
  fh-nx.nro            the whole port (its scripts are built in)
  www/                 the game (MV "www" folder)
  mods/<id>/           one folder per mod
  mods.ini             which mods are enabled
  log.txt              last run's log
```

## Mods

Hold **−** for two seconds to open the mods menu (D-pad/stick or touch, A toggles, Apply restarts the game). A mod is a folder in `mods/` with a `mod.json`:

```json
{
  "name": "Widescreen 16:9 (1280x720)",
  "version": "1.0",
  "description": "...",
  "plugins": [ { "name": "fullscreen" } ],
  "plugin_params": [ { "plugin": "TerraxLighting", "params": { "Screensize X": "1280" } } ]
}
```

Everything else in the folder mirrors the game's `www` tree (`img/`, `audio/`, `data/`, `js/plugins/`) and shadows the original files. Later mods win. Images and audio can be plain `.png` / `.ogg`; they are wrapped into MV's encrypted format on the fly using the key in `System.json`. `plugins` are appended to the plugin list and loaded from `js/plugins/`; `plugin_params` override the parameters of plugins already in `plugins.js`.

## Widescreen

Widescreen is the PC [Fear and Hunger **Widescreen Mod**](https://www.nexusmods.com/fearandhunger/mods/9) by yungrakin on
Nexus Mods (1280x720, the Switch's own resolution), installed as a mod. It is not included with the port: its files are
the game's own art, edited to 16:9, and its page gives no permission to share them. Download it from its page (free Nexus
account). Credits, from the mod's page: the mod by yungrakin, its fullscreen script by BearTiger, the enemy position
shifting by LadyBaskerville.

1. Download the mod and extract it on a PC. It holds a `www` folder.
2. Copy the contents of that `www` folder (`img/` and `js/plugins/`) to `sdmc:/switch/fh-nx/mods/widescreen-1280/`.
   Leave out its `js/plugins.js` (not needed) and its `js/plugins/FilterController.js`: that one is the game's own with a
   stray line (`setfilter 0 0 0 0`) that stops it from loading, and with it the game's screen filter effects.
3. Add the two files from [`extras/widescreen-mod/`](../extras/widescreen-mod) of this repository to the same folder:
   `mod.json` (names the mod for the menu and puts ambiance lines where they are in 4:3) and
   `js/plugins/CenterCharacterSelect.js` (centres the character select portraits and the intro characters).
   Already set up before 1.1.2? Replace your `mod.json` with the new one.
4. In game, hold **−** > System > **Widescreen**, then Apply (the game restarts). Without the mod installed the button says
   so and stays off.

The folder should end up like this:

```
sdmc:/switch/fh-nx/mods/widescreen-1280/
  mod.json
  img/...                        from the mod
  js/plugins/fullscreen.js       from the mod
  js/plugins/ShiftEnemies.js     from the mod
  js/plugins/CenterCharacterSelect.js
```

Tested on a Switch Lite with this setup: title screen, character select (portraits centred), intro video, the character
intro with its choices, the "Save your character info" prompt, the game-mode choice, the first map and a battle with
ambiance lines where they are in 4:3, and the menu's Widescreen switch with Apply (restart into and out of 1280x720).

## Intro video

The game's own `www/movies/intro.webm` (VP9 + Opus) plays as it is: the host decodes it with FFmpeg (`host/src/video.c`), at
the movie's 25 fps while the game keeps 60. Nothing to convert.

Older setups may still have a converted `intro.fhv` (JPEG frames + Ogg Vorbis, from `tools/transcode_video.py`); it is only used
when there is no `.webm`.

## Building

Needs devkitPro (`switch-dev`, libnx, the Switch portlibs: mesa/`libdrm_nouveau`, `libvorbis`) and a [quickjs-ng](https://github.com/quickjs-ng/quickjs) checkout.

```sh
cd host
make QJS=/path/to/quickjs-ng -j4      # -> host/build/fh-nx.nro
```

`host/icon.jpg` is the NRO icon (rebuild requires deleting `host/build/fh-nx.nro`, make does not track it).

### PC tests

The same JS layer runs on a PC against a real `www/` folder, with a stub GL, which is how most of the work was done:

```sh
make boot-test SECONDS=30                       # run the game headless for 30 s
make boot-test SECONDS=30 EXTRA=tests/foo.js    # plus a probe script
FH_MODS=/path/to/mods FH_MODS_INI=/path/to/mods.ini make boot-test
```

`tests/` has the checks (canvas conformance, map benchmarks, mod VFS tests); `tools/dev_run.sh` and friends drive a console over FTP and nxlink.

## Performance

At stock clocks on a Switch Lite the teleport survey of 17 maps stays above 30 fps (worst map about 33 ms per frame). Big lit maps are the tightest. Overclocking is the user's choice and is not required.

## Tools

- `tools/fh_manifest.py`: inventory, hash and verify a `www/` folder; can decrypt assets for inspection.
- `tools/package_sd.sh <www>`: builds a copy-to-SD folder including the game, for testing on another console.
- `tools/transcode_video.py`: WebM to `.fhv` (not needed any more: the WebM plays directly).
