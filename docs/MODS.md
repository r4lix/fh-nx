# Mods tested with fh-nx

PC mods for Fear & Hunger can run on the Switch through the port's mod support. No mod is included with the port: get each
one from its own page, which is also where its author gets the credit. This page lists the mods tested on a Switch, and the
extra files the port needs for each.

## Tested mods

| Mod | Author | Get it | Status | Extra files from this repository | Notes |
|---|---|---|---|---|---|
| [Widescreen 16:9 (1280x720)](#widescreen-mod) | yungrakin | [Nexus Mods](https://www.nexusmods.com/fearandhunger/mods/9) | Works (fh-nx 1.1.2, Switch Lite) | `extras/widescreen-mod/`: `mod.json`, `js/plugins/CenterCharacterSelect.js` | Leave out its `FilterController.js` |

Status: **Works** = played on a Switch with no problem found. **Partly** = works with the problems listed. **Broken** = does
not work on the port (yet).

## Installing a mod

1. Make a folder for it in `sdmc:/switch/fh-nx/mods/`, for example `mods/my-mod/`.
2. Copy the mod's files into it the way they sit in the game's `www` folder (`img/`, `audio/`, `data/`, `js/plugins/`...).
   The originals in `sdmc:/switch/fh-nx/www` stay untouched: the mod's files are used in their place while it is on.
3. Add a `mod.json`. The table above says when this repository has one ready for a mod. Otherwise write one: the smallest is
   `{ "name": "My mod" }`. A mod that adds plugins lists them, e.g. `"plugins": [ { "name": "MyPlugin" } ]` for
   `js/plugins/MyPlugin.js`. Do not copy the mod's own `js/plugins.js`: the port reads plugin lists from `mod.json`
   (format in `docs/ADVANCED.md`, section Mods).
4. In game, hold **−** for two seconds, tick the mod in the Mods tab, then Apply (the game restarts, save first).

The menu marks a mod as **(untested)** unless its `mod.json` says `"tested": true`; the `mod.json` files in this repository
set it for the mods listed here.

## Translations

A translation is a mod whose `mod.json` has `"language"`, e.g. `"language": "fr"`. It is not ticked by hand: the menu's
**Language** setting (hold **−**, System tab) switches it, along with any other mod of the same language. **Auto** (the default)
follows the console's language when a translation for it is installed, else the game stays in English. A translation's
pictures made for the Widescreen Mod go in a separate mod with `"widescreen_only": true` as well: it is used only while
widescreen is on. A new game is best after changing the language.

## Widescreen Mod

[Widescreen Mod](https://www.nexusmods.com/fearandhunger/mods/9) by yungrakin, with a fullscreen script by BearTiger and enemy
position shifting by LadyBaskerville (credits from the mod's page). 1280x720, the Switch's own resolution. Its files are the
game's own art edited to 16:9, so download it from its page (free Nexus account).

1. Download the mod and extract it on a PC. It holds a `www` folder.
2. Copy the contents of that `www` folder (`img/` and `js/plugins/`) to `sdmc:/switch/fh-nx/mods/widescreen-1280/`.
   Leave out its `js/plugins.js` (not needed) and its `js/plugins/FilterController.js`: that one is the game's own with a
   stray line (`setfilter 0 0 0 0`) that stops it from loading, and with it the game's screen filter effects.
3. Add the two files from [`extras/widescreen-mod/`](../extras/widescreen-mod) to the same folder: `mod.json` (names the mod
   for the menu and puts ambiance lines where they are in 4:3) and `js/plugins/CenterCharacterSelect.js` (centres the
   character select portraits and the intro characters). Already set up before 1.1.2? Replace your `mod.json`.
4. In game, hold **−** > System > **Widescreen**, then Apply. Without the mod installed the button says so and stays off.

The folder should end up like this:

```
sdmc:/switch/fh-nx/mods/widescreen-1280/
  mod.json
  img/...                        from the mod
  js/plugins/fullscreen.js       from the mod
  js/plugins/ShiftEnemies.js     from the mod
  js/plugins/CenterCharacterSelect.js
```

Tested on a Switch Lite: title screen, character select (portraits centred), intro video, the character intro with its
choices, the "Save your character info" prompt, the game-mode choice, the first map and a battle with ambiance lines where
they are in 4:3, and switching it on and off from the menu.

## Reporting a mod

Tried a mod? Open an issue with its name and link, the fh-nx version, your console, and what worked or did not. Working mods
are added to the table above. A mod is only bundled with the port if its author gives permission, and never when it contains
the game's own files.
