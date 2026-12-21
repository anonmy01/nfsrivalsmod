#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace nfsmod::esp {

enum class WorkerPhase { Missing, Starting, Idle, Identity, Camera, Entities, Published, Stopped, Failed };
struct Diagnostics {
    WorkerPhase phase = WorkerPhase::Missing;
    bool demanded = false;
    std::uint64_t heartbeatAge = 0, published = 0;
};
Diagnostics GetDiagnostics();
const char* PhaseText(WorkerPhase phase);

enum class VehicleRole { Unknown, Traffic, Racer, Police };
struct Entity {
    std::uint32_t slot = 0;
    bool selected = false;
    std::array<float, 3> position{};
    std::array<float, 3> forward{};
    bool forwardValid = false;
    float roll = 0;
    std::uintptr_t identity = 0;
    std::uint64_t observedAt = 0;
    // Unknown until a build-specific instance link has been demonstrated.
    VehicleRole role = VehicleRole::Unknown;
    bool speedValid = false, healthValid = false;
    double speedUnitsPerSecond = 0;
    // Physical getter magnitude converted by its demonstrated km/h consumer.
    // Independent of the transform-derived estimate and its unknown scale.
    bool speedKmhValid = false;
    float speedKmh = 0;
    std::array<float,3> velocity{};
    bool velocityValid = false;
    float rpm=-1, nitro=-1;
    int gearCode=-1;
    float health = 0;
    bool healthCandidateValid = false;
    float healthCandidate = 0, healthMaximumCandidate = 0;
    std::string model;
    // PATCH 15.20: static-study fields (nfs14estudos); each needs runtime
    // validation before promotion. Invalid reads keep the defaults below.
    bool nitroRealValid = false;
    float nitroQuantity = 0, nitroConsumption = 0, nitroRecharge = 0, nitroCapacity = 0;
    unsigned nitroState = 0xFFFFFFFFu;
    bool nitroBuildupValid = false;
    float nitroHighSpeedThreshold = 0, nitroBoostDrift = 0, nitroBoostDraft = 0;
    float nitroBoostNearMiss = 0, nitroBoostNearMissOncoming = 0, nitroBoostTakedown = 0;
    float nitroCollisionDisable = 0;
    // PATCH 15.30 fase D: campos vivos (docs/FASE_D_ENTRADA_VIVA_20261219.md).
    // Defaults inválidos até a leitura gated passar; semântica candidata até a
    // prova por comando do roteiro fase_d_verificacao.
    bool nosUseValid = false;           // S+0x4C0 reproduziu S+0x2E0 ao vivo
    bool nosUse = false;
    bool nosTorqueFactorValid = false;  // S+0x2F4 multiplicador de resultado
    float nosTorqueFactor = 0;
    bool nosConfigExtraValid = false;   // config+0x38/+0x3C escalares ao vivo
    float nosTorqueBoost = 0, nosGripIncrease = 0;
    bool nosDataGateOk = false;         // S+0x10 vtable 0x160B6A0
    bool healthAltValid = false;        // S+0x2D0 -> componente de saúde genérico
    float healthAltCurrent = 0, healthAltMaximum = 0;
    bool liveInputValid = false;        // R+0x170/0x198/0x184/0x1D4 (candidatos)
    float steerInput = 0, brakeInput = 0, throttleAxis = 0;
    bool speedScalarValid = false;      // B+0x294 (m/s), cruzada com speedKmh
    float speedScalarMps = 0, speedSignedMps = 0;
    bool engineRotationValid = false;   // R+0x1A0 (candidato a rotação do motor)
    float engineRotation = 0;
    bool brakeForceValid = false;       // B+0x2D4 força longitudinal de frenagem
    float brakeForceLong = 0;
    std::string nameId;
    struct WeaponInfo {
        std::string name;
        unsigned level = 0, slot = 0;
        float cooldown = 0;
        bool holdAndRelease = false;    // Data+0xA4 (WORLD_NEXT: consumidor 0x77AE10)
    };
    std::vector<WeaponInfo> weapons;
    bool weaponsValid = false;
};

struct Snapshot {
    // GetTickCount64 milliseconds; consumers must reject stale snapshots.
    std::uint64_t at = 0;
    double readMilliseconds = 0;
    std::uint32_t rejected = 0;
    bool cameraValid = false;
    std::array<float,16> cameraPose{};
    float cameraFov=0;
    bool cameraHeadingValid = false;
    std::string cameraStatus, entityStatus;
    std::array<float, 16> viewProjection{};
    std::array<float, 3> cameraPosition{};
    std::array<float, 3> cameraForward{};
    // PATCH 15.20: view-block parameters for the telemetry/camera diagnostics.
    bool cameraParamsValid = false;
    float cameraFovRadians = 0, cameraNear = 0, cameraFar = 0, cameraAspect = 0;
    bool cameraRebuilt = false; // VP reconstructed from parameters, not the cached VP
    std::vector<Entity> entities;
    // Occupied counts non-null slots, including objects rejected by validation.
    std::uint32_t capacity = 0, occupied = 0;
    bool selectionValidated = false;
    std::uintptr_t managerIdentity = 0;
};

// The overlay must pin its module before starting this process-lifetime worker.
bool StartWorker();
void RequestStop();
void Heartbeat(bool demanded);
std::shared_ptr<const Snapshot> TrySnapshot();

} // namespace nfsmod::esp
