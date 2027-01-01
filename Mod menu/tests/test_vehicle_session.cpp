#include "../core/vehicle_session.h"
#include "../core/vehicle_records.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nfsmod::esp;

static void Sample(VehicleSessionTelemetry& session, Snapshot& snapshot,
                  Entity& entity, std::uint64_t at, float speed, std::uint64_t nowOffset = 0) {
    snapshot.at = at;
    entity.observedAt = at;
    entity.speedKmh = speed;
    session.Update(snapshot, at + nowOffset);
}

int main() {
    RecentDrive plot;
    for (unsigned i=0;i<=400;++i) plot.Add({100*i,float(i),0,false});
    assert(plot.count==301 && plot.Get(0).at==10000 && plot.Mean()==250);
    plot.Add({40001,999,0,false});
    assert(plot.Get(300).speed==400);
    plot.Clear(); assert(!plot.count);
    puts("OK 16.30: history limit, average and sample spacing");
    VehicleSessionTelemetry session;
    Snapshot snapshot;
    snapshot.managerIdentity = 10;
    snapshot.selectionValidated = true;
    snapshot.entities.resize(1);
    auto& player = snapshot.entities.front();
    player.identity = 20;
    player.selected = true;
    player.speedKmhValid = true;

    Sample(session, snapshot, player, 1000, 0);
    assert(session.speedValid && !session.Armed());
    for (unsigned at = 1100; at <= 1500; at += 100)
        Sample(session, snapshot, player, at, 0);
    assert(session.Armed());
    Sample(session, snapshot, player, 1600, 5);
    assert(session.Running());
    for (unsigned step = 1; step <= 5; ++step)
        Sample(session, snapshot, player, 1600 + 100 * step, 5.f + 9.f * step);
    for (unsigned step = 1; step <= 5; ++step)
        Sample(session, snapshot, player, 2100 + 100 * step, 50.f + 10.f * step);
    assert(session.bestZeroToHundredValid);
    assert(std::abs(session.bestZeroToHundredSeconds - 1.1) < 0.002);
    for (unsigned step = 1; step <= 10; ++step)
        Sample(session, snapshot, player, 2600 + 100 * step, 100.f + 10.f * step);
    assert(!session.Running());
    assert(session.bestZeroToTwoHundredValid && session.bestHundredToTwoHundredValid);
    assert(std::abs(session.bestZeroToTwoHundredSeconds - 2.1) < 0.002);
    assert(std::abs(session.bestHundredToTwoHundredSeconds - 1.0) < 0.002);
    assert(session.maximumSpeedValid && session.maximumSpeedKmh == 200);
    assert(session.accelerationValid && session.peakAccelerationValid);
    const double savedDistance = session.distanceKilometers;
    assert(std::abs(savedDistance - 201.5 / 3600.0) < 1e-8);

    player.speedKmhValid = false;
    Sample(session, snapshot, player, 3700, 210);
    assert(!session.speedValid && !session.accelerationValid);
    player.speedKmhValid = true;
    Sample(session, snapshot, player, 4000, 220);
    assert(session.distanceKilometers == savedDistance);
    assert(!session.Running() && !session.Armed());

    Sample(session, snapshot, player, 4100, 0);
    for (unsigned at = 4200; at <= 4600; at += 100)
        Sample(session, snapshot, player, at, 0);
    assert(session.Armed());
    Sample(session, snapshot, player, 4700, 5);
    Sample(session, snapshot, player, 4800, 100);
    assert(session.bestZeroToHundredSeconds < 1.1);
    assert(session.Running());

    player.speedKmh = std::numeric_limits<float>::quiet_NaN();
    Sample(session, snapshot, player, 4900, player.speedKmh);
    assert(!session.speedValid && !session.Running());
    player.speedKmhValid = false;
    player.speedKmh = 12;
    Sample(session, snapshot, player, 5000, player.speedKmh);
    assert(!session.speedValid);
    player.speedKmhValid = true;
    player.identity = 21;
    Sample(session, snapshot, player, 5100, 12);
    assert(session.speedValid && session.maximumSpeedKmh == 12);
    assert(session.distanceKilometers == 0);
    assert(!session.bestZeroToHundredValid && !session.peakAccelerationValid);

    Sample(session, snapshot, player, 5200, 10, 250);
    assert(!session.speedValid);
    Sample(session, snapshot, player, 5300, 10);
    assert(session.speedValid);
    snapshot.managerIdentity = 11;
    Sample(session, snapshot, player, 5400, 30);
    assert(session.maximumSpeedKmh == 30 && session.distanceKilometers == 0);

    Sample(session, snapshot, player, 5650, 50);
    assert(session.distanceKilometers == 0 && !session.accelerationValid);
    Sample(session, snapshot, player, 5750, 40);
    assert(session.peakDecelerationValid && session.peakDecelerationMetersPerSecondSquared < 0);
    const auto beforeLoss = session.distanceKilometers;
    snapshot.selectionValidated = false;
    Sample(session, snapshot, player, 5850, 300);
    assert(!session.speedValid && session.maximumSpeedKmh == 50);
    snapshot.selectionValidated = true;
    Sample(session, snapshot, player, 5950, 30);
    assert(session.distanceKilometers == beforeLoss && !session.accelerationValid);

    // PATCH 15.30: braking distance 100 -> ~stop. Analytic scenario: crossing
    // 105→95 km/h then a constant 100 km/h per second deceleration with 100 ms
    // samples down to 2 km/h. The exact integral is 13.98611 m.
    Sample(session, snapshot, player, 6000, 40);
    Sample(session, snapshot, player, 6100, 70);
    Sample(session, snapshot, player, 6200, 105);
    assert(!session.bestBrakingMetersValid);
    for (unsigned step = 0; step <= 9; ++step)
        Sample(session, snapshot, player, 6300 + 100 * step, 95.f - 10.f * step);
    Sample(session, snapshot, player, 7300, 2);
    assert(session.bestBrakingMetersValid);
    assert(std::abs(session.bestBrakingMeters - 13.98611) < 0.01);

    // Re-acceleration aborts the measurement and never replaces the best.
    Sample(session, snapshot, player, 7400, 110);
    Sample(session, snapshot, player, 7500, 96);
    Sample(session, snapshot, player, 7600, 120);
    assert(session.bestBrakingMetersValid);
    assert(std::abs(session.bestBrakingMeters - 13.98611) < 0.01);

    // A crash-style stop (105→50→2) lands below the 10 m floor and is discarded.
    Sample(session, snapshot, player, 7700, 105);
    Sample(session, snapshot, player, 7800, 50);
    Sample(session, snapshot, player, 7900, 2);
    assert(session.bestBrakingMetersValid);
    assert(std::abs(session.bestBrakingMeters - 13.98611) < 0.01);

    // PATCH 15.30: per-model records.
    VehicleRecords records;
    assert(records.Valid() && !records.Find("BRAKER"));
    assert(records.Observe(nullptr, session) == false);
    assert(records.Observe("", session) == false);
    assert(records.Observe("BRAKER", session));  // creates the entry
    const auto* entry = records.Find("BRAKER");
    assert(entry);
    assert(!entry->zeroToHundredMs && !entry->zeroToTwoHundredMs && !entry->hundredToTwoHundredMs);
    assert(entry->brakingCentimeters == 1399);            // 13.98611 m
    assert(entry->topSpeedDeciKmh == 1200);               // 120 km/h
    assert(records.Valid());
    assert(!records.Observe("BRAKER", session));          // nothing improved
    assert(records.Find("BRAKER") == entry);
    records.Clear("BRAKER");
    assert(!records.Find("BRAKER"));
    assert(records.Observe("BRAKER", session));           // fresh entry again
    assert(records.Find("BRAKER"));
    records.Clear("BRAKER");
    char name[8];
    for (unsigned index = 0; index < VehicleRecords::kCapacity; ++index) {
        sprintf_s(name, "M%02u", index);
        assert(records.Observe(name, session));
    }
    assert(!records.Observe("EXTRA", session));           // table full
    records.version = 2;
    assert(!records.Valid());

    session.Reset();
    assert(!session.speedValid && !session.maximumSpeedValid && !session.Armed());
    assert(!session.bestBrakingMetersValid);
}
