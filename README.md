# Dirt Town VR

A VR mod for **Dirt Town**: install it in one step and play the whole game in VR, on foot, in every machine and in the
menus, with any PC VR headset that has an OpenXR runtime (SteamVR, Meta Quest Link, Virtual Desktop, Pimax, WMR).

**Status: in development, not playable yet.** The plan and the order of the work are in `docs/product.md`. Releases,
with what changed in each, are on the [releases page](https://github.com/patrix87/dirt-town-vr/releases).

## Using it

1. Unzip the whole mod anywhere, for example in your documents. Nothing goes into the game's folder.
2. With Steam running, open `Dirt Town VR.exe`. It finds Dirt Town by itself and says if anything is missing.
3. Press **Start Dirt Town**.

If something does not work, press **Save a report** in the launcher. It writes `DirtTownVR-report.txt` beside the
launcher, with the mod's log, your versions of Windows and the game, your graphics card and your VR software. Your user
folder's name is left out. Read it, then add it to your bug report.

In the headset:

- **F5** recenters the view.
- **F6** switches between a view that leans with the cab and one that keeps the horizon level.
- In a cab, the view stays with the driver's seat. Look around with your head, and turn the view with the mouse or the
  right stick if you like, as fast as the game's own settings say; F5 or the left stick's button looks ahead again. The
  launcher has a setting to switch that off.
- The game's menus and HUD hang in front of you as a large panel, with a large mouse cursor. F5 brings the panel back in
  front of you when you have turned away from it.
- The picture has the resolution your VR software asks for; change it there, for example in SteamVR's video settings.
- The view in a cab does not follow the bucket, whatever the game's option says. For a still view from outside, switch
  off "Chase follows the bucket" in the game's own settings.

The launcher has the settings: the level horizon, whether the mouse and the gamepad turn the view in a cab, and
whether the driver's seat bounces. To update, unzip the new version over the old one, which keeps them; to remove the
mod, delete its folder. Started from Steam, the game runs without the mod.

## Acknowledgements

This mod builds on two earlier Dirt Town VR mods. They showed what works and how; their ideas are reimplemented here,
not copied. Thank you to their authors:

- [DirtTownVR](https://github.com/Laffer/DirtTownVR) by **Laffer**: the SDL3 dynamic-API approach that needs no
  injection, the launcher, the cockpit lock, and much of what makes the mod comfortable to use.
- [dirttown-vr-mod](https://github.com/ecke101/dirttown-vr-mod) by **Erik Abrahamsson (ecke101)**: rendering through
  the game's own renderer with hooks found at runtime, resolution that follows the headset, horizon lock, held seat,
  VR controllers and Linux support.

## Building

Developers: see `AGENTS.md` for the build, the tests and the lint.

## Licence

MIT, see `LICENSE`. The mod ships SDL 3 (zlib licence), Dear ImGui (MIT) and the OpenXR loader (Apache 2.0); their
licences are in the release's `licenses` folder.
