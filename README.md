# PlotinusRedux's GUI improvements and renderer for SMACX

**This is Thue's version of PRACX**, with more fixes and features. Download the installer from [its releases page](https://github.com/Thue/pracx/releases). The original is [DrazharLn/pracx](https://github.com/DrazharLn/pracx).

**Note:** the new code in this version has not been playtested yet. The changes were tested one by one, but nobody has played a full game with them.

## What's new in this version

Changes since the original PRACX 1.11:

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
- Setting to turn off the popups about forest and kelp growth (`ForestKelpPopups`).
- Setting to stop new reactors from changing the unit designs (`UpgradeDesignsToNewReactor`).

Most settings are in the game under PRACX Preferences (<kbd>alt</kbd>+<kbd>P</kbd>). See [Configuration](#configuration) for all of them.

## About PRACX

PRACX was written by PlotinusRedux and is maintained by DrazharLn, both of [alphacentauri2.info](http://alphacentauri2.info) ([forum thread](http://alphacentauri2.info/index.php?topic=14308.0)). PRACX is permissively licensed free software.

PRACX implements these improvements to the UI:

 - Configurable full screen resolution
 - Working windowed mode
 	- Toggle with <kbd>alt</kbd>+<kbd>enter</kbd>
 - Custom menu for PRACX options
 - Mouse over support for view mode <kbd>V</kbd>
 - Scrolling
	 - Pixel level scrolling
	 - Right click and drag scrolling
	 - Configurable edge scroll zone size and speed
	 - Mouse wheel scrolls in menus
 - Zooming
	 - Pixel-level re-centering: no more screen zigzag
	 - Right-click and drag scrolling
	 - Mouse wheel zooms in and out
	 - Automatically sets reasonable min, max, and increment values for the current resolution
	 - Configurable # of increments between min and max zoom
	 - Details (units, cities, improvements, etc.) are now shown even when fully zoomed out
 - Overlays
	 - Resource overlay with <kbd>ALT</kbd>+<kbd>R</kbd>: normal/current yield of tile/potential yield
	 	- Potential yield is the nutrient output with a farm + mineral output with a mine + energy output with solar panels
		- Yields are displayed as though for a faction with no max resource limits to make it easier to plan where to place your bases
	 - Terrain overlay with <kbd>ALT</kbd>+<kbd>T</kbd>: normal/faction ownership/elevation/rainfall/rockiness
	 - City mode: unworked tiles show potential yield in a translucent outline (configurable)
	 - Existing terrain survey mode <kbd>T</kbd> has an extra mode: where only fungus and forests are hidden

PRACX is a patch for the Windows version of the game, but it runs fine under Wine (better than under windows 10 for some people!). The [unofficially patched](http://alphacentauri2.info/wiki/Installation#Improving_your_game) Windows version running under Wine is a better experience than the old GNU/Linux port, in my opinion, anyway. Similarly for other OSs.


## Install

You must install this over a version of the .exe that has had the DRM removed. Any of the [unofficial patches](http://alphacentauri2.info/wiki/Installation#Improving_your_game) will do.

Download the latest installer from the [releases page](https://github.com/Thue/pracx/releases). You'll want `PRACX.v1.11-thue.1.exe` or something similar. Running the installer puts our `.dll`s in your SMAC folder, patches SMAC's binary to use them and re-enables <kdb>alt</kbd>+<kbd>tab</kbd> if it has been disabled (as it is by the GOG installer).

The installer makes backups of files it replaces in `_backup_v{version number}`.


## Uninstall

The entire patch may be temporarily disabled by setting `Disabled=1` in the `[PRACX]` section of `Alpha Centauri.Ini` in the application's directory.  It may be permanently disabled by deleting `prac.dll` and `prax.dll` in the application's directory or by running the uninstaller.


## Configuration

PRACX will create it's own settings section in `Alpha Centauri.Ini` if it doesn't exist. Settings are generally configurable from the in-game menu too and will be reflected in this file.

Here's an example with some settings changed:

```ini
[PRACX]
Disabled=<DEFAULT>
WindowWidth=1920
WindowHeight=1080
ZoomLevels=<DEFAULT>
ScrollMin=<DEFAULT>
ScrollMax=<DEFAULT>
ScrollArea=<DEFAULT>
ScrollIdleStop=<DEFAULT>
MouseOverTileInfo=<DEFAULT>
ShowUnworkedCityResources=<DEFAULT>
ForestKelpPopups=<DEFAULT>
UpgradeDesignsToNewReactor=<DEFAULT>
DesignListPanel=<DEFAULT>
ListScrollLines=<DEFAULT>
HideBattlesInFog=<DEFAULT>
ZoomedOutShowDetails=<DEFAULT>
FixPathfinding=<DEFAULT>
KeepMovingSteps=<DEFAULT>
StopGotoLoops=<DEFAULT>
MoviePlayerCommand=test.bat
ScreenWidth=<DEFAULT>
ScreenHeight=<DEFAULT>
```

These settings are only available in the file, and require a restart:

- `FixPathfinding` (default 1): fix bugs in the game's goto pathfinding that make units go back and forth, or leave in the wrong direction. This also affects computer players.
- `KeepMovingSteps` (default 160, maximum 240): how far a unit moves in one go before the game asks "Keep moving?". The original game uses 32.
- `StopGotoLoops` (default 1): cancel a goto order if the unit visits the same tile three times in one go.

`ScrollIdleStop` is only available in the file, and requires a restart. Edge scrolling stops when the mouse hasn't moved for this many milliseconds (default 1500, 0 to never stop). This prevents endless scrolling when the pointer has left for another monitor, but a virtual machine or Wayland still reports it at the edge.

`HideBattlesInFog` (default 1) is only available in the file, and requires a restart. It hides battles between other factions inside the fog of war. The original Alien Crossfire always shows attacks on a fungal tower that you have seen once.

## Troubleshooting

SMAC and perhaps especially PRACX may work badly on Windows 10 Creators Update. Make sure you [enable DirectPlay](https://windowsforum.com/threads/turn-on-direct-play-to-use-older-games-windows-8-8-1-1-and-10.205952/).


## More SMACX!

You may also be interested in:

- [The Alphacentauri2.info Wiki][ac2wiki]
- [The Alphacentauri2.info Forum][ac2forum]
- [Scient's Unofficial Patch][scient]
- [Thinker][thinker]
- [Yitzi's patch][yitzi]
- [bvanery's SMACX AI Growth mod][aigrowthmod]
- [The SMAC in SMAX project][smac-in-smax]

[ac2wiki]: http://alphacentauri2.info/wiki/
[ac2forum]: http://alphacentauri2.info/index.php?action=community
[pracx]: https://github.com/drazharln/pracx
[scient]: https://github.com/drazharln/scient-unofficial-smacx-patch
[thinker]: https://github.com/induktio/thinker
[yitzi]: http://alphacentauri2.info/wiki/Yitzi%27s_patch
[aigrowthmod]: http://alphacentauri2.info/index.php?topic=20959.0
[smac-in-smax]: https://github.com/drazharln/smac-in-smax


## Development

You don't need to read this if you just want to use the patch ;)

### Building

This needs to be built with Visual Studio, or some compiler with equivalent
inline ASM semantics (not gcc). Because Microsoft don't have a stable
commandline API to their compilers, you will likely have to fiddle to get this
to work.

I install msys2 and use a unix-like terminal to do development. When things are
working correctly, all you need to do is `make`, and the binaries and installer
will be generated in `./bin` for you.

Unfortunately, the build system is fragile and may not work for you without
fiddling with MSVC. As a first port of call, check that the path in
msbuild.workaround is correct for your machine then read on.

#### Compiling

The easiest way to build is to download the latest version of visual studio and
install the C++ and XP tools, import the project and make sure the platform
toolset for each "solution" is set to some XP toolset. For v141_xp, for
example. Other faffery might be required.

After that you can either build from VS or open the "Developer Command Prompt"
and run `msbuild path/to/project`.

I take the path from the developer command prompt and use it in
msbuild.workaround, which is used by the Makefile.

#### Packaging (installer)

PRACX is packaged with NSIS. The makefile knows how to do this and will emit an
installer in ./bin, if makensis exists on your PATH.

If you don't like make, just point NSIS at the script in InstallScript.


### Code overview

From shared/pracx.cpp:

This library is intended to be imported by the SMAC binary and to then cause
SMAC to call functions in this library, sometimes instead of certain of its
traditional components, sometimes purely in addition.

PRACX inserts extra code into SMAC's native map rendering and drawing code, as
well as some aspects of base management screens. PRACX also registers to
receive user interaction events from the OS's window manager and can control
scrolling and zooming behaviour, amongst other things.

The combined effect is that PRACX replaces the main UI of the game, allowing
new features and overlays to be implemented in C++, rather than hacked into
terran(x).exe in assembly.

Function names beginning with "PRACX" belong to the PRACX functions, these are
called from the SMAC binary (terran(x).exe). SMAC is hacked to call these
functions by the HOOK function at the bottom of this file.

Functions called from m_pAC are functions in the SMAC binary (SMAC functions).

Other functions are typically unexported helper functions for the PRACX
functions.

"Thunk"s are bits of assembly code that are used mostly to insert function
calls into the SMAC code where previously the code did not call any functions.

The m_ST structure contains the value of configuration options as read from
Alpha Centauri.ini

Most comments (including this header) were written by Draz. If they have
question marks, they're guesses. If they don't, they're confident guesses :)

I've commented on the purpose of most functions and other chunks of code, and
in a bit more detail about some aspects, but the commentary is still lacking,
especially for some of the more complicated functions.

Of course, this code is tightly coupled with the SMACX code, so a complete
understanding of what's going on isn't possible without looking at the
dissassembled code for that, but maintenance of this code and some extensions
might now be possible.
