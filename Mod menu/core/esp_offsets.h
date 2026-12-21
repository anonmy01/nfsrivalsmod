#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

// PATCH: 2026-12-11. NFS14.exe 1.4.0.0 x64, SHA256 CF186CD4D3CC0A6A2626CB2DB3983689A63F7E0EAC4FE014C58141F7F6796839.
// Module locations are RVAs; the other values are member byte offsets.
// Regen: tools/esp_camera_root_20261211.py, esp_camera_math_20261211.py,
// esp_vehicle_focus_20261211.py, esp_manager_last_20261211.py.
// Proofs: docs/ESP_CAMERA_ROOT/MATH/VEHICLE_FOCUS_2026-12-11.md.
// Selected owner is observed through getter41E3A0; local identity is unconfirmed.
namespace nfsmod::esp::off {
inline constexpr std::uintptr_t Global=0x1D03578, Context=0x60, Selected=0x110;
inline constexpr std::uintptr_t ManagerVtable=0x14387D0, Capacity=0x10, Table=0x118;
inline constexpr std::uintptr_t OwnerVtable=0x1438640, Target=0xA18;
inline constexpr std::uintptr_t OwnerSelectionFlags=0xA88, OwnerManagerBacklink=0xA58;
inline constexpr std::uint8_t OwnerSelectionMask=0x04;
inline constexpr std::uintptr_t VehicleVtable=0x152E290, TransformPointer=0x38;
// PATCH: 2026-12-12. WORLD_NEXT_20261212.md metadata/ctor and gated runtime
// docs/logs/vehicle_models_20261211_222046.json; Data reference revalidated per entity.
inline constexpr std::uintptr_t VehicleData=0x30, VehicleDataVtable=0x15F2470;
inline constexpr std::uintptr_t VehicleModelName=0x130;
inline constexpr std::size_t MaxModelBytes=192;
// PATCH: 2026-12-12. Empirical paired physical-speed/transform calibration:
// docs/ESP_METROS_HEADING_20261212.md, monitor_20261212_133615.json.
// Derived scale, not a module RVA or object-member offset; visual route check pending.
inline constexpr float PositionMetersPerUnit=1.0f;
// PATCH: 2026-12-11. Static constructors/getters and component lookup 0x752980;
// docs/logs/enemy_classification_research.md. Runtime driving validation pending.
inline constexpr std::uintptr_t RacerComponentVtable=0x15415D0, CopComponentVtable=0x154F250;
inline constexpr std::uintptr_t TrafficComponentVtable=0x1568420;
inline constexpr std::uintptr_t ComponentCount=8, ComponentEntries=0x10;
// PATCH: 2026-12-12. research_capture.json / monitor_20261211_2334.json;
// candidate semantics only, pending synchronized damage/repair correlation.
inline constexpr std::uintptr_t HealthComponentVtable=0x1566E80;
inline constexpr std::uintptr_t HealthCurrent=0x20, HealthMaximum=0x24;
// PATCH 15.20: static-study offsets from nfs14estudos/MOD_MENU_OFFSETS_REFERENCE.md;
// runtime validation pending. Reading only, never written.
inline constexpr std::uintptr_t NosQuantity=0x2F0, NosConsumption=0x2E8, NosRecharge=0x2EC, NosState=0x2E0;
inline constexpr std::uintptr_t NosDataLink=0x10, NosConfigLink=0x2B8, NosBuildupLink=0x2C0;
inline constexpr std::uintptr_t NosConfigVtable=0x14CD1A8, NosConfigCapacity=0x18;
inline constexpr std::uintptr_t NosBuildupVtable=0x14CD0E8, BuildupDrift=0x18, BuildupDraft=0x1C;
inline constexpr std::uintptr_t BuildupNearMiss=0x20, BuildupNearMissOncoming=0x24;
inline constexpr std::uintptr_t BuildupCollisionDisable=0x48, BuildupHighSpeed=0x4C, BuildupTakedown=0x60;
inline constexpr std::uintptr_t WeaponSystemVtable=0x1521E50, WeaponBegin=0x2B8, WeaponEnd=0x2C0;
inline constexpr std::uintptr_t WeaponEntityVtable=0x1571330, WeaponDataVtable=0x16072F8, WeaponData=0x30, WeaponStringId=0x80;
inline constexpr std::uintptr_t WeaponUpgradeLevel=0x328, WeaponSlotId=0x6E8, WeaponCooldownCache=0x6F8;
inline constexpr std::size_t WeaponMax=4, WeaponNameBytes=96;
inline constexpr std::uintptr_t VehicleNameId=0x138, VehicleNameSid=0xF0;
inline constexpr float MphPerMs=2.236989974975586f;
// PATCH: 2026-12-12. docs/SPEED_KMH_20261212.md: physical vector and gates.
// Component/physics/state offsets belong to distinct objects, not the entity.
inline constexpr std::uintptr_t RaceVehicleComponentVtable=0x15404A0, NosComponentVtable=0x1540750;
inline constexpr std::uintptr_t TransmissionVtable=0x1540E80, TransmissionData=0x70, NitroRatio=0x510;
inline constexpr std::uintptr_t RaceVehiclePhysics=0x258, NosPhysics=0x2D8;
inline constexpr std::uintptr_t SpeedPhysicsVtable=0x14D0790, SpeedGetterSlot=0x580, SpeedGetter=0x579FB0;
inline constexpr std::uintptr_t SpeedPhysicsQ=0x168, SpeedQH=0xF8, SpeedHR=0x30;
inline constexpr std::uintptr_t SpeedRK=0x128, SpeedStateBits=0x32, SpeedKind=0x160, SpeedVector=0x230;
inline constexpr std::size_t MaxSlots=64;
inline constexpr std::uintptr_t CameraAnchor=0x1A4A6E8;
inline constexpr std::uintptr_t ViewManager=0x1D06058, ViewTable=8, ViewTotal=0x10;
inline constexpr std::uintptr_t ViewObjectType=0x1435470, ViewPose=0xE50;
inline constexpr std::intptr_t CameraStackSlot=-0x130;
inline constexpr std::uintptr_t CameraOwnerVtable=0x13CBF00, RendererVtable=0x1507110;
inline constexpr std::array<std::uintptr_t,4> RendererChain{0x58,0xD8,0x1E8,0x30};
inline constexpr std::uintptr_t ViewCount=0x214, ViewStride=0x32A00, CameraCurrent=0x850;
inline constexpr std::uintptr_t CameraHomogeneous=0x290, View=0x210, Projection=0x2D0;
inline constexpr std::uintptr_t ViewProjection=0x3D0, Dirty=0x90;
// PATCH 15.20: view-block parameters (CinebotCamera study); diagnostics + rebuild input.
inline constexpr std::uintptr_t ViewMode=0x60, ViewFovRadians=0x64, ViewNear=0x6C, ViewFar=0x70;
inline constexpr std::uintptr_t ViewAspect=0x74, ViewObliqueFlag=0x88;
// PATCH 15.30 fase D: campos vivos provados/correlacionados em 19/12 com o jogo
// aberto (docs/FASE_D_ENTRADA_VIVA_20261219.md). Somente leitura; cada leitura
// é gated e invalidável; semântica candidata até a prova por comando.
inline constexpr std::uintptr_t NosUseIndicator=0x4C0, NosTorqueFactor=0x2F4;
inline constexpr std::uintptr_t NosConfigTorqueBoost=0x38, NosConfigGripIncrease=0x3C;
inline constexpr std::uintptr_t NosDataVtable=0x160B6A0, NosHealthLink=0x2D0;
inline constexpr std::uintptr_t WeaponHoldAndRelease=0xA4;
// Cadeia B/Q/H/R/K: B=[race+0x258|nos+0x2D8]; campos vivos amostrados.
inline constexpr std::uintptr_t SpeedScalarMps=0x294, SpeedScalarMpsCopy=0x298;
inline constexpr std::uintptr_t SpeedSignedMps=0x2A0, SpeedSignedMpsCopy=0x2D8;
inline constexpr std::uintptr_t BrakeForceLong=0x2D4;
inline constexpr std::uintptr_t InputSteerA=0x170, InputSteerB=0x198;
inline constexpr std::uintptr_t InputBrake=0x184, InputAxis=0x1D4, InputAxisCopy=0x1E4;
inline constexpr std::uintptr_t EngineRotation=0x1A0;
}
