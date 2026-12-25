# OVR Vehicle Audit 0.1.0

A read-only diagnostic Lua mod for GTA VI Story Mode using VODKA + ViceHook.

It captures the current vehicle's model identity, lock state, stolen/respray flags, key/heat indicators, tracker slot item and readable vehicle parts.

It does **not** modify vehicles or attempt registration. This is intentional: first establish what the game reports for a vehicle Moses accepts and one he rejects, then compare the reports before implementing a bypass.

## Install

Copy the contents of:

`mods/scripts/ovr-vehicle-audit/`

to the same path in the active VODKA mods folder.

Expected layout:

```
mods/
  ViceHook.dll
  ViceMenu.asi
  scripts/
    ovr-vehicle-audit/
      main.lua
      manifest.ini
```

In game, open ViceMenu (F4) > Lua Mods > OVR Vehicle Audit.

## Capture procedure

1. Back up the GTA VI save.
2. Load into Story Mode.
3. At Moses' garage, sit in a vehicle that the game accepts and select **Capture the vehicle I am driving**.
4. Repeat with the Patriot that Moses rejects.
5. Close the game and send both reports, `ovr_vehicle_audit.txt`. Rename each copy clearly before the next capture (for example `accepted-car.txt` and `patriot-rejected.txt`).

The audit only reads game state. It does not call any setter, remove parts, mark a car as stolen, or write to the save.

## Compatibility

Requires ViceHook 0.9.0 or newer and ViceMenu. Tested source target: VODKA / ViceHook 0.29.2 / Xbox Series game build 1.0.2.1.

This is a diagnostic prototype, not the OVR registration bypass.
