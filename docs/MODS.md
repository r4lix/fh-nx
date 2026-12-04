# Mods

PC mods for Fear & Hunger run on the Switch the way they are installed on PC. This page lists the mods tested on a Switch, and the
extra files the port needs for each.

## Installing a mod

1. Make a folder for it in `sdmc:/switch/fh-nx/mods/`, for example `mods/my-mod/`. The menu shows the folder name.
2. Copy the contents of the mod's `www` folder into it, as you would over the game on PC (`img/`, `audio/`, `data/`,
   `js/plugins.js`, `js/plugins/`...). Your game in `sdmc:/switch/fh-nx/www` stays untouched: the mod's files are used in
   its place while the mod is on.
3. In game, hold **−** for two seconds, tick the mod in the Mods tab, then Apply. The game restarts: save first.

Several mods can be on at once. When two change the same file, the lower one in the list wins (Move up / Move down). Each
mod's `js/plugins.js` is merged with the game's instead of replacing it, so mods that ship one still work together.
A mod marked **(saves)** changes game data: switching it on or off can break existing saves.

## What works

- Works: mods that change the game's files (maps, items, pictures, sounds, text) and most plugins.
- Does not work: mods that replace the PC program rather than the game (for example FPS boosters, which swap NW.js:
  the port does not use it), and plugins that need a keyboard, a mouse or a browser window.

## Tested mods

| Mod | Author | Get it | Status | Notes |
|---|---|---|---|---|
| [Widescreen 16:9 (1280x720)](#widescreen-mod) | yungrakin | [Nexus Mods](https://www.nexusmods.com/fearandhunger/mods/9) | Works | Needs one file from this repository, see below |
| [Traduction française](#translations) | Futboy, Kiirozakura | [Nexus Mods](https://www.nexusmods.com/fearandhunger/mods/32) | Works | Goes in `languages/fr/` |
| Harbingers of the Cruel Age 1.0.7 | TainoFrog (from Jasanon's mod) | [Nexus Mods](https://www.nexusmods.com/fearandhunger/mods/140) | Works | Changes saves: start a new game. Put it above Widescreen in the list |
| Immersive Censorship (SFW 1.1) | Platty Gems | [Nexus Mods](https://www.nexusmods.com/fearandhunger/mods/13) | Works | Put it above Widescreen, or its 4:3 title screen shows. With Harbingers, add the Immersive Censorship Compatibility Patch from the [Harbingers page](https://www.nexusmods.com/fearandhunger/mods/140) below both |
| Better Text Input | John Funger | [Nexus Mods](https://www.nexusmods.com/fearandhunger/mods/73) | Broken | Its name screen only takes a keyboard's Enter key: a new game gets stuck there. Its `plugins.js` also needs Harbingers |

**Works** = played on a Switch with no problem found. **Partly** = works with the problems listed. **Broken** = does not
work on the port (yet).

## Translations

A translation goes in `sdmc:/switch/fh-nx/languages/<code>/` instead of `mods/`, `<code>` being the language's two letters
(`fr`, `de`, `es`...). Copy its `www` contents there the same way. If it has pictures made for the Widescreen Mod, put those
in `languages/<code>/widescreen/`: they are used only while widescreen is on.

```
sdmc:/switch/fh-nx/languages/fr/
  audio/ data/ img/ js/          from the translation
  widescreen/img/...             its 16:9 pictures, if any
```

Hold **−** > System > **Language** to switch. **Auto** (the default) follows the console's language when a translation for
it is installed, else the game stays in English. Start a new game after changing the language.

## Widescreen Mod

[Widescreen Mod](https://www.nexusmods.com/fearandhunger/mods/9) by yungrakin, with a fullscreen script by BearTiger and enemy
position shifting by LadyBaskerville. 1280x720, the Switch's own resolution.

1. Download the mod (free Nexus account) and extract it on a PC. It holds a `www` folder.
2. Copy the contents of that `www` folder to `sdmc:/switch/fh-nx/mods/widescreen-1280/`, except
   `js/plugins/FilterController.js`: it has a stray line that stops the game's screen filter effects from loading.
3. Add [`CenterCharacterSelect.js`](../extras/widescreen-mod/js/plugins/CenterCharacterSelect.js) from this repository to
   the folder's `js/plugins/`. It centres the character select and intro pictures and places ambiance lines as in 4:3.
4. In game, hold **−** > System > **Widescreen**, then Apply.

```
sdmc:/switch/fh-nx/mods/widescreen-1280/
  img/...
  js/plugins.js
  js/plugins/fullscreen.js
  js/plugins/ShiftEnemies.js
  js/plugins/CenterCharacterSelect.js     from this repository
```

Set up with fh-nx 1.1.2 or older? Delete `mod.json`, add the mod's `js/plugins.js` and the new `CenterCharacterSelect.js`.

## Reporting a mod

Open an issue with the mod's name and link, the fh-nx version, your console, and what worked or did not. Working mods are
added to the table. A mod is only bundled with the port if its author agrees, and never when it contains the game's files.
