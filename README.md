# No Forced Scope

Standalone ViceHook plugin for **GTA VI** story mode that makes scoped rifles aim in **third person by default**, while the sights key (**R3** / right-stick click, **C** or middle mouse on VODKA) still toggles into the scope view and back.

Built for the **Black Eagle Import M306 TMR**, the unique marksman elite rifle whose long-range scope normally forces first-person view the moment you aim.

![No Forced Scope cover](screenshots/cover.png)

## Features

- **Third-person aim by default** with the M306 TMR's scope: hold aim and the camera stays over the shoulder.
- **R3 / C still toggles the scope**: press it while aiming to look through the scope, press it again to return to third person. Releasing aim resets to third person for the next aim, like a normal optic.
- **Fixes the Black Eagle Import M306 TMR** (the 250-range scope feature) and the other long-range scope feature (400).
- **Standalone ViceHook plugin**: no VISE, no menu, no hotkeys, no other dependencies.
- **Data-only patch**: no game code is hooked or modified; it only flips one toggle flag in the loaded scope metadata and re-applies it if the metadata reloads.
- **Optional config**: `NoForcedScope.ini` (`Enabled=0` restores the default first-person scope behaviour).

## Requirements

- GTA VI Xbox build 1.0.2.1 (PE timestamp `1794606036`)
- [ViceHook](https://github.com/0x000NULL/vicehook) 0.28.1 or newer (VODKA / VIctory / larp family)
- Story Mode (single-player)

Tested on VODKA 0.9.1 with ViceHook 0.28.1.

## Installation

1. Install ViceHook if you do not already have it.
2. Copy `NoForcedScope.asi` (and optionally `NoForcedScope.ini`) into your `mods` folder, next to `ViceHook.dll`.
3. Start the game and equip the scoped rifle.

The ready-to-install archive is `dist/NoForcedScope.zip` (also attached to the [v1.0.0 release](https://github.com/Peron4TheWin/NoForcedScope/releases/tag/v1.0.0)).

To check that the plugin loaded, open `NoForcedScope.log` in the `mods` folder. An active plugin logs:

```
NoForcedScope 1.0.0 loading (game build 1794606036, enabled=1)
patched scope feature 250 at ... (flag 0 -> 1)
patched scope feature 400 at ... (flag 0 -> 1)
active: M306 TMR scope now uses third-person aim; R3/C still toggles the scope
```

## How to use

- **Aim**: hold right mouse button (or LT/L2). The M306 TMR stays in third person.
- **Scope**: while aiming, press **C** / **middle mouse** (the R3 / right-stick-click binding) to enter the scope view.
- **Back to third person**: press it again; releasing aim returns to normal.

## How it works

The game keeps the behaviour of each optic in a `CWeaponFeatureScopeData` record loaded with the weapon metadata. Reflex sights have the second toggle flag (`+0x29`) set: they aim in third person and R3 switches to the sight view. Long-range scopes have it clear, so aiming enters first person immediately and R3 cannot leave it.

On load, NoForcedScope finds the M306 TMR's spec through the weapon catalog, locates the 250-range scope record (and the 400-range one) next to the weapon metadata, and sets that toggle flag to `1`. It checks the records every 2 seconds and patches them again if the game reloads the metadata. No game executable code or native handlers are touched, and sniper rifles with integral scopes are not affected.

## Compatibility

- Works alongside other ViceHook plugins (VIUltimate, QuickArsenal, MapReveal, etc.); no hooks or code caves are used.
- Does not change saves, missions, weapon stats, recoil or attachments.
- If another mod reloads the weapon metadata, the plugin re-scans and re-applies automatically within 2 seconds.

## Uninstall

Delete `NoForcedScope.asi` (and optionally `NoForcedScope.ini` and `NoForcedScope.log`) from the `mods` folder.

## Support

Discord: **`_peron`**

If it does not work or something behaves oddly, send me on Discord:

- The mod version (1.0.0) and what happened (what you expected vs. what the game did).
- Your GTA VI build and loader: VODKA / VIctory / larp + ViceHook version.
- The files `NoForcedScope.log` and `ViceHook.log` from your `mods` folder.
- A list of your other `.asi` plugins and a screenshot or short clip of the issue.

## Build

Requirements: Visual Studio Build Tools with the Desktop development with C++ workload.

```bat
build.bat
```

The output is `bin\NoForcedScope.asi`.

## Credits

- ViceHook by 0x000NULL
- Tested on VODKA 0.9.1

## License

MIT. See [LICENSE](LICENSE).
