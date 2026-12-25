// OVR 0.1.0 - Kerosene-native integration probe.
// Read-only: this build does not unlock, mark, move, or register vehicles.

#define NOMINMAX
#include "kerosene_addon.h"
#include "natives.h"

#include <cstdio>
#include <cstdint>

namespace {
constexpr const char* kAddonId = "io.github.elgonnamad.ovr";
constexpr const char* kAddonName = "OVR";
constexpr const char* kAddonVersion = "0.1.0";

const KeroseneApiV1* g_api = nullptr;
KeroMenu g_page = 0;
bool g_have_last_vehicle = false;
uint64_t g_last_vehicle[2] = {0, 0};
uint64_t g_last_model = 0;
int32_t g_last_event_driver = -1;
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
    g_last_vehicle[0] = data->vehicle[0];
    g_last_vehicle[1] = data->vehicle[1];
    g_last_model = data->model;
    g_last_event_driver = static_cast<int32_t>(data->driver);
    g_have_last_vehicle = (g_last_vehicle[0] != 0 || g_last_vehicle[1] != 0);

    std::snprintf(
        g_last_event,
        sizeof(g_last_event),
        "%s | model 0x%llX | driver %s",
        event->type == KEROSENE_EVENT_VEHICLE_ENTERED ? "Entered" : "Exited",
        static_cast<unsigned long long>(g_last_model),
        g_last_event_driver ? "yes" : "no"
    );

    logMessage(KEROSENE_LOG_INFO, g_last_event);
}

void captureCurrentVehicle(void*) {
    if (!g_api) {
        return;
    }

    Entity vehicle{};
    Ped ped{};
    if (!currentVehicle(vehicle, ped)) {
        g_api->notify(g_api->context, "OVR: get inside a vehicle first.");
        logMessage(KEROSENE_LOG_WARNING, "Capture requested while player was not in a vehicle.");
        return;
    }

    const Hash model = ENTITY::GET_ENTITY_MODEL(vehicle);
    const BOOL stolen = VEHICLE::IS_VEHICLE_STOLEN(vehicle);
    const int lockStatus = VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS(vehicle);

    char report[256];
    std::snprintf(
        report,
        sizeof(report),
        "OVR audit: model=0x%08X stolen=%s lock=%d",
        static_cast<unsigned int>(model),
        stolen ? "yes" : "no",
        lockStatus
    );

    logMessage(KEROSENE_LOG_INFO, report);
    g_api->notify(g_api->context, report);
}

void currentVehicleInfo(void*, char* out, uint32_t capacity) {
    if (!out || capacity == 0) {
        return;
    }

    Entity vehicle{};
    Ped ped{};
    if (!currentVehicle(vehicle, ped)) {
        std::snprintf(out, capacity, "Not in a vehicle");
        return;
    }

    const Hash model = ENTITY::GET_ENTITY_MODEL(vehicle);
    const BOOL stolen = VEHICLE::IS_VEHICLE_STOLEN(vehicle);
    const int lockStatus = VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS(vehicle);

    std::snprintf(
        out,
        capacity,
        "Model 0x%08X | stolen %s | lock %d",
        static_cast<unsigned int>(model),
        stolen ? "yes" : "no",
        lockStatus
    );
}

void lastEventInfo(void*, char* out, uint32_t capacity) {
    if (!out || capacity == 0) {
        return;
    }

    std::snprintf(out, capacity, "%s", g_last_event);
}
} // namespace

KEROSENE_ADDON_MANIFEST("io.github.elgonnamad.ovr", "OVR", "0.1.0", 1);

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    if (!out) {
        return KEROSENE_BAD_ARG;
    }

    out->size = sizeof(*out);
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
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
    g_have_last_vehicle = false;
    g_last_vehicle[0] = 0;
    g_last_vehicle[1] = 0;
    g_last_model = 0;
    g_last_event_driver = -1;
    std::snprintf(g_last_event, sizeof(g_last_event), "No vehicle event received");

    g_page = api->menu_create(api->context, "OVR");
    if (!g_page) {
        logMessage(KEROSENE_LOG_ERROR, "Could not create OVR menu page.");
        g_api = nullptr;
        return KEROSENE_ERROR;
    }

    api->add_header(api->context, g_page, "Read-only integration test");
    api->add_info(api->context, g_page, "Current Vehicle", "Live vehicle model, stolen flag and lock state.", currentVehicleInfo, nullptr);
    api->add_info(api->context, g_page, "Last Vehicle Event", "Most recent Kerosene vehicle-entered or vehicle-exited event.", lastEventInfo, nullptr);
    api->add_action(api->context, g_page, "Capture Current Vehicle", "Write current vehicle state to ViceHook.log.", captureCurrentVehicle, nullptr);

    const int32_t entered = api->subscribe(api->context, KEROSENE_EVENT_VEHICLE_ENTERED, onVehicleEvent, nullptr);
    const int32_t exited = api->subscribe(api->context, KEROSENE_EVENT_VEHICLE_EXITED, onVehicleEvent, nullptr);

    char message[128];
    std::snprintf(
        message,
        sizeof(message),
        "OVR %s loaded | Kerosene API %u.%u | game build %u | vehicle events %s",
        kAddonVersion,
        api->abi_major,
        api->abi_minor,
        api->game_build,
        (entered > 0 && exited > 0) ? "ready" : "partial"
    );
    logMessage((entered > 0 && exited > 0) ? KEROSENE_LOG_INFO : KEROSENE_LOG_WARNING, message);
    api->notify(api->context, message);

    return KEROSENE_OK;
}

KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) {
    g_api = nullptr;
    g_page = 0;
    g_have_last_vehicle = false;
}
}
