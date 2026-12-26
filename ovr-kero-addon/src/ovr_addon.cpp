// OVR 0.2.0 - Kerosene-native read-only vehicle audit.
// Reads the occupied vehicle and, on Kerosene API 1.4+, the nearest loaded vehicle
// within 30 metres without entering it. No unlock, ownership, tracker, or save writes.

#define NOMINMAX
#include "kerosene_addon.h"
#include "natives.h"

#include <algorithm>
#include <cstdio>
#include <cstdint>

namespace {
constexpr const char* kAddonId = "io.github.elgonnamad.ovr";
constexpr const char* kAddonName = "OVR";
constexpr const char* kAddonVersion = "0.2.0";
constexpr float kNearbyRadiusMetres = 30.0f;
constexpr uint32_t kNearbyCapacity = 64;

const KeroseneApiV1* g_api = nullptr;
KeroMenu g_page = 0;
char g_last_event[96] = "No vehicle event received";

void logMessage(int32_t level, const char* message) {
    if (g_api && g_api->log) {
        g_api->log(g_api->context, level, message);
    }
}

bool currentVehicle(Entity& outVehicle, Ped& outPed) {
    outPed = PLAYER::PLAYER_PED_ID();
    if (!outPed.valid()) {
        return false;
    }

    outVehicle = PED::GET_VEHICLE_PED_IS_USING(outPed, FALSE);
    return outVehicle.valid();
}

bool nearestVehicle(Entity& outVehicle, int32_t* outResult = nullptr) {
    outVehicle = Entity{};
    if (!g_api || !KEROSENE_API_HAS(g_api, world_list)) {
        if (outResult) *outResult = KEROSENE_UNSUPPORTED_ABI;
        return false;
    }

    uint64_t refs[kNearbyCapacity][2] = {};
    uint32_t count = 0;
    KeroWorldOptionsV1 options{};
    options.size = sizeof(options);
    options.radius = kNearbyRadiusMetres;
    // at == nullptr means around the player; owner == nullptr means any source.
    const int32_t result = g_api->world_list(
        g_api->context,
        KEROSENE_ENTITY_VEHICLE,
        &options,
        refs,
        kNearbyCapacity,
        &count
    );
    if (outResult) *outResult = result;
    if (result != KEROSENE_OK) {
        return false;
    }

    Entity occupied{};
    Ped ped{};
    const bool inVehicle = currentVehicle(occupied, ped);
    const uint32_t limit = std::min(count, kNearbyCapacity);

    // world_list returns the nearest loaded vehicles first. Skip the one the
    // player is already occupying; this probe is intended to inspect a target
    // from outside the vehicle.
    for (uint32_t i = 0; i < limit; ++i) {
        Entity candidate{};
        candidate.a = refs[i][0];
        candidate.b = refs[i][1];

        if (!candidate.valid() || (inVehicle && candidate == occupied)) {
            continue;
        }
        if (!ENTITY::DOES_ENTITY_EXIST(candidate) ||
            !ENTITY::IS_ENTITY_A_VEHICLE(candidate)) {
            continue;
        }

        outVehicle = candidate;
        return true;
    }

    return false;
}

void onVehicleEvent(void*, const KeroEventV1* event) {
    if (!g_api || !event || !event->data) {
        return;
    }

    if (event->type != KEROSENE_EVENT_VEHICLE_ENTERED &&
        event->type != KEROSENE_EVENT_VEHICLE_EXITED) {
        return;
    }

    if (event->data_size < sizeof(KeroVehicleEventV1)) {
        logMessage(KEROSENE_LOG_WARNING, "Vehicle event payload was smaller than expected.");
        return;
    }

    const auto* data = static_cast<const KeroVehicleEventV1*>(event->data);
    std::snprintf(
        g_last_event,
        sizeof(g_last_event),
        "%s | model 0x%llX | driver %s",
        event->type == KEROSENE_EVENT_VEHICLE_ENTERED ? "Entered" : "Exited",
        static_cast<unsigned long long>(data->model),
        data->driver ? "yes" : "no"
    );

    logMessage(KEROSENE_LOG_INFO, g_last_event);
}

void formatVehicleAudit(const char* prefix, Entity vehicle, char* out, uint32_t capacity) {
    const Hash model = ENTITY::GET_ENTITY_MODEL(vehicle);
    const BOOL stolen = VEHICLE::IS_VEHICLE_STOLEN(vehicle);
    const int lockStatus = VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS(vehicle);

    std::snprintf(
        out,
        capacity,
        "%s: model=0x%08X stolen=%s lock=%d",
        prefix,
        static_cast<unsigned int>(model),
        stolen ? "yes" : "no",
        lockStatus
    );
}

void captureCurrentVehicle(void*) {
    if (!g_api) {
        return;
    }

    Entity vehicle{};
    Ped ped{};
    if (!currentVehicle(vehicle, ped) ||
        !ENTITY::DOES_ENTITY_EXIST(vehicle) ||
        !ENTITY::IS_ENTITY_A_VEHICLE(vehicle)) {
        g_api->notify(g_api->context, "OVR: get inside a vehicle first.");
        logMessage(KEROSENE_LOG_WARNING, "Capture Current Vehicle requested while player was not in a vehicle.");
        return;
    }

    char report[256];
    formatVehicleAudit("OVR current audit", vehicle, report, sizeof(report));
    logMessage(KEROSENE_LOG_INFO, report);
    g_api->notify(g_api->context, report);
}

void captureNearestVehicle(void*) {
    if (!g_api) {
        return;
    }
    if (!KEROSENE_API_HAS(g_api, world_list)) {
        g_api->notify(g_api->context, "OVR: nearby scan requires Kerosene 0.15.0+ (API 1.4).");
        return;
    }

    Entity vehicle{};
    int32_t result = KEROSENE_OK;
    if (!nearestVehicle(vehicle, &result)) {
        char message[160];
        if (result != KEROSENE_OK) {
            std::snprintf(message, sizeof(message), "OVR: world scan failed (result %d).", result);
        } else {
            std::snprintf(message, sizeof(message), "OVR: no loaded vehicle found within %.0f m.", kNearbyRadiusMetres);
        }
        g_api->notify(g_api->context, message);
        logMessage(result == KEROSENE_OK ? KEROSENE_LOG_WARNING : KEROSENE_LOG_ERROR, message);
        return;
    }

    char report[256];
    formatVehicleAudit("OVR nearby audit", vehicle, report, sizeof(report));
    logMessage(KEROSENE_LOG_INFO, report);
    g_api->notify(g_api->context, report);
}

void currentVehicleInfo(void*, char* out, uint32_t capacity) {
    if (!out || capacity == 0) {
        return;
    }

    Entity vehicle{};
    Ped ped{};
    if (!currentVehicle(vehicle, ped) || !ENTITY::DOES_ENTITY_EXIST(vehicle)) {
        std::snprintf(out, capacity, "Not in a vehicle");
        return;
    }

    char report[192];
    formatVehicleAudit("Current", vehicle, report, sizeof(report));
    std::snprintf(out, capacity, "%s", report);
}

void nearestVehicleInfo(void*, char* out, uint32_t capacity) {
    if (!out || capacity == 0) {
        return;
    }
    if (!g_api || !KEROSENE_API_HAS(g_api, world_list)) {
        std::snprintf(out, capacity, "Requires Kerosene 0.15.0+ (API 1.4)");
        return;
    }

    Entity vehicle{};
    int32_t result = KEROSENE_OK;
    if (!nearestVehicle(vehicle, &result)) {
        std::snprintf(
            out,
            capacity,
            result == KEROSENE_OK ? "No loaded vehicle within %.0f m" : "World scan unavailable (result %d)",
            result == KEROSENE_OK ? kNearbyRadiusMetres : static_cast<float>(result)
        );
        return;
    }

    char report[192];
    formatVehicleAudit("Nearest", vehicle, report, sizeof(report));
    std::snprintf(out, capacity, "%s", report);
}

void lastEventInfo(void*, char* out, uint32_t capacity) {
    if (!out || capacity == 0) {
        return;
    }

    std::snprintf(out, capacity, "%s", g_last_event);
}
} // namespace

