#pragma once
#include "../modules/esp_service.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace nfsmod::esp {
inline double VehicleDistance(const Entity& a, const Entity& b) {
    double squared=0;
    for (unsigned axis=0;axis<3;++axis) {
        const double delta=static_cast<double>(a.position[axis])-b.position[axis];
        squared+=delta*delta;
    }
    return std::sqrt(squared);
}
inline bool EstimateSpeed(const Entity& previous, const Entity& current,
                          std::uint64_t elapsedMs, double& result) {
    if (!current.identity || previous.identity!=current.identity ||
        previous.slot!=current.slot || elapsedMs<30 || elapsedMs>250) return false;
    result=VehicleDistance(previous,current)*1000.0/static_cast<double>(elapsedMs);
    return std::isfinite(result);
}
struct VehicleListRow { const Entity* entity; double distanceMeters; };
inline std::vector<VehicleListRow> NearbyVehicles(const Snapshot& snapshot,double metersPerUnit) {
    std::vector<VehicleListRow> rows;
    if (!snapshot.selectionValidated || !std::isfinite(metersPerUnit) || metersPerUnit<=0) return rows;
    const Entity* selected=nullptr;
    for (const auto& entity:snapshot.entities)
        if (entity.selected) { selected=&entity; break; }
    if (!selected || !selected->observedAt || snapshot.at<selected->observedAt ||
        snapshot.at-selected->observedAt>=250) return rows;
    for (const auto& entity:snapshot.entities) {
        if (entity.selected) continue;
        const double distance=VehicleDistance(*selected,entity)*metersPerUnit;
        if (std::isfinite(distance)) rows.push_back({&entity,distance});
    }
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b) {
        return a.distanceMeters==b.distanceMeters ? a.entity->slot<b.entity->slot :
            a.distanceMeters<b.distanceMeters;
    });
    return rows;
}
}
