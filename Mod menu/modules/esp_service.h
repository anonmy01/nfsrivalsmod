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