KEROSENE_ADDON_MANIFEST("io.github.elgonnamad.ovr", "OVR", "0.2.0", 1);

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    if (!out) {
        return KEROSENE_BAD_ARG;
    }

    out->size = sizeof(*out);
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    // The original features still need only API 1.1. API 1.4 is checked
    // separately before calling world_list, so older Kerosene builds can load
    // the addon but show the nearby scan as unavailable.
    out->abi_minor = 1;
    out->flags = 0;
    std::snprintf(out->id, sizeof(out->id), "%s", kAddonId);
    std::snprintf(out->name, sizeof(out->name), "%s", kAddonName);
    std::snprintf(out->version, sizeof(out->version), "%s", kAddonVersion);
    return KEROSENE_OK;
}

KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (!api || api->abi_major != KEROSENE_ADDON_ABI_MAJOR ||
        !KEROSENE_API_HAS(api, subscribe) ||
        !KEROSENE_API_HAS(api, add_action) ||
        !KEROSENE_API_HAS(api, add_info)) {
        return KEROSENE_UNSUPPORTED_ABI;
    }

    g_api = api;
    std::snprintf(g_last_event, sizeof(g_last_event), "No vehicle event received");

    g_page = api->menu_create(api->context, "OVR");
    if (!g_page) {
        logMessage(KEROSENE_LOG_ERROR, "Could not create OVR menu page.");
        g_api = nullptr;
        return KEROSENE_ERROR;
    }

    api->add_header(api->context, g_page, "Read-only vehicle audit");
    api->add_info(api->context, g_page, "Current Vehicle", "Live status of the vehicle you are occupying.", currentVehicleInfo, nullptr);
    api->add_info(api->context, g_page, "Nearest Vehicle", "Nearest loaded vehicle within 30 metres; does not require entering it.", nearestVehicleInfo, nullptr);
    api->add_info(api->context, g_page, "Last Vehicle Event", "Most recent Kerosene vehicle-entered or vehicle-exited event.", lastEventInfo, nullptr);
    api->add_action(api->context, g_page, "Capture Current Vehicle", "Write the occupied vehicle state to ViceHook.log.", captureCurrentVehicle, nullptr);
    api->add_action(api->context, g_page, "Capture Nearest Vehicle", "Read the nearest loaded vehicle without entering it (Kerosene API 1.4+).", captureNearestVehicle, nullptr);

    const int32_t entered = api->subscribe(api->context, KEROSENE_EVENT_VEHICLE_ENTERED, onVehicleEvent, nullptr);
    const int32_t exited = api->subscribe(api->context, KEROSENE_EVENT_VEHICLE_EXITED, onVehicleEvent, nullptr);

    char message[160];
    const bool nearbyReady = KEROSENE_API_HAS(api, world_list) != FALSE;
    std::snprintf(
        message,
        sizeof(message),
        "OVR %s loaded | Kerosene API %u.%u | game build %u | events %s | nearby scan %s",
        kAddonVersion,
        api->abi_major,
        api->abi_minor,
        api->game_build,
        (entered > 0 && exited > 0) ? "ready" : "partial",
        nearbyReady ? "ready" : "needs API 1.4"
    );
    logMessage((entered > 0 && exited > 0) ? KEROSENE_LOG_INFO : KEROSENE_LOG_WARNING, message);
    api->notify(api->context, message);

    return KEROSENE_OK;
}

KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) {
    g_api = nullptr;
    g_page = 0;
}
}
