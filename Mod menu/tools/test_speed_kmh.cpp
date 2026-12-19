#include "../modules/esp_service.cpp"
#include "../core/vehicle_display_cache.h"
#include <cstdlib>
#include <iostream>
#include <functional>

namespace nfsmod::telemetry {
IdentityCache::~IdentityCache() {}
Identity IdentityCache::Check(const Catalog&) { std::abort(); }
}
namespace nfsmod::log {
void Info(const char*,...) {}
void Error(const char*,...) {}
}

namespace {
using namespace nfsmod::esp;
void Require(bool condition,const char* message) {
    if (!condition) { std::cerr<<message<<'\n'; std::exit(1); }
}
template<class T> void Store(Address address,const T& value) {
    std::memcpy(reinterpret_cast<void*>(address),&value,sizeof(value));
}
struct Fixture {
    // Owned synthetic memory only; never discover a game process or start worker.
    Address module=0;
    alignas(8) std::array<unsigned char,0x300> component{},b{},q{},h{},r{},k{};
    alignas(8) std::array<unsigned char,0x40> storage{};
    Fixture() {
        module=reinterpret_cast<Address>(VirtualAlloc(nullptr,0x1600000,
            MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
        Require(module!=0,"synthetic module allocation");
        Reset();
    }
    ~Fixture() { readRegions.clear(); VirtualFree(reinterpret_cast<void*>(module),0,MEM_RELEASE); }
    Address C() { return reinterpret_cast<Address>(component.data()); }
    Address B() { return reinterpret_cast<Address>(b.data()); }
    Address Q() { return reinterpret_cast<Address>(q.data()); }
    Address H() { return reinterpret_cast<Address>(h.data()); }
    Address R() { return reinterpret_cast<Address>(r.data()); }
    Address K() { return reinterpret_cast<Address>(k.data()); }
    Address Storage() { return reinterpret_cast<Address>(storage.data()); }
    SpeedSource Source() { return {Storage()+off::ComponentEntries+8,C(),module+off::RaceVehicleComponentVtable}; }
    void Reset(bool nos=false) {
        component.fill(0); b.fill(0); q.fill(0); h.fill(0); r.fill(0); k.fill(0); storage.fill(0);
        storage[off::ComponentCount]=1;
        Store(Storage()+off::ComponentEntries+8,C());
        Store(C(),module+(nos?off::NosComponentVtable:off::RaceVehicleComponentVtable));
        Store(C()+(nos?off::NosPhysics:off::RaceVehiclePhysics),B());
        Store(B(),module+off::SpeedPhysicsVtable);
        Store(module+off::SpeedPhysicsVtable+off::SpeedGetterSlot,module+off::SpeedGetter);
        Store(B()+off::SpeedPhysicsQ,Q()); Store(Q()+off::SpeedQH,H());
        Store(H()+off::SpeedHR,R()); Store(R()+off::SpeedRK,K());
        Store(K()+off::SpeedStateBits,std::uint8_t{4});
        Store(R()+off::SpeedKind,std::uint8_t{1});
        Store(R()+off::SpeedVector,std::array<float,4>{3,4,12,(std::numeric_limits<float>::quiet_NaN)()});
        readRegions.clear();
    }
    bool Speed(float& speed,const std::function<void()>& afterVector={}) {
        SpeedState state;
        return ReadPhysicalSpeed(module,Source(),speed,state,
            [&](Address base,Address offset,auto& value) {
                const bool ok=Read(base,offset,value);
                if (ok && base==R() && offset==off::SpeedVector && afterVector) afterVector();
                return ok;
            });
    }
    Entity Collect() {
        Candidate candidate;
        candidate.storage=Storage();
        candidate.header[off::ComponentCount]=1;
        ReadRole(module,candidate);
        return candidate.entity;
    }
};
}

int main() {
    using namespace nfsmod::esp;
    Fixture f;
    float speed=-1;
    Require(f.Speed(speed) && std::fabs(speed-46.8f)<0.0001f,"XYZ magnitude km/h; ignore NaN W");
    auto c=f.Collect();
    Require(c.velocityValid && c.velocity==std::array<float,3>{3,4,12},"physical XYZ survives collection");
    Require(c.speedKmhValid && !c.speedValid && c.speedUnitsPerSecond==0,"ReadRole discovers C; independent units");
    f.Reset(true);
    auto s=f.Collect();
    Require(s.speedKmhValid && std::fabs(s.speedKmh-46.8f)<0.0001f,"ReadRole discovers NOS S");
    f.Reset();
    Store(f.R()+off::SpeedVector,std::array<float,3>{0,0,0});
    Require(f.Speed(speed) && speed==0,"valid standstill");
    auto rejected=[&](const char* name,const std::function<void()>& change) {
        f.Reset(); change(); speed=123;
        Require(!f.Speed(speed) && speed==0,name);
        Require(!f.Collect().speedKmhValid,"invalid physics leaves Entity invalid");
    };
    rejected("component replaced",[&] { Store(f.Source().entry,f.B()); });
    rejected("component vtable mismatch",[&] { Store(f.C(),f.module); });
    rejected("physics vtable mismatch",[&] { Store(f.B(),f.module); });
    rejected("getter slot mismatch",[&] { Store(f.module+off::SpeedPhysicsVtable+off::SpeedGetterSlot,f.module); });
    rejected("null B",[&] { Store(f.C()+off::RaceVehiclePhysics,Address{0}); });
    rejected("null Q",[&] { Store(f.B()+off::SpeedPhysicsQ,Address{0}); });
    rejected("null H",[&] { Store(f.Q()+off::SpeedQH,Address{0}); });
    rejected("null R",[&] { Store(f.H()+off::SpeedHR,Address{0}); });
    rejected("null K is fallback",[&] { Store(f.R()+off::SpeedRK,Address{0}); });
    rejected("zero state bits",[&] { Store(f.K()+off::SpeedStateBits,std::uint8_t{0xF3}); });
    rejected("kind 5",[&] { Store(f.R()+off::SpeedKind,std::uint8_t{5}); });
    for (float bad:{(std::numeric_limits<float>::quiet_NaN)(),
                    (std::numeric_limits<float>::infinity)(),(std::numeric_limits<float>::max)()}) {
        rejected("nonfinite input or overflow",[&] { Store(f.R()+off::SpeedVector,std::array<float,3>{bad,0,0}); });
    }
    for (const auto& mutation:std::vector<std::function<void()>>{
        [&] { Store(f.Source().entry,f.B()); },
        [&] { Store(f.C(),f.module); },
        [&] { Store(f.C()+off::RaceVehiclePhysics,f.Q()); },
        [&] { Store(f.B(),f.module); },
        [&] { Store(f.module+off::SpeedPhysicsVtable+off::SpeedGetterSlot,f.module); },
        [&] { Store(f.B()+off::SpeedPhysicsQ,f.H()); },
        [&] { Store(f.Q()+off::SpeedQH,f.R()); },
        [&] { Store(f.H()+off::SpeedHR,f.K()); },
        [&] { Store(f.R()+off::SpeedRK,f.Q()); },
        [&] { Store(f.K()+off::SpeedStateBits,std::uint8_t{8}); },
        [&] { Store(f.R()+off::SpeedKind,std::uint8_t{2}); }}) {
        f.Reset(); speed=123;
        Require(!f.Speed(speed,mutation) && speed==0,"reject changed source/link/gate after vector");
    }
    f.Reset();
    SpeedState state;
    speed=123;
    Require(!ReadPhysicalSpeed(f.module,f.Source(),speed,state,
        [&](Address base,Address offset,auto& value) {
            return offset!=off::SpeedVector && Read(base,offset,value);
        }) && speed==0,"vector read failure");
    // Protect real synthetic vector memory: SEH rejects even a cached page.
    auto* page=static_cast<unsigned char*>(VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    Require(page!=nullptr,"synthetic vector page allocation");
    Store(f.H()+off::SpeedHR,reinterpret_cast<Address>(page));
    Store(reinterpret_cast<Address>(page)+off::SpeedRK,f.K());
    unsigned char probe=0;
    Require(ReadBlock(reinterpret_cast<Address>(page),&probe,1),"prime read region cache");
    DWORD old=0;
    Require(VirtualProtect(page,4096,PAGE_NOACCESS,&old)!=0,"protect vector page");
    Require(!f.Speed(speed),"unreadable chain rejected without crash");
    VirtualFree(page,0,MEM_RELEASE);
    f.Reset();
    Candidate pending;
    pending.storage=f.Storage(); pending.header[off::ComponentCount]=1;
    pending.entity.model="Car_Preserved";
    ReadRole(f.module,pending);
    Require(pending.entity.speedKmhValid,"valid pending publication");
    RevalidatePhysicalSpeed(f.module,pending);
    Require(pending.entity.speedKmhValid,"stable publication keeps speed");
    Store(f.K()+off::SpeedStateBits,std::uint8_t{8});
    RevalidatePhysicalSpeed(f.module,pending);
    Require(!pending.entity.speedKmhValid && pending.entity.speedKmh==0 && !pending.entity.velocityValid &&
        pending.entity.velocity==std::array<float,3>{} &&
        pending.entity.model=="Car_Preserved","publication invalidates speed only on late state change");
    f.Reset();
    VehicleDisplayCache cache;
    auto valid=std::make_shared<Snapshot>();
    valid->managerIdentity=1; valid->at=1000;
    c=f.Collect(); c.slot=1; c.identity=2; c.observedAt=1000; c.model="Car_Test_Model";
    valid->entities={c};
    Require(cache.Update(valid,1000).entities[0].speedKmhValid,"cache imports physical speed");
    auto failed=std::make_shared<Snapshot>(*valid);
    failed->at=1067; failed->entities[0].observedAt=1067;
    failed->entities[0].speedKmhValid=false; failed->entities[0].speedKmh=0;
    const auto& display=cache.Update(failed,1067);
    Require(!display.entities[0].speedKmhValid && display.entities[0].model=="Car_Test_Model",
        "failed speed replaces old km/h; preserve model");
    Require(cache.Update(failed,1317).entities.empty(),"existing freshness expiry");
    f.Reset();
    Store(f.C(),f.module+off::HealthComponentVtable);
    auto health=[&](float current,float maximum) {
        Store(f.C()+off::HealthCurrent,current);
        Store(f.C()+off::HealthMaximum,maximum);
        Candidate candidate;
        candidate.storage=f.Storage(); candidate.header[off::ComponentCount]=1;
        ReadRole(f.module,candidate); ReadHealthCandidate(f.module,candidate);
        return candidate;
    };
    auto candidate=health(75,100);
    Require(candidate.entity.healthCandidateValid && !candidate.entity.healthValid &&
        candidate.entity.healthCandidate==75 && candidate.entity.healthMaximumCandidate==100,
        "health stays explicitly candidate-only");
    Require(health(0,100).entity.healthCandidateValid,"zero current candidate is valid");
    Require(!health(-1,100).entity.healthCandidateValid && !health(101,100).entity.healthCandidateValid &&
        !health(0,0).entity.healthCandidateValid &&
        !health((std::numeric_limits<float>::quiet_NaN)(),100).entity.healthCandidateValid,
        "health bounds and finite checks");
    candidate=health(75,100);
    Store(f.Storage()+off::ComponentEntries+8,f.B());
    ReadHealthCandidate(f.module,candidate);
    Require(!candidate.entity.healthCandidateValid,"health source replacement invalidated");
    Store(f.Storage()+off::ComponentEntries+8,f.C());
    Store(f.Storage()+off::ComponentEntries+16+8,f.C());
    candidate={}; candidate.storage=f.Storage(); candidate.header[off::ComponentCount]=2;
    ReadRole(f.module,candidate); ReadHealthCandidate(f.module,candidate);
    Require(!candidate.entity.healthCandidateValid,"ambiguous health components rejected");
    // A role marker and the generic Health component coexist on the same
    // vehicle. The marker classifies the role; it is not a competing HP source.
    f.Reset();
    Store(f.C(),f.module+off::HealthComponentVtable);
    Store(f.C()+off::HealthCurrent,75.0f);
    Store(f.C()+off::HealthMaximum,100.0f);
    Store(f.B(),f.module+off::RacerComponentVtable);
    Store(f.Storage()+off::ComponentEntries+8,f.C());
    Store(f.Storage()+off::ComponentEntries+16+8,f.B());
    candidate={}; candidate.storage=f.Storage(); candidate.header[off::ComponentCount]=2;
    ReadRole(f.module,candidate); ReadHealthCandidate(f.module,candidate);
    Require(candidate.entity.role==VehicleRole::Racer,
        "role marker still classifies the vehicle as Racer");
    Require(candidate.entity.healthCandidateValid,
        "role marker and generic Health coexist without hiding HP");
    Require(candidate.entity.healthCandidate==75.0f &&
        candidate.entity.healthMaximumCandidate==100.0f,
        "generic Health values survive a coexisting role marker");
    std::cout<<"speed km/h: component discovery, XYZ conversion, gates, rereads, read failures and cache invalidation passed\n";
    std::cout<<"health candidate: bounds, identity replacement, ambiguity and role coexistence passed\n";
}
