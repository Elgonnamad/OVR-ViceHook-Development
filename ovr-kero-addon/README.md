# OVR - Kerosene Native Addon

Current stage: **0.2.0 read-only vehicle audit**.

This branch is the Kerosene-native implementation track. It is separate from the earlier Lua/ViceMenu prototype.

## What this build does

- Loads as a native Kerosene addon (\`OVR.asi\`).
- Adds an OVR page under Kerosene's Addons menu.
- Subscribes to Kerosene's vehicle-entered and vehicle-exited events.
- Reads the occupied vehicle's model hash, stolen flag, and door-lock status.
- On Kerosene API 1.4 or later, reads the nearest loaded vehicle within 30 metres without requiring the player to enter it.
- Captures either audit to ViceHook.log.

## What this build does not do yet

- It does not unlock restricted vehicles.
- It does not remove a tracker.
- It does not move vehicles into Moses' garage.
- It does not register vehicles or change registration prices.
- It does not write to save files.

This is deliberate. The next gate is to collect reliable before-entry data for ordinary vehicles and vehicles the game refuses to let the player take. No vehicle state is changed by this build.

## Runtime compatibility

- Base menu and occupied-vehicle capture need Kerosene Addon API 1.1 or later.
- The nearest-vehicle scan needs Kerosene Addon API 1.4, which comes with Kerosene 0.15.0 or later.
- On an older runtime, the addon still loads, but the Nearest Vehicle row explains that API 1.4 is required and the capture action is disabled.
- The API 1.4 scan uses Kerosene's \`world_list\` API. It does not call the known-faulting \`GET_CLOSEST_VEHICLE\` native.
- The world list contains loaded vehicles that the game has given a script handle; it is not a guarantee that every traffic vehicle is enumerable.

## Build

Requirements:

- Windows x64.
- Visual Studio 2022 or newer, with Desktop development with C++.
- A local Kerosene source checkout that contains \`include\\kerosene_addon.h\` and \`sdk\\vicehook\`.

Open an x64 Native Tools Command Prompt for VS, then run:

    set KEROSENE_SOURCE=C:\\path\\to\\Kerosene
    cd /d C:\\path\\to\\OVR-ViceHook-Development\\ovr-kero-addon
    build.bat

The output is \`OVR.asi\`. The build script uses Kerosene's bundled ViceHook SDK and export list.

## Install for the read-only integration test

1. Close the game and launcher.
2. Back up the active VODKA \`mods\` folder and the game save.
3. For nearest-vehicle scanning, update the runtime to Kerosene 0.15.0-alpha or later (API 1.4). The official release says to close the game and run \`update.bat\` from the installed Kerosene folder; the Vodka package includes ViceHook 0.33.0.
4. Copy only \`OVR.asi\` beside \`Kerosene.asi\` and \`ViceHook.dll\` in the active VODKA mods folder.
5. Start the game, or press ViceHook's plugin reload key (Insert) after copying the file.
6. Open Kerosene (F4 on VODKA) > Addons > OVR.
7. Stand near a parked vehicle without entering it. Check the Nearest Vehicle row and choose Capture Nearest Vehicle.
8. Enter a normal vehicle and use Capture Current Vehicle for comparison.
9. Close the game and inspect ViceHook.log in the same mods folder.

The expected log prefixes are \`OVR nearby audit:\` and \`OVR current audit:\`. The exact status values are observations, not yet proof of whether the game will allow theft or garage registration.

## Compatibility

- Target game build: Xbox Series 1.0.2.1.
- Uses Kerosene Addon API 1.1 for the base features, with an optional API 1.4 path for nearby vehicle scanning.
- The source has not been compiled or tested on the user's machine. Do not treat this branch as a finished release.

## Next development gate

Compare a normal parked civilian vehicle with a vehicle the game refuses to let the player enter or take. Capture the nearest vehicle **before** trying to enter it. Then compare the \`stolen\` and \`lock\` values, plus the corresponding full model key in the vehicle-entered event when available.

Only after that comparison should the unlock and tracker-removal logic be designed and tested. Moses garage movement and the game's own registration step remain separate tests.
