#pragma once
#ifdef NFSMOD_ESP_LIVE
namespace nfsmod::esp { class VehicleSessionTelemetry; struct Snapshot; struct VehicleRecords; }
#endif
namespace nfsmod::ui {
#ifdef NFSMOD_ESP_LIVE
esp::VehicleSessionTelemetry& VehicleSession();
const esp::Snapshot* CurrentVehicleSnapshot();
esp::VehicleRecords& Records();
bool SaveRecords();
#endif
void UpdateEspToggle(bool focused, bool positionDemand, bool visible, bool allowToggle);
bool EspHudActive();
void DrawEspHud(bool visible);
void DrawEspControls();
#ifdef NFSMOD_LAN
void DrawLanControls();
void DrawMapControls();
void DrawArcade();
bool LanActive();
bool MapVisible();
#endif
}
