-- OVR Vehicle Audit 0.1.0
-- Read-only diagnostic. It does NOT register, alter, unlock, or save vehicles.
-- Run this at Moses' garage with the target vehicle occupied by the player.

local N = vh.native
local TRACKER_SLOT = 0x8C570222 - 0x100000000
local CURRENT_ITEM = "_UNNAMED::_0xDE8970004F3DF5DE"
local ITEM_IN_SLOT = "_UNNAMED::_0x5F92584040AFFA8B"
local IS_KEY_LOCKED = "TASK::_0x4ED3FB8C7EAA94AF"
local KEYLESS = "VEHICLE::_0xD7975CEE62DF45D9"

local function safeNative(name, ...)
  local ok, value = pcall(N, name, ...)
  if ok then return value end
  return "ERROR: " .. tostring(value)
end

local function hex64(value)
  if type(value) ~= "number" then return tostring(value) end
  return string.format("0x%X", value)
end

local function capture(filename, label)
  local ped = safeNative("PLAYER::PLAYER_PED_ID")
  if type(ped) ~= "number" or ped == 0 then
    return vh.notify("OVR Audit: player not ready")
  end

  local vehicle = safeNative("PED::GET_VEHICLE_PED_IS_USING", ped, false)
  if type(vehicle) ~= "number" or vehicle == 0 then
    return vh.notify("OVR Audit: get inside the target vehicle first")
  end

  local model = safeNative("ENTITY::GET_ENTITY_MODEL", vehicle)
  local modelKey = safeNative("VEHICLE::GET_VEHICLE_MODEL", vehicle)
  -- ViceHook's model key/name are the authoritative model identity helpers.
  local key = vh.model_key(vehicle)
  local modelName = vh.model_name(key) or "unknown"
  local at = safeNative("ENTITY::GET_ENTITY_COORDS", vehicle, true)
  local heading = safeNative("ENTITY::GET_ENTITY_HEADING", vehicle)

  local lines = {
    "OVR Vehicle Audit 0.1.0",
    "Capture: " .. tostring(label),
    "ViceHook ticks: " .. tostring(vh.ticks()),
    "Vehicle handle: " .. tostring(vehicle),
    "Model name: " .. tostring(modelName),
    "ViceHook model key: " .. hex64(key),
    "ENTITY model hash: " .. tostring(model),
    "VEHICLE model: " .. tostring(modelKey),
    "Coordinates: " .. (type(at) == "table" and string.format("%.3f, %.3f, %.3f", at.x, at.y, at.z) or tostring(at)),
    "Heading: " .. tostring(heading),
    "Door lock state: " .. tostring(safeNative("VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS", vehicle)),
    "Door locks 0-3: " ..
      table.concat({
        tostring(safeNative("VEHICLE::GET_VEHICLE_INDIVIDUAL_DOOR_LOCK_STATUS", vehicle, 0)),
        tostring(safeNative("VEHICLE::GET_VEHICLE_INDIVIDUAL_DOOR_LOCK_STATUS", vehicle, 1)),
        tostring(safeNative("VEHICLE::GET_VEHICLE_INDIVIDUAL_DOOR_LOCK_STATUS", vehicle, 2)),
        tostring(safeNative("VEHICLE::GET_VEHICLE_INDIVIDUAL_DOOR_LOCK_STATUS", vehicle, 3))
      }, "/"),
    "Is stolen: " .. tostring(safeNative("VEHICLE::IS_VEHICLE_STOLEN", vehicle)),
    "Can be resprayed: " .. tostring(safeNative("_UNNAMED::_0x83EC5DAEB55542D8", vehicle)),
    "Is mission entity: " .. tostring(safeNative("ENTITY::IS_ENTITY_A_MISSION_ENTITY", vehicle)),
    "Is driveable: " .. tostring(safeNative("VEHICLE::IS_VEHICLE_DRIVEABLE", vehicle, false, false)),
    "Key locked: " .. tostring(safeNative(IS_KEY_LOCKED, vehicle)),
    "Keyless: " .. tostring(safeNative(KEYLESS, vehicle)),
    "Current item: " .. tostring(safeNative(CURRENT_ITEM, vehicle)),
    "Tracker item in tracker slot: " .. tostring(safeNative(ITEM_IN_SLOT, vehicle, TRACKER_SLOT)),
  }

  local parts, full = vh.vehicle_parts(vehicle)
  lines[#lines + 1] = "Parts readable completely: " .. tostring(full)
  lines[#lines + 1] = "Parts count: " .. tostring(#(parts or {}))
  if parts then
    for i, id in ipairs(parts) do
      lines[#lines + 1] = string.format("Part %03d: 0x%08X", i, id & 0xFFFFFFFF)
    end
  end

  local report = table.concat(lines, "\n") .. "\n"
  vh.write_file(filename, report)
  vh.log("OVR Audit captured " .. modelName .. " (" .. hex64(key) .. ") to " .. filename)
  vh.notify("OVR Audit: saved " .. filename)
end

local page = vh.page("OVR Vehicle Audit")
page:info("Read-only diagnostic. It does not change the vehicle.")
page:action("Capture accepted vehicle", function() capture("accepted_vehicle.txt", "Moses accepts this vehicle") end)
page:action("Capture rejected Patriot", function() capture("patriot_rejected.txt", "Moses rejects this Patriot") end)
page:info("Sit in the target vehicle at Moses' garage, then choose the matching action.")
