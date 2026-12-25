# OVR - Kerosene Native Addon

Current stage: **0.1.0 integration probe**.

This branch is a fresh Kerosene-native implementation track. It is separate from the earlier Lua/ViceMenu prototype.

## What this build does

- Loads as a native Kerosene addon (OVR.asi).
- Adds an OVR page under Kerosene's Addons menu.
- Subscribes to Kerosene's vehicle-entered and vehicle-exited events.
- Reads the current vehicle's model hash, stolen flag, and door-lock status.
- Writes a compact capture to ViceHook.log.

## What this build does not do yet

- It does not unlock restricted vehicles.
- It does not remove a tracker.
- It does not move vehicles into Moses' garage.
- It does not register vehicles or change registration prices.
- It does not write to save files.

This is deliberate. It verifies the Kerosene loader, ABI, event payloads, and native calls before any game-state mutation is introduced.

## Build

Requirements:

- Windows x64.
- Visual Studio 2022 or newer, with Desktop development with C++.
- A local Kerosene source checkout that contains include\kerosene_addon.h and sdk\vicehook.

Open an x64 Native Tools Command Prompt for VS, then run these commands:

    set KEROSENE_SOURCE=C:\path\to\Kerosene
    cd /d C:\path\to\OVR-ViceHook-Development\ovr-kero-addon
    build.bat

The output is OVR.asi. The build script uses Kerosene's bundled ViceHook SDK and export list.

## Install for the integration test

1. Back up the game save.
2. Copy only OVR.asi beside Kerosene.asi and ViceHook.dll in the active VODKA mods folder.
3. Start the game, or press ViceHook's plugin reload key (Insert) after copying the file.
4. Open Kerosene (F4 on VODKA) > Addons > OVR.
5. Enter a vehicle and use Capture Current Vehicle.
6. Close the game and inspect ViceHook.log in the same mods folder.

A successful load should produce an OVR 0.1.0 loaded line. The capture should include model, stolen, and lock values.

## Compatibility

- Designed for GTA VI game build 1.0.2.1.
- Uses Kerosene Addon API 1.1 and ViceHook's C++ native wrappers.
- It should remain compatible with newer Kerosene releases that preserve API 1.1, but it has not been tested in-game.
- This source has not been compiled or tested on the user's machine. Do not treat this branch as a finished release.

## Next development gate

Before adding the unlock/registration actions, compare logs for:
- a vehicle Moses accepts;
- a vehicle Moses rejects;
- a vehicle that the game refuses the player to steal;
- a keyless or tracker-equipped vehicle, where available.

The full AVUR upstream repository is currently unavailable. Its public release notes describe the features, but are not a substitute for the complete source. The exact tracker-removal path and garage movement logic must be independently verified before porting.
