No Forced Scope 1.0.0
=====================

Makes scoped rifles in GTA VI story mode aim in third person by default, while
the sights key (R3 / right-stick click; C or middle mouse on VODKA) still
toggles into the scope view.

Built for the Black Eagle Import M306 TMR, the unique marksman elite rifle
whose long-range scope normally forces first person as soon as you aim.

Features
--------
- Third-person aim by default with the M306 TMR's scope.
- Press R3 / C while aiming to enter the scope view; press again to return to
  third person. Releasing aim resets to third person for the next aim.
- Fixes the Black Eagle Import M306 TMR (250-range scope feature) and the
  other long-range scope feature (400).
- Standalone ViceHook plugin: no VISE, no menu, no hotkeys.
- Data-only patch: no game code is hooked or modified; the plugin re-applies
  the flag if the game reloads weapon metadata.

Requirements
------------
- GTA VI Xbox build 1.0.2.1 (PE timestamp 1794606036)
- ViceHook 0.28.1 or newer (VODKA / VIctory / larp family)
- Story Mode

Tested on VODKA 0.9.1 with ViceHook 0.28.1.

Installation
------------
1. Install ViceHook if you do not already have it.
2. Copy NoForcedScope.asi (and optionally NoForcedScope.ini) into your mods
   folder, next to ViceHook.dll.
3. Start the game and equip the scoped rifle.

Check that it loaded: open NoForcedScope.log in the mods folder. An active
plugin logs "patched scope feature 250 ..." and "active: M306 TMR scope now
uses third-person aim; R3/C still toggles the scope".

Settings (NoForcedScope.ini, optional)
--------------------------------------
[NoForcedScope]
Enabled=1    ; 1 = third-person aim + toggle (default), 0 = game default

Uninstall
---------
Delete NoForcedScope.asi (and optionally NoForcedScope.ini and
NoForcedScope.log) from the mods folder.

Compatibility
-------------
Uses no code hooks; works alongside other ViceHook plugins. Does not change
saves, missions, stats, recoil or attachments. Sniper rifles with integral
scopes are not affected.

Support
-------
Discord: _peron
When reporting an issue include NoForcedScope.log, ViceHook.log, your game
build, loader and ViceHook version, and your other .asi plugins.
