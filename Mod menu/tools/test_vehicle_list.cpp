#include "../core/vehicle_list.h"
#include "../core/vehicle_display_cache.h"
#include "../core/esp_math.h"
#include "../core/esp_offsets.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <memory>
#include <vector>

int main() {
    using namespace nfsmod::esp;
    Snapshot snapshot;
    snapshot.at=100;
    snapshot.selectionValidated=true;
    Entity local; local.selected=true; local.identity=1; local.observedAt=100;
    Entity traffic; traffic.identity=2; traffic.role=VehicleRole::Traffic; traffic.position={1,0,0};
    Entity unknown; unknown.identity=3; unknown.position={2,0,0};
    Entity racer; racer.slot=3; racer.identity=4; racer.role=VehicleRole::Racer; racer.position={3,4,0};
    Entity police; police.slot=4; police.identity=5; police.role=VehicleRole::Police; police.position={0,0,3};
    snapshot.entities={local,traffic,unknown,racer,police};
    auto rows=NearbyVehicles(snapshot,1.0);
    if (rows.size()!=4 || rows[0].entity->identity!=2 || rows[0].distanceMeters!=1 ||
        rows[1].entity->identity!=3 || rows[2].entity->identity!=5 ||
        rows[3].entity->identity!=4 || rows[3].distanceMeters!=5) return 1;
    auto meters=NearbyVehicles(snapshot,2.0);
    if (meters.size()!=4 || meters[0].distanceMeters!=2 || meters[3].distanceMeters!=10) return 2;
    auto configured=NearbyVehicles(snapshot,off::PositionMetersPerUnit);
    if (configured.size()!=4 || std::fabs(configured[3].distanceMeters-5.0)>1e-6) return 3;
    auto staleSelection=snapshot;
    staleSelection.at=351;
    if (!NearbyVehicles(staleSelection,1.0).empty()) return 4;
    snapshot.selectionValidated=false;
    if (!NearbyVehicles(snapshot,1.0).empty()) return 5;
    snapshot.selectionValidated=true;
    snapshot.entities[0].selected=false;
    if (!NearbyVehicles(snapshot,1.0).empty()) return 6;
    Entity moved=racer; moved.position={6,8,0};
    double speed=0;
    if (!EstimateSpeed(racer,moved,100,speed) || std::fabs(speed-50)>1e-6) return 7;
    moved.identity=10;
    if (EstimateSpeed(racer,moved,100,speed)) return 8;
    moved.identity=racer.identity;
    if (EstimateSpeed(racer,moved,0,speed) || EstimateSpeed(racer,moved,251,speed)) return 9;
    Matrix transform{1,0,0,0, 0,1,0,0, 0,0,2,0, 10,20,30,1};
    std::array<float,3> forward{};
    if (!VehicleForward(transform,forward) || std::fabs(forward[2]-1.f)>1e-6f) return 10;
    transform[8]=transform[9]=transform[10]=0;
    if (VehicleForward(transform,forward)) return 11;
    VehicleDisplayCache cache;
    auto valid=std::make_shared<Snapshot>();
    valid->managerIdentity=100; valid->at=1000; valid->selectionValidated=true;
    local.observedAt=1000; racer.observedAt=1000;
    valid->entities={local,racer};
    if (cache.Update(valid,1000).entities.size()!=2) return 12;
    auto partial=std::make_shared<Snapshot>(*valid);
    partial->at=1067; partial->entities={local}; partial->entities[0].observedAt=1067;
    if (cache.Update(partial,1067).entities.size()!=2) return 13;
    if (cache.Update(partial,1249).entities.size()!=2) return 14;
    if (cache.Update(partial,1250).entities.size()!=1) return 15;
    auto selectionLost=std::make_shared<Snapshot>(*partial);
    selectionLost->at=1251; selectionLost->selectionValidated=false;
    selectionLost->entities={racer}; selectionLost->entities[0].observedAt=1251;
    const auto& noSelection=cache.Update(selectionLost,1251);
    if (noSelection.selectionValidated || std::any_of(noSelection.entities.begin(),
        noSelection.entities.end(),[](const auto& entity) { return entity.selected; })) return 16;
    auto replaced=std::make_shared<Snapshot>(*partial);
    replaced->at=1260; replaced->entities[0].identity=123; replaced->entities[0].observedAt=1260;
    if (cache.Update(replaced,1260).entities[0].identity!=123) return 17;
    auto changed=std::make_shared<Snapshot>(); changed->managerIdentity=101; changed->at=1270;
    if (!cache.Update(changed,1270).entities.empty()) return 18;
    VehicleDisplayCache raced;
    if (!raced.Update(valid,999).entities.empty()) return 19;
    if (raced.Update(valid,1000).entities.size()!=2) return 20;
    auto future=std::make_shared<Snapshot>(*partial);
    future->at=1066;
    if (raced.Update(future,1066).entities[0].observedAt!=1000) return 21;
    if (raced.Update(future,1067).entities[0].observedAt!=1067) return 22;
    std::cout<<"vehicle list: all roles, nearest-first metric conversion, heading basis and cache behavior checked\n";
}
