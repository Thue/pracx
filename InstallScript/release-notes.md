This is PRACX 1.11 with the fixes and features from [Thue's fork](https://github.com/Thue/pracx/tree/thue-build). It is a test version: it hasn't been through a full game yet.

**To install:** download `PRACX.v1.11-thue.1.exe` below and run it, with the game closed. It asks for the folder of Sid Meier's Alpha Centauri. Install one of the [unofficial patches](http://alphacentauri2.info/wiki/Installation#Improving_your_game) first if you haven't: PRACX needs one. The files it replaces are saved in `_backup_v1.11-thue.1` in the game's folder.

If you already have PRACX, you can also just replace `prax.dll` (Alien Crossfire) and `prac.dll` (Alpha Centauri) in the game's folder.

**Good to know**
- Almost all testing was done with Alien Crossfire on Windows 10. The version for the original Alpha Centauri has the same fixes where they apply, but is much less tested.
- It hasn't been tested in network games, or together with other mods such as Thinker.
- It doesn't run on Windows XP. The original PRACX 1.11 does.
- Most of the new code was written with Claude Code.

## Changes since PRACX 1.11

### Fixes

- The game no longer hangs when the pointer is at the top or bottom edge of the map, for example while dragging a goto path.
- Goto: ships no longer leave in the wrong direction around the world, and units no longer go back and forth. This also affects computer players. A goto order that still goes in circles is cancelled.
- "Keep moving?" is only asked after 160 steps, not 32.
- Edge scrolling stops when the mouse hasn't moved for 1.5 seconds, so the map stays put if the pointer leaves for another monitor.
- Battles between other factions in the fog of war are no longer shown, like attacks on a fungal tower seen once.
- The base window no longer shows superdrones that aren't there.
- The list of facilities in the base window can be scrolled by dragging and with the mouse wheel, and the wheel works in dialogs over the map.
- No repeated warning when more formers join the same work.
- The map stays where it is when a base window is closed.
- Fixed a crash when the pointer was over a supply crawler on a solar collector next to an echelon mirror.

### Features

- The design workshop shows all designs in a panel, with how many are in use and in production. Right-click to manage them. Needs a screen at least about 1300 pixels wide.
- Switch production from one unit design to another in all bases, with the game's normal retooling penalty.
- Setting to turn off the popups about forest and kelp growth.
- Setting to stop new reactors from changing the unit designs.

The settings are in the game under PRACX Preferences (Alt+P), and in `Alpha Centauri.Ini`. The [README](https://github.com/Thue/pracx/blob/thue-build/README.md#configuration) lists them.
