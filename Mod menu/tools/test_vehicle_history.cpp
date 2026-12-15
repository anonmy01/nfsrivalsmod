#include "../core/vehicle_history.h"
#include <cmath>
#include <cassert>
#include <iostream>
#include <limits>
#include <vector>

int main() {
    using namespace nfsmod::esp;
    VehicleHistory history;
    Snapshot snapshot;
    snapshot.managerIdentity=1;
    Entity entity;
    entity.identity=100; entity.slot=2; entity.speedKmhValid=true; entity.speedKmh=36;
    auto publish=[&](std::uint64_t at) {
        snapshot.at=at; entity.observedAt=at; snapshot.entities={entity}; history.Update(snapshot,at);
    };
    publish(1000);
    auto track=history.Find(snapshot.entities[0]);
    assert(track && track->maximum==36 && !track->accelerationValid);
    entity.speedKmh=39.6f; publish(1100);
    track=history.Find(snapshot.entities[0]);
    assert(track && track->accelerationValid && std::abs(track->acceleration-10)<.001);
    history.Update(snapshot,1101);
    assert(history.Find(snapshot.entities[0])->maximum==39.6f);
    entity.speedKmhValid=false; publish(1200);
    assert(!history.Find(snapshot.entities[0])->accelerationValid);
    entity.speedKmhValid=true; entity.speedKmh=20; publish(1300);
    assert(!history.Find(snapshot.entities[0])->accelerationValid);
    entity.identity=101; publish(1400);
    assert(history.Find(snapshot.entities[0])->maximum==20);
    entity.speedKmh=10; publish(1650);
    assert(history.Find(snapshot.entities[0])->maximum==10);
    snapshot.managerIdentity=2; entity.speedKmh=5; publish(1750);
    assert(history.Find(snapshot.entities[0])->maximum==5);
    entity.speedKmh=std::numeric_limits<float>::quiet_NaN(); publish(1850);
    assert(!history.Find(snapshot.entities[0])->speedValid);
    for (unsigned i=0;i<200;++i) publish(1950+i*100);
    assert(history.Find(snapshot.entities[0])->maximum==5.f);
    Snapshot stale=snapshot; stale.at+=100; stale.entities[0].observedAt=stale.at;
    history.Update(stale,stale.at+250);
    assert(history.Find(snapshot.entities[0]));
    Snapshot future=stale; future.at+=1000;
    history.Update(future,stale.at);
    assert(history.Find(snapshot.entities[0]));
    Entity slow,fast,missing;
    slow.slot=1; fast.slot=2; missing.slot=3;
    slow.speedKmhValid=fast.speedKmhValid=true; slow.speedKmh=50; fast.speedKmh=100;
    std::vector<VehicleListRow> rows={{&missing,1},{&slow,2},{&fast,3}};
    SortVehicles(rows,VehicleOrder::Speed);
    assert(rows[0].entity==&fast && rows[1].entity==&slow && rows[2].entity==&missing);
    std::cout<<"vehicle history: continuity, identity, gaps, stale/future, bounds and speed ordering passed\n";
}
