#pragma once
#include "vehicle_list.h"
#include <algorithm>
#include <array>

namespace nfsmod::esp {
enum class VehicleOrder { Distance, Speed };
inline void SortVehicles(std::vector<VehicleListRow>& rows,VehicleOrder order) {
    if (order!=VehicleOrder::Speed) return;
    std::stable_sort(rows.begin(),rows.end(),[](const auto& a,const auto& b) {
        const bool av=a.entity->speedKmhValid,bv=b.entity->speedKmhValid;
        if (av!=bv) return av;
        return av && a.entity->speedKmh>b.entity->speedKmh;
    });
}
struct VehicleTrack {
    std::uintptr_t identity=0;
    std::uint64_t at=0;
    bool speedValid=false,accelerationValid=false,maximumValid=false;
    float speed=0,maximum=0;
    double acceleration=0;
};
// Render-thread history; never feeds retained observations back to the reader.
// Reset on identity change or a gap beyond the original 250 ms validity.
class VehicleHistory {
public:
    void Update(const Snapshot& snapshot,std::uint64_t now) {
        if (!snapshot.managerIdentity || snapshot.at>now || now-snapshot.at>=250) return;
        if (manager_!=snapshot.managerIdentity) {
            tracks_={}; manager_=snapshot.managerIdentity; last_=0;
        }
        if (snapshot.at<=last_) return;
        last_=snapshot.at;
        for (const auto& entity:snapshot.entities) {
            if (entity.slot>=tracks_.size() || !entity.identity || !entity.observedAt ||
                entity.observedAt>now || now-entity.observedAt>=250) continue;
            auto& track=tracks_[entity.slot];
            if (track.identity!=entity.identity || entity.observedAt<track.at ||
                entity.observedAt-track.at>=250) track={};
            if (track.at==entity.observedAt) continue;
            const auto elapsed=entity.observedAt-track.at;
            const bool valid=entity.speedKmhValid && std::isfinite(entity.speedKmh) && entity.speedKmh>=0;
            track.accelerationValid=valid && track.speedValid && elapsed>=30 && elapsed<250;
            if (track.accelerationValid)
                track.acceleration=(entity.speedKmh-track.speed)/3.6*1000.0/static_cast<double>(elapsed);
            if (valid) {
                track.maximum=track.maximumValid?(std::max)(track.maximum,entity.speedKmh):entity.speedKmh;
                track.maximumValid=true;
            }
            track.speedValid=valid; track.speed=entity.speedKmh;
            track.at=entity.observedAt; track.identity=entity.identity;
        }
    }
    const VehicleTrack* Find(const Entity& entity) const {
        if (entity.slot>=tracks_.size()) return nullptr;
        const auto& track=tracks_[entity.slot];
        return track.identity==entity.identity && track.at==entity.observedAt?&track:nullptr;
    }
private:
    std::array<VehicleTrack,64> tracks_{};
    std::uintptr_t manager_=0;
    std::uint64_t last_=0;
};
} // namespace nfsmod::esp
