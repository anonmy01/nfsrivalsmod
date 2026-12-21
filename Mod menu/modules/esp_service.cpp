#include "esp_service.h"
#include "../core/esp_offsets.h"
#include "../core/esp_math.h"
#include "../core/vehicle_list.h"
#include "../core/telemetry_identity.h"
#include "../core/telemetry_memory.h"
#include "../core/log.h"

#include <windows.h>
#include <atomic>
#include <cmath>
#include <cstring>
#include <limits>
#include <mutex>
#include <exception>
#include <utility>

namespace nfsmod::esp {
namespace {
using Address = std::uintptr_t;
static_assert(sizeof(Address) == 8, "ESP requires the validated AMD64 image");

struct State {
    std::atomic<bool> stop{false}, demand{false};
    std::atomic<ULONGLONG> heartbeat{0};
    std::mutex mutex;
    std::shared_ptr<const Snapshot> snapshot;
    std::atomic<WorkerPhase> phase{WorkerPhase::Starting};
    std::atomic<std::uint64_t> published{0};
};
// Same lifetime contract as performance_service: module pinned by the overlay,
// state never destroyed and no join/destructor work from DllMain.
std::atomic<State*> g_state{nullptr};

// Worker-only region cache, cleared before every collection. Guard the actual
// copy too: mappings/protection can change after VirtualQuery.
struct ReadRegion { Address begin,end; };
std::vector<ReadRegion> readRegions;
bool CopyObserved(Address address,void* output,std::size_t size) {
    __try { std::memcpy(output,reinterpret_cast<const void*>(address),size); return true; }
    __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool ReadBlock(Address address,void* output,std::size_t size) {
    if (!output || !size || address<0x10000 || address>(std::numeric_limits<Address>::max)()-size) return false;
    const Address end=address+size;
    for (Address cursor=address;cursor<end;) {
        bool cached=false;
        for (const auto& region:readRegions) {
            if (cursor>=region.begin && cursor<region.end) {
                cursor=region.end; cached=true; break;
            }
        }
        if (cached) continue;
        MEMORY_BASIC_INFORMATION info{};
        if (VirtualQuery(reinterpret_cast<const void*>(cursor),&info,sizeof(info))!=sizeof(info) ||
            info.State!=MEM_COMMIT || (info.Protect&(PAGE_GUARD|PAGE_NOACCESS))) return false;
        const DWORD protection=info.Protect&0xFF;
        if (protection!=PAGE_READONLY && protection!=PAGE_READWRITE && protection!=PAGE_WRITECOPY &&
            protection!=PAGE_EXECUTE_READ && protection!=PAGE_EXECUTE_READWRITE && protection!=PAGE_EXECUTE_WRITECOPY) return false;
        const Address begin=reinterpret_cast<Address>(info.BaseAddress);
        if (begin>(std::numeric_limits<Address>::max)()-info.RegionSize || begin+info.RegionSize<=cursor) return false;
        cursor=begin+info.RegionSize;
        readRegions.push_back({begin,cursor});
    }
    if (CopyObserved(address,output,size)) return true;
    readRegions.clear();
    return false;
}

bool Pointer(Address p) {
    return p >= 0x10000 && p <= 0x00007FFFFFFFFFFFULL && (p & 7) == 0;
}
bool Add(Address base, Address offset, Address& result) {
    if (base > (std::numeric_limits<Address>::max)() - offset) return false;
    result = base + offset;
    return true;
}
template<class T> bool Read(Address base, Address offset, T& value) {
    Address address = 0;
    if (!Add(base, offset, address)) return false;
    return ReadBlock(address,&value,sizeof(value));
}
bool Link(Address base, Address offset, Address& value) {
    return Pointer(base) && Read(base, offset, value) && Pointer(value);
}
bool Type(Address object, Address module, Address rva) {
    Address expected = 0, actual = 0;
    return Pointer(object) && Add(module, rva, expected) &&
        Read(object, 0, actual) && actual == expected;
}
bool Position(const Matrix& matrix) {
    for (unsigned i = 12; i != 15; ++i)
        if (!std::isfinite(matrix[i]) || std::fabs(matrix[i]) > 10000000.0f) return false;
    return true;
}

struct CameraRoot {
    Address anchor = 0, owner = 0;
    std::array<Address, 4> chain{};
    bool operator==(const CameraRoot& other) const {
        return anchor == other.anchor && owner == other.owner && chain == other.chain;
    }
};
bool ResolveCamera(Address module, CameraRoot& root) {
    if (!Link(module, off::CameraAnchor, root.anchor)) return false;
    Address slot = 0;
    // Avoid unsigned wrap for the stack-relative slot (including INTPTR_MIN).
    if (off::CameraStackSlot < 0) {
        const Address distance = static_cast<Address>(-(off::CameraStackSlot + 1)) + 1;
        if (root.anchor < distance) return false;
        slot = root.anchor - distance;
    } else if (!Add(root.anchor, static_cast<Address>(off::CameraStackSlot), slot)) return false;
    if (!Link(slot, 0, root.owner) || !Type(root.owner, module, off::CameraOwnerVtable)) return false;
    Address current = root.owner;
    for (std::size_t i = 0; i != root.chain.size(); ++i) {
        if (!Link(current, off::RendererChain[i], root.chain[i])) return false;
        current = root.chain[i];
    }
    return Type(current, module, off::RendererVtable);
}
void ReadViewPose(Address module, Snapshot& snapshot) {
    auto singleView=[&](Address& object) {
        Address manager=0,table=0;
        unsigned count=0;
        return Link(module,off::ViewManager,manager) && Read(manager,off::ViewTotal,count) && count==1 &&
            Link(manager,off::ViewTable,table) && Link(table,0,object) && Type(object,module,off::ViewObjectType);
    };
    struct ViewData {
        Matrix pose;
        float params[8];
        unsigned mode;
        float fov;
    } first{},second{};
    static_assert(sizeof(ViewData)==0x68);
    Address object=0,again=0;
    Matrix check{};
    if (!singleView(object) || !Read(object,off::ViewPose,first) || first.mode ||
        !PoseProjection(first.pose,first.fov,1.f,check) || !singleView(again) || object!=again ||
        !Read(again,off::ViewPose,second) || std::memcmp(&first,&second,sizeof(first))) return;
    for (const auto& car:snapshot.entities) if (car.selected && snapshot.selectionValidated) {
        const float distance=std::hypot(car.position[0]-first.pose[12],car.position[1]-first.pose[13],car.position[2]-first.pose[14]);
        if (!(distance<25.f)) return;
        snapshot.cameraPose=first.pose;
        snapshot.cameraFov=first.fov;
        snapshot.cameraStatus="Pose e FOV da vista unica, projecao reconstruida";
        return;
    }
}
void Camera(Address module, Snapshot& s) {
    s.cameraStatus = "Raiz/cadeia da camera indisponivel ou tipo divergente";
    CameraRoot root;
    if (!ResolveCamera(module, root)) return;
    const Address renderer = root.chain.back();
    std::uint32_t count = 0;
    if (!Read(renderer, off::ViewCount, count) || count < 1 || count > 2) {
        s.cameraStatus = "Contagem de vistas invalida"; return;
    }
    if (count != 1) {
        s.cameraStatus = "Duas vistas: selecao ativa ainda desconhecida"; return;
    }
    // Only view zero is admissible when the renderer has exactly one view.
    Address q = 0;
    if (!Add(renderer, off::CameraCurrent, q)) return;
    // PATCH 15.20: view-block parameters for the diagnostics panel. They are
    // inputs to the engine's projection builder, so they stay meaningful even
    // when the derived VP cache is marked dirty.
    std::uint32_t mode=0;
    float fovRadians=0,nearPlane=0,farPlane=0,aspect=0;
    std::uint8_t oblique=0;
    const bool paramsReadable =
        !Read(q,off::ViewMode,mode) ? false :
        (Read(q,off::ViewFovRadians,fovRadians) && Read(q,off::ViewNear,nearPlane) &&
         Read(q,off::ViewFar,farPlane) && Read(q,off::ViewAspect,aspect) &&
         Read(q,off::ViewObliqueFlag,oblique) &&
         std::isfinite(fovRadians) && std::isfinite(nearPlane) && std::isfinite(farPlane) &&
         std::isfinite(aspect) && nearPlane<farPlane);
    if (paramsReadable) {
        s.cameraFovRadians=fovRadians;
        s.cameraNear=nearPlane;
        s.cameraFar=farPlane;
        s.cameraAspect=aspect;
        s.cameraParamsValid=true;
    }
    std::uint8_t dirty = 0;
    // PATCH 15.20 revisada em 19/12: a reconstrução offline da VP foi removida.
    // CAMERA_NEXT_20261212.md (linhas 69, 137 e 161-163) mostra que o builder
    // 0x5A0530 consome também os pares Q+0x40/0x48, Q+0x80/0x84 e o sinal de
    // clip-W Q+0x89, com meia-altura e deslocamento vertical no ramo perspectiva;
    // FOV horizontal/vertical não demonstrado e +0x74 é aspecto de referência.
    // "Apenas FOV/aspecto não preserva todas as opções" — sem o builder completo
    // a reconstrução produziu projeção errada em pista. O diagnóstico de
    // parâmetros (FOV/near/far/aspecto) acima permanece.
    if (!Read(q, off::Dirty, dirty) || (dirty & 1)) {
        s.cameraStatus = "Cache da camera dirty ou ilegivel"; return;
    }
    Matrix transform{}, view{}, projection{}, vp{};
    if (!Read(q, off::CameraHomogeneous, transform) || !Read(q, off::View, view) ||
        !Read(q, off::Projection, projection) || !Read(q, off::ViewProjection, vp) ||
        !Position(transform) || !ValidCamera(transform, view, projection, vp)) {
        s.cameraStatus = "Matrizes da camera invalidas/incoerentes"; return;
    }
    CameraRoot again;
    std::uint32_t countAgain = 0;
    std::uint8_t dirtyAgain = 0;
    Matrix vpAgain{}, transformAgain{}, viewAgain{}, projectionAgain{};
    if (!ResolveCamera(module, again) || !(root == again) ||
        !Read(renderer, off::ViewCount, countAgain) || countAgain != count ||
        !Read(q, off::Dirty, dirtyAgain) || dirtyAgain != dirty || (dirtyAgain & 1) ||
        !Read(q, off::ViewProjection, vpAgain) || std::memcmp(vp.data(), vpAgain.data(), sizeof(vp)) != 0 ||
        !Read(q, off::CameraHomogeneous, transformAgain) || transformAgain != transform ||
        !Read(q, off::View, viewAgain) || viewAgain != view ||
        !Read(q, off::Projection, projectionAgain) || projectionAgain != projection) {
        s.cameraStatus = "Camera mudou durante a amostra"; return;
    }
    s.viewProjection = vp;
    s.cameraPosition = {transform[12], transform[13], transform[14]};
    s.cameraValid = true;
    s.cameraHeadingValid = CameraForward(transform,vp,s.cameraForward);
    s.cameraStatus = s.cameraHeadingValid
        ? "Cache coerente; direcao derivada da base e VP (validacao visual pendente)"
        : "Cache coerente; direcao da camera indeterminada";
}

struct ManagerRoot {
    Address global = 0, manager = 0, table = 0, selected = 0;
    std::uint32_t capacity = 0;
    bool selectionValidated = false;
    bool operator==(const ManagerRoot& other) const {
        return global == other.global && manager == other.manager && table == other.table &&
            selected == other.selected && capacity == other.capacity &&
            selectionValidated == other.selectionValidated;
    }
};
bool ResolveManager(Address module, ManagerRoot& root) {
    if (!Link(module, off::Global, root.global) || !Link(root.global, off::Context, root.manager) ||
        !Type(root.manager, module, off::ManagerVtable) ||
        !Read(root.manager, off::Capacity, root.capacity) || root.capacity > off::MaxSlots ||
        !Read(root.manager, off::Table, root.table) ||
        !Read(root.manager, off::Selected, root.selected)) return false;
    if ((root.capacity != 0 && !Pointer(root.table)) ||
        (root.selected != 0 && !Pointer(root.selected))) return false;
    if (root.selected) {
        std::uint8_t flags=0;
        Address backlink=0;
        root.selectionValidated = Type(root.selected, module, off::OwnerVtable) &&
            Read(root.selected, off::OwnerSelectionFlags, flags) &&
            (flags & off::OwnerSelectionMask) != 0 &&
            Read(root.selected, off::OwnerManagerBacklink, backlink) && backlink == root.manager;
    }
    return true;
}
struct SpeedSource { Address entry=0, object=0, vtable=0; };
struct SpeedState {
    Address b=0,q=0,h=0,r=0,k=0;
    std::uint8_t bits=0,kind=0;
    bool operator==(const SpeedState& other) const {
        return b==other.b && q==other.q && h==other.h && r==other.r && k==other.k &&
            bits==other.bits && kind==other.kind;
    }
};
// Reader injection keeps the real chain/gates testable with offline memory,
// including a source or state change between the vector and its revalidation.
template<class Reader>
bool ObserveSpeedState(Address module,const SpeedSource& source,SpeedState& state,Reader&& read) {
    Address object=0,vtable=0,expected=0,getter=0;
    const bool race=Add(module,off::RaceVehicleComponentVtable,expected) && source.vtable==expected;
    const bool nos=Add(module,off::NosComponentVtable,expected) && source.vtable==expected;
    if ((!race && !nos) || !Pointer(source.entry) || !Pointer(source.object) ||
        !read(source.entry,0,object) || object!=source.object ||
        !read(object,0,vtable) || vtable!=source.vtable) return false;
    auto link=[&](Address base,Address offset,Address& value) {
        return Pointer(base) && read(base,offset,value) && Pointer(value);
    };
    if (!link(object,race?off::RaceVehiclePhysics:off::NosPhysics,state.b) ||
        !read(state.b,0,vtable) || !Add(module,off::SpeedPhysicsVtable,expected) || vtable!=expected ||
        !read(vtable,off::SpeedGetterSlot,getter) || !Add(module,off::SpeedGetter,expected) || getter!=expected ||
        !link(state.b,off::SpeedPhysicsQ,state.q) || !link(state.q,off::SpeedQH,state.h) ||
        !link(state.h,off::SpeedHR,state.r) || !read(state.r,off::SpeedRK,state.k) ||
        !Pointer(state.k) || !read(state.k,off::SpeedStateBits,state.bits) ||
        ((state.bits>>2)&3)==0 || !read(state.r,off::SpeedKind,state.kind) || state.kind==5) return false;
    return true;
}
template<class Reader>
bool ReadPhysicalSpeed(Address module,const SpeedSource& source,float& speed,SpeedState& state,Reader&& read,
                       std::array<float,3>* velocity=nullptr) {
    // Never expose a prior valid value when any link, gate or arithmetic fails.
    speed=0;
    if (velocity) *velocity={};
    state=SpeedState{};
    SpeedState before,after;
    std::array<float,3> vector{};
    if (!ObserveSpeedState(module,source,before,read) || !read(before.r,off::SpeedVector,vector)) return false;
    for (float value:vector) if (!std::isfinite(value)) return false;
    if (!ObserveSpeedState(module,source,after,read) || !(before==after)) return false;
    const float xx=vector[0]*vector[0],yy=vector[1]*vector[1],zz=vector[2]*vector[2];
    const float xy=yy+xx,xyz=xy+zz;
    const float result=std::sqrt(xyz)*3.6f;
    if (!std::isfinite(result)) return false;
    state=before;
    speed=result;
    if (velocity) *velocity=vector;
    return true;
}
struct Candidate {
    Entity entity;
    Address owner = 0, target = 0, storage = 0;
    std::array<std::uint8_t, 16> header{};
    struct RoleComponent { Address entry, object, vtable; };
    std::vector<RoleComponent> roleComponents;
    SpeedSource speedSource;
    SpeedState speedState;
    SpeedSource healthSource;
    SpeedSource weaponSystem;
};
// PATCH 15.30 fase D: campos vivos da cadeia B/Q/H/R/K já validada pelo mod
// (docs/FASE_D_ENTRADA_VIVA_20261219.md). Reusa ObserveSpeedState para herdar
// todos os portões (vtable B, getter, bits, kind). Somente leitura; qualquer
// falha mantém os defaults inválidos. Semântica candidata até a prova por
// comando do roteiro fase_d_verificacao.
void ReadLivePhysics(Address module,Candidate& c) {
    auto& e=c.entity;
    SpeedState state;
    if (!ObserveSpeedState(module,c.speedSource,state,
        [](Address base,Address offset,auto& value) { return Read(base,offset,value); }))
        return;
    float steerA=0, steerB=0, brake=0, axis=0, axisCopy=0;
    if (Read(state.r,off::InputSteerA,steerA) && Read(state.r,off::InputSteerB,steerB) &&
        Read(state.r,off::InputBrake,brake) && Read(state.r,off::InputAxis,axis) &&
        Read(state.r,off::InputAxisCopy,axisCopy) &&
        std::isfinite(steerA) && std::isfinite(steerB) && std::isfinite(brake) &&
        std::isfinite(axis) && std::isfinite(axisCopy) &&
        std::fabs(steerA-steerB)<0.01f && std::fabs(axis-axisCopy)<0.01f &&
        steerA>=-1.2f && steerA<=1.2f && brake>=-0.01f && brake<=1.2f &&
        axis>=-1.2f && axis<=1.2f) {
        e.steerInput=steerA;
        e.brakeInput=brake;
        e.throttleAxis=axis;
        e.liveInputValid=true;
    }
    float rotation=0;
    if (Read(state.r,off::EngineRotation,rotation) && std::isfinite(rotation) &&
        std::fabs(rotation)<=20000) {
        e.engineRotation=rotation;
        e.engineRotationValid=true;
    }
    float scalar=0, signedSpeed=0, force=0;
    if (Read(state.b,off::SpeedScalarMps,scalar) && Read(state.b,off::SpeedSignedMps,signedSpeed) &&
        Read(state.b,off::BrakeForceLong,force) &&
        std::isfinite(scalar) && std::isfinite(signedSpeed) && std::isfinite(force) &&
        scalar>=0 && scalar<=200 && std::fabs(signedSpeed)<=200 && std::fabs(force)<=200) {
        // Cruzamento com a velocidade física validada: só publica se coerente.
        if (e.speedKmhValid && std::fabs(scalar*3.6f-e.speedKmh)<=0.15f*e.speedKmh+2.0f) {
            e.speedScalarMps=scalar;
            e.speedSignedMps=signedSpeed;
            e.speedScalarValid=true;
        }
        e.brakeForceLong=force;
        e.brakeForceValid=true;
    }
}
void ReadHealthCandidate(Address module,Candidate& c) {
    c.entity.healthCandidateValid=false;
    const auto& source=c.healthSource;
    Address object=0;
    std::array<float,2> values{};
    // PATCH 15.20: the per-role ClientRaceVehicleHealthComponent vtables are
    // accepted alongside the generic one; the maximum still comes from the
    // instance (+0x24), never from a per-faction constant.
    const bool healthType = source.object && (
        source.vtable==module+off::HealthComponentVtable ||
        source.vtable==module+off::RacerComponentVtable ||
        source.vtable==module+off::CopComponentVtable ||
        source.vtable==module+off::TrafficComponentVtable);
    if (!healthType || !Read(source.entry,0,object) || object!=source.object ||
        !Type(object,module,source.vtable-module) ||
        !Read(object,off::HealthCurrent,values) ||
        !std::isfinite(values[0]) || !std::isfinite(values[1]) ||
        values[1]<=0 || values[0]<0 || values[0]>values[1] ||
        !Read(source.entry,0,object) || object!=source.object ||
        !Type(object,module,source.vtable-module)) return;
    static_assert(off::HealthMaximum==off::HealthCurrent+sizeof(float));
    c.entity.healthCandidate=values[0];
    c.entity.healthMaximumCandidate=values[1];
    c.entity.healthCandidateValid=true;
}
void RevalidatePhysicalSpeed(Address module,Candidate& c) {
    if (!c.entity.speedKmhValid) return;
    SpeedState again;
    if (!ObserveSpeedState(module,c.speedSource,again,
        [](Address base,Address offset,auto& value) { return Read(base,offset,value); }) ||
        !(again==c.speedState)) {
        c.entity.speedKmhValid=false;
        c.entity.speedKmh=0;
        c.entity.velocityValid=false;
        c.entity.velocity={};
    }
}
void ReadModel(Address module, Candidate& c) {
    Address data=0,name=0;
    if (!Link(c.target,off::VehicleData,data) || !Type(data,module,off::VehicleDataVtable) ||
        !Read(data,off::VehicleModelName,name) || name<0x10000) return;
    std::string value;
    bool terminated=false;
    for (std::size_t i=0;i<off::MaxModelBytes;++i) {
        unsigned char ch=0;
        if (!Read(name,i,ch)) return;
        if (!ch) { terminated=true; break; }
        // Model identifiers observed in this build are printable ASCII.
        if (ch<32 || ch>126) return;
        value.push_back(static_cast<char>(ch));
    }
    Address again=0,nameAgain=0;
    if (!terminated || value.empty() || !Read(c.target,off::VehicleData,again) || again!=data ||
        !Type(data,module,off::VehicleDataVtable) || !Read(data,off::VehicleModelName,nameAgain) || nameAgain!=name) return;
    c.entity.model=std::move(value);
    // PATCH 15.20 revisada em 19/12: lido apenas para o veículo selecionado
    // (só o painel do selecionado exibe NameId; evita até 192 leituras
    // protegidas por veículo e por quadro nos oponentes).
    if (c.entity.selected) {
        Address idPointer=0;
        std::string idValue;
        bool idTerminated=false;
        if (Read(data,off::VehicleNameId,idPointer) && idPointer>=0x10000) {
            for (std::size_t i=0;i<off::MaxModelBytes;++i) {
                unsigned char ch=0;
                if (!Read(idPointer,i,ch)) break;
                if (!ch) { idTerminated=true; break; }
                if (ch<32 || ch>126) break;
                idValue.push_back(static_cast<char>(ch));
            }
            if (idTerminated && !idValue.empty() && idValue!=c.entity.model)
                c.entity.nameId=std::move(idValue);
        }
    }
}
// PATCH 15.20: equipped powers/weapons from the weapon-system component
// (collection W+0x2B8..0x2C0, at most off::WeaponMax entries). Only the
// selected vehicle is inspected; every link is vtable-gated and re-read once.
void ReadWeapons(Address module,Candidate& c) {
    c.entity.weapons.clear();
    c.entity.weaponsValid=false;
    const auto& system=c.weaponSystem;
    if (!system.object || !c.entity.selected) return;
    Address begin=0,end=0;
    if (!Read(system.object,off::WeaponBegin,begin) ||
        !Read(system.object,off::WeaponEnd,end) || !Pointer(begin) || !Pointer(end) ||
        end<begin || end-begin>off::WeaponMax*sizeof(Address)) return;
    const std::size_t count=static_cast<std::size_t>((end-begin)/sizeof(Address));
    std::vector<Entity::WeaponInfo> weapons;
    for (std::size_t i=0;i<count;++i) {
        Address weapon=0;
        if (!Read(begin,i*sizeof(Address),weapon) || !Pointer(weapon) ||
            !Type(weapon,module,off::WeaponEntityVtable)) return;
        Address data=0,stringId=0;
        unsigned level=0,slot=0;
        float cooldown=0;
        // PATCH 15.20 revisada em 19/12: exigir a vtable Data 0x16072F8 antes de
        // ler ShortStringId (roteiro WORLD_NEXT:139 e POWER_FOLLOWUP:17). +0x6F8
        // é cache inicial de CooldownTime, não cronômetro atual — leitura
        // opcional que não invalida a identidade da arma.
        if (!Read(weapon,off::WeaponData,data) || !Pointer(data) ||
            !Type(data,module,off::WeaponDataVtable) ||
            !Read(data,off::WeaponStringId,stringId) || !Pointer(stringId) ||
            !Read(weapon,off::WeaponUpgradeLevel,level) ||
            !Read(weapon,off::WeaponSlotId,slot)) return;
        // PATCH 15.30: flag "segurar e soltar" do Data (consumidor 0x77AE10 no
        // WORLD_NEXT); byte opcional — ausência não invalida a identidade.
        bool holdRelease=false;
        unsigned char holdByte=0;
        if (Read(data,off::WeaponHoldAndRelease,holdByte))
            holdRelease=holdByte!=0;
        if (!Read(weapon,off::WeaponCooldownCache,cooldown) ||
            !std::isfinite(cooldown) || cooldown<0 || cooldown>3600) cooldown=0;
        std::string name;
        bool terminated=false;
        for (std::size_t j=0;j<off::WeaponNameBytes;++j) {
            unsigned char ch=0;
            if (!Read(stringId,j,ch)) return;
            if (!ch) { terminated=true; break; }
            if (ch<32 || ch>126) return;
            name.push_back(static_cast<char>(ch));
        }
        if (!terminated || name.empty()) return;
        weapons.push_back({std::move(name),level,slot,cooldown,holdRelease!=0});
    }
    // Re-read the collection bounds to reject a mutating container.
    Address beginAgain=0,endAgain=0;
    if (!Read(system.object,off::WeaponBegin,beginAgain) ||
        !Read(system.object,off::WeaponEnd,endAgain) ||
        beginAgain!=begin || endAgain!=end) return;
    if (!weapons.empty()) {
        c.entity.weapons=std::move(weapons);
        c.entity.weaponsValid=true;
    }
}
void ReadRole(Address module, Candidate& c) {
    struct Entry { std::uint64_t type; Address component; };
    static_assert(sizeof(Entry)==16);
    std::array<Entry,255> entries{};
    const auto count=c.header[off::ComponentCount];
    Address start=0;
    if (!Add(c.storage,off::ComponentEntries,start) || (count &&
        !ReadBlock(start,entries.data(),count*sizeof(Entry)))) return;
    unsigned mask=0;
    std::vector<SpeedSource> speedSources;
    unsigned healthGeneric=0, healthRole=0;
    SpeedSource healthGenericSource{}, healthRoleSource{};
    unsigned transmissions=0, reservoirs=0, weaponSystems=0;
    for (unsigned i=0;i<count;++i) {
        const auto address=entries[i].component;
        Address vtable=0;
        if (!Pointer(address) || !Read(address,0,vtable)) continue;
        if (c.entity.selected && vtable==module+off::TransmissionVtable && (entries[i].type&65535)==173) {
            ++transmissions;
            struct Transmission { float rpm,normalized; unsigned gear; } sample{};
            if (Read(address,off::TransmissionData,sample) && sample.rpm>0 && sample.rpm<=25000 &&
                sample.normalized>=0 && sample.normalized<=1.5f && sample.gear<=16) {
                c.entity.rpm=sample.rpm;
                c.entity.gearCode=int(sample.gear);
                c.roleComponents.push_back({start+i*sizeof(Entry)+8,address,vtable});
            }
        }
        if (c.entity.selected && vtable==module+off::NosComponentVtable) {
            ++reservoirs;
            float ratio=0;
            if (Read(address,off::NitroRatio,ratio) && ratio>=0 && ratio<=1) {
                c.entity.nitro=ratio*100;
                c.roleComponents.push_back({start+i*sizeof(Entry)+8,address,vtable});
            }
            // PATCH 15.20: real NOS fields (static study; runtime validation
            // pending). Defaults stay invalid when any gate fails.
            float quantity=0,consumption=0,recharge=0;
            unsigned state=0;
            if (Read(address,off::NosQuantity,quantity) && quantity>=0 && quantity<1000 &&
                Read(address,off::NosConsumption,consumption) && consumption>=0 && consumption<1000 &&
                Read(address,off::NosRecharge,recharge) && recharge>=0 && recharge<1000 &&
                Read(address,off::NosState,state)) {
                c.entity.nitroQuantity=quantity;
                c.entity.nitroConsumption=consumption;
                c.entity.nitroRecharge=recharge;
                c.entity.nitroState=state;
                Address config=0;
                if (Link(address,off::NosConfigLink,config) &&
                    Type(config,module,off::NosConfigVtable)) {
                    float capacity=0;
                    if (Read(config,off::NosConfigCapacity,capacity) && capacity>0 && capacity<1000)
                        c.entity.nitroCapacity=capacity;
                }
                c.entity.nitroRealValid=true;
            }
            // PATCH 15.30 fase D: indicador de uso S+0x4C0 (1.542 observações
            // sem divergência; revisto ao vivo em 19/12), fator S+0x2F4,
            // portão Data S+0x10, extras escalares do config e fallback de
            // saúde S+0x2D0. Tudo somente leitura e invalidável.
            {
                float use=0, factor=0;
                if (Read(address,off::NosUseIndicator,use) && (use==0.0f || use==1.0f)) {
                    c.entity.nosUse=use>0.5f;
                    c.entity.nosUseValid=true;
                }
                if (Read(address,off::NosTorqueFactor,factor) && std::isfinite(factor) &&
                    factor>0 && factor<=1000) {
                    c.entity.nosTorqueFactor=factor;
                    c.entity.nosTorqueFactorValid=true;
                }
                Address dataGate=0;
                if (Link(address,off::NosDataLink,dataGate) &&
                    Type(dataGate,module,off::NosDataVtable))
                    c.entity.nosDataGateOk=true;
                Address config2=0;
                if (Link(address,off::NosConfigLink,config2) &&
                    Type(config2,module,off::NosConfigVtable)) {
                    float boost=0, grip=0;
                    if (Read(config2,off::NosConfigTorqueBoost,boost) &&
                        Read(config2,off::NosConfigGripIncrease,grip) &&
                        std::isfinite(boost) && boost>=0 && boost<=10 &&
                        std::isfinite(grip) && grip>=0 && grip<=10) {
                        c.entity.nosTorqueBoost=boost;
                        c.entity.nosGripIncrease=grip;
                        c.entity.nosConfigExtraValid=true;
                    }
                }
                Address healthAlt=0;
                if (Link(address,off::NosHealthLink,healthAlt) &&
                    Type(healthAlt,module,off::HealthComponentVtable)) {
                    std::array<float,2> alt{};
                    if (Read(healthAlt,off::HealthCurrent,alt) &&
                        std::isfinite(alt[0]) && std::isfinite(alt[1]) &&
                        alt[1]>0 && alt[0]>=0 && alt[0]<=alt[1]) {
                        c.entity.healthAltCurrent=alt[0];
                        c.entity.healthAltMaximum=alt[1];
                        c.entity.healthAltValid=true;
                    }
                }
            }
            Address buildup=0;
            if (Link(address,off::NosBuildupLink,buildup) &&
                Type(buildup,module,off::NosBuildupVtable)) {
                std::array<float,7> buildupValues{};
                if (Read(buildup,off::BuildupDrift,buildupValues[0]) &&
                    Read(buildup,off::BuildupDraft,buildupValues[1]) &&
                    Read(buildup,off::BuildupNearMiss,buildupValues[2]) &&
                    Read(buildup,off::BuildupNearMissOncoming,buildupValues[3]) &&
                    Read(buildup,off::BuildupCollisionDisable,buildupValues[4]) &&
                    Read(buildup,off::BuildupHighSpeed,buildupValues[5]) &&
                    Read(buildup,off::BuildupTakedown,buildupValues[6])) {
                    bool finite=true;
                    for (float value:buildupValues) if (!std::isfinite(value) || value<0 || value>1000) finite=false;
                    if (finite) {
                        c.entity.nitroBoostDrift=buildupValues[0];
                        c.entity.nitroBoostDraft=buildupValues[1];
                        c.entity.nitroBoostNearMiss=buildupValues[2];
                        c.entity.nitroBoostNearMissOncoming=buildupValues[3];
                        c.entity.nitroCollisionDisable=buildupValues[4];
                        c.entity.nitroHighSpeedThreshold=buildupValues[5];
                        c.entity.nitroBoostTakedown=buildupValues[6];
                        c.entity.nitroBuildupValid=true;
                    }
                }
            }
        }
        unsigned role=0;
        if (vtable==module+off::RacerComponentVtable) role=1;
        else if (vtable==module+off::CopComponentVtable) role=2;
        else if (vtable==module+off::TrafficComponentVtable) role=4;
        if (role) { mask|=role; c.roleComponents.push_back({start+i*sizeof(Entry)+8,address,vtable}); }
        if (vtable==module+off::RaceVehicleComponentVtable || vtable==module+off::NosComponentVtable)
            speedSources.push_back({start+i*sizeof(Entry)+8,address,vtable});
        if (vtable==module+off::HealthComponentVtable) {
            ++healthGeneric;
            healthGenericSource={start+i*sizeof(Entry)+8,address,vtable};
        }
        // PATCH 15.20 revisada em 19/12: componentes de saúde por papel também
        // expõem +0x20/+0x24 (seção 5 do estudo), mas o veículo de corrida tem
        // o genérico E o do papel; contar os dois invalidava toda a fonte.
        // Prefere o genérico validado em pista; papel só como fallback único.
        else if (vtable==module+off::RacerComponentVtable ||
                 vtable==module+off::CopComponentVtable ||
                 vtable==module+off::TrafficComponentVtable) {
            ++healthRole;
            healthRoleSource={start+i*sizeof(Entry)+8,address,vtable};
        }
        if (c.entity.selected && vtable==module+off::WeaponSystemVtable) {
            ++weaponSystems;
            c.weaponSystem={start+i*sizeof(Entry)+8,address,vtable};
        }
    }
    // Multiple role families are ambiguous. Absence never implies traffic.
    if (mask==1) c.entity.role=VehicleRole::Racer;
    else if (mask==2) c.entity.role=VehicleRole::Police;
    else if (mask==4) c.entity.role=VehicleRole::Traffic;
    if (healthGeneric==1) c.healthSource=healthGenericSource;
    else if (healthGeneric==0 && healthRole==1) c.healthSource=healthRoleSource;
    else c.healthSource={};
    if (weaponSystems!=1) c.weaponSystem={};
    if (transmissions!=1) { c.entity.rpm=-1; c.entity.gearCode=-1; }
    if (reservoirs!=1) c.entity.nitro=-1;
    for (const auto& source:speedSources) {
        if (ReadPhysicalSpeed(module,source,c.entity.speedKmh,c.speedState,
            [](Address base,Address offset,auto& value) { return Read(base,offset,value); },&c.entity.velocity)) {
            c.speedSource=source;
            c.entity.speedKmhValid=true;
            c.entity.velocityValid=true;
            break;
        }
    }
}
bool StableEntity(Address module, const ManagerRoot& root, const Candidate& c) {
    Address owner = 0, target = 0, storage = 0;
    std::array<std::uint8_t, 16> header{};
    std::uint8_t flags=0;
    Address backlink=0;
    for (const auto& component:c.roleComponents) {
        Address object=0,vtable=0;
        if (!Read(component.entry,0,object) || object!=component.object ||
            !Read(object,0,vtable) || vtable!=component.vtable) return false;
    }
    const bool selectedValid = !c.entity.selected ||
        (Read(c.owner, off::OwnerSelectionFlags, flags) && (flags & off::OwnerSelectionMask) &&
         Read(c.owner, off::OwnerManagerBacklink, backlink) && backlink == root.manager);
    return selectedValid && Read(root.table, sizeof(Address) * c.entity.slot, owner) && owner == c.owner &&
        Type(owner, module, off::OwnerVtable) &&
        Read(owner, off::Target, target) && target == c.target &&
        Type(target, module, off::VehicleVtable) &&
        Read(target, off::TransformPointer, storage) && storage == c.storage &&
        Read(storage, 0, header) && header[off::ComponentCount]==c.header[off::ComponentCount] &&
        header[9] == c.header[9] && header[10] == c.header[10];
}
bool ReadEntity(Address module, const ManagerRoot& root, std::uint32_t slot,
                Address owner, Candidate& c) {
    c.owner = owner;
    c.entity.slot = slot;
    c.entity.selected = root.selectionValidated && owner == root.selected;
    if (!Type(owner, module, off::OwnerVtable) || !Link(owner, off::Target, c.target) ||
        !Type(c.target, module, off::VehicleVtable) ||
        !Link(c.target, off::TransformPointer, c.storage) || !Read(c.storage, 0, c.header)) return false;
    const Address offset = 16 * (1 + static_cast<Address>(c.header[9]) + 4 * static_cast<Address>(c.header[10]));
    Matrix transform{};
    if (!Read(c.storage, offset, transform) || !Position(transform) || !ValidTransform(transform)) return false;
    c.entity.position = {transform[12], transform[13], transform[14]};
    c.entity.forwardValid=VehicleForward(transform,c.entity.forward);
    if (c.entity.forwardValid) c.entity.roll=VehicleRoll(transform,c.entity.forward);
    c.entity.identity = c.target;
    ReadRole(module,c);
    ReadModel(module,c);
    ReadWeapons(module,c);
    // PATCH 15.30: física viva da cadeia B/Q/H/R/K; exige fonte de velocidade
    // validada para cruzar o escalar com o km/h físico.
    if (c.entity.selected && c.entity.speedKmhValid && c.speedSource.object)
        ReadLivePhysics(module,c);
    // Revalidate ownership once after collection; moving transform bytes are
    // allowed to change and are not a lifetime/identity discriminator.
    return true;
}
void Entities(Address module, Snapshot& s) {
    s.entityStatus = "Manager/tabela indisponivel ou tipo/capacidade divergente";
    ManagerRoot root;
    if (!ResolveManager(module, root)) return;
    s.managerIdentity=root.manager;
    s.capacity = root.capacity;
    s.selectionValidated = root.selectionValidated;
    std::vector<Candidate> candidates;
    candidates.reserve(root.capacity);
    std::array<Address,off::MaxSlots> table{};
    if (root.capacity && !ReadBlock(root.table,table.data(),root.capacity*sizeof(Address))) {
        s.entityStatus="Tabela ilegivel"; return;
    }
    for (std::uint32_t slot = 0; slot != root.capacity; ++slot) {
        const Address owner=table[slot];
        if (!owner) continue;
        ++s.occupied;
        for (unsigned attempt=0;attempt<3;++attempt) {
            Candidate candidate;
            if (ReadEntity(module, root, slot, owner, candidate) && StableEntity(module,root,candidate)) {
                candidate.entity.observedAt=GetTickCount64();
                candidates.push_back(std::move(candidate));
                break;
            }
        }
    }
    // Recheck each surviving object after the enumeration, before publication.
    for (auto& candidate : candidates) {
        if (!StableEntity(module, root, candidate)) continue;
        RevalidatePhysicalSpeed(module,candidate);
        ReadHealthCandidate(module,candidate);
        s.entities.push_back(candidate.entity);
    }
    s.rejected=s.occupied-static_cast<std::uint32_t>(s.entities.size());
    ManagerRoot again;
    if (!ResolveManager(module, again) || !(root == again)) {
        s.entities.clear(); s.capacity = 0; s.occupied = 0;
        s.entityStatus = "Manager/tabela/selecao mudou durante a amostra"; return;
    }
    s.entityStatus = "Tabela lida; objetos invalidos ignorados; XYZ candidato";
    if (root.selected && !root.selectionValidated)
        s.entityStatus += "; selecao sem bit/backlink coerente";
    else if (root.selected && root.selectionValidated)
        s.entityStatus += "; selecao e backlink validados, identidade humana pendente";
}

bool Active(const State& state, ULONGLONG now) {
    if (state.stop.load() || !state.demand.load(std::memory_order_acquire)) return false;
    const auto heartbeat = state.heartbeat.load(std::memory_order_acquire);
    // A concurrent heartbeat may be newer than the caller's timestamp.
    return heartbeat != 0 && (now < heartbeat || now - heartbeat < 1500);
}
DWORD WorkerImpl(State& state) {
    telemetry::IdentityCache identityCache;
    telemetry::Catalog catalog;
    catalog.valid = true;
    catalog.process = "NFS14.exe";
    catalog.sha256 = telemetry::kKnownSha256;
    catalog.imageSize = telemetry::kKnownImageSize;
    ULONGLONG next = 0;
    unsigned phase = 0;
    ULONGLONG nextDiagnostic=0;
    std::shared_ptr<const Snapshot> previous;
    while (!state.stop.load()) {
        const auto now = GetTickCount64();
        if (!Active(state, now)) { state.phase=WorkerPhase::Idle; next = 0; phase = 0; previous.reset(); Sleep(25); continue; }
        if (now < next) { Sleep(static_cast<DWORD>((next - now) < 5 ? next - now : 5)); continue; }
        // Half the previous 30 Hz sample rate; Present still renders every frame.
        next = now + 66 + (++phase % 3 != 0 ? 1 : 0);
        auto snapshot = std::make_shared<Snapshot>();
        snapshot->at = now;
        LARGE_INTEGER frequency{},readStart{},readEnd{};
        QueryPerformanceFrequency(&frequency);
        QueryPerformanceCounter(&readStart);
        state.phase=WorkerPhase::Identity;
        const auto identity = identityCache.Check(catalog);
        if (!identity.valid) {
            snapshot->cameraStatus = snapshot->entityStatus = "Identidade rejeitada: " + identity.error;
        } else if (Active(state, GetTickCount64())) {
            readRegions.clear();
            const auto module = static_cast<Address>(identity.moduleBase);
            if (Active(state, GetTickCount64())) {
                state.phase=WorkerPhase::Entities;
                Entities(module, *snapshot);
                state.phase=WorkerPhase::Camera;
                Camera(module, *snapshot);
                if (!snapshot->cameraValid) ReadViewPose(module,*snapshot);
            }
        }
        if (Active(state, GetTickCount64())) {
            QueryPerformanceCounter(&readEnd);
            if (frequency.QuadPart>0) snapshot->readMilliseconds=
                1000.0*static_cast<double>(readEnd.QuadPart-readStart.QuadPart)/frequency.QuadPart;
            // Timestamp the completed read. Identity hashing can make the first
            // sample older than the UI deadline before it is even published.
            snapshot->at=GetTickCount64();
            if (previous && snapshot->at>=previous->at) {
                for (auto& entity:snapshot->entities) {
                    for (const auto& old:previous->entities) {
                        if (old.identity!=entity.identity || old.slot!=entity.slot) continue;
                        entity.speedValid=EstimateSpeed(old,entity,snapshot->at-previous->at,
                            entity.speedUnitsPerSecond);
                        break;
                    }
                }
            }
            previous=snapshot;
            if (snapshot->at>=nextDiagnostic) {
                nextDiagnostic=snapshot->at+5000;
                unsigned selectedCount=0,opponents=0;
                for (const auto& entity:snapshot->entities) {
                    if (entity.selected) ++selectedCount;
                    else if (entity.role==VehicleRole::Racer || entity.role==VehicleRole::Police) ++opponents;
                }
                log::Info("[esp-live] leitura=%.1fms manager=%llX selecao=%u selecionados=%u oponentes=%u aceitos=%u rejeitados=%u estado=%s camera=%s",
                    snapshot->readMilliseconds,static_cast<unsigned long long>(snapshot->managerIdentity),
                    snapshot->selectionValidated?1u:0u,selectedCount,opponents,
                    static_cast<unsigned>(snapshot->entities.size()),snapshot->rejected,snapshot->entityStatus.c_str(),snapshot->cameraStatus.c_str());
            }
            if (state.published.load()==0)
                log::Info("[esp-live] primeira amostra: camera=%s entidades=%s veiculos=%u",
                    snapshot->cameraStatus.c_str(),snapshot->entityStatus.c_str(),
                    static_cast<unsigned>(snapshot->entities.size()));
            std::lock_guard<std::mutex> lock(state.mutex);
            state.snapshot = std::move(snapshot);
            state.published.fetch_add(1);
            state.phase=WorkerPhase::Published;
        }
    }
    state.phase=WorkerPhase::Stopped;
    return 0;
}
DWORD WINAPI Worker(void* parameter) {
    auto& state = *static_cast<State*>(parameter);
    try { return WorkerImpl(state); }
    catch (const std::exception& error) {
        log::Error("[esp-live] worker exception: %s",error.what());
    } catch (...) { log::Error("[esp-live] worker exception desconhecida"); }
    state.phase=WorkerPhase::Failed;
    state.stop.store(true);
    return 1;
}
} // namespace

bool StartWorker() {
    try {
        if (g_state.load()) return false;
        auto state = std::make_unique<State>();
        State* expected = nullptr;
        if (!g_state.compare_exchange_strong(expected, state.get())) return false;
        auto* published = state.release();
        HANDLE thread = CreateThread(nullptr, 0, Worker, published, 0, nullptr);
        if (!thread) {
            log::Error("[esp-live] CreateThread falhou: %lu",GetLastError());
            published->phase=WorkerPhase::Failed;
            published->stop.store(true); return false;
        }
        CloseHandle(thread);
        log::Info("[esp-live] worker iniciado: " NFSMOD_VERSAO_STR);
        return true;
    } catch (...) { return false; }
}
void RequestStop() {
    if (auto* state = g_state.load()) state->stop.store(true);
}
void Heartbeat(bool demanded) {
    if (auto* state = g_state.load()) {
        state->heartbeat.store(GetTickCount64(), std::memory_order_release);
        state->demand.store(demanded, std::memory_order_release);
    }
}
std::shared_ptr<const Snapshot> TrySnapshot() {
    auto* state = g_state.load();
    if (!state) return {};
    std::unique_lock<std::mutex> lock(state->mutex, std::try_to_lock);
    return lock ? state->snapshot : nullptr;
}
Diagnostics GetDiagnostics() {
    Diagnostics result;
    if (auto* state=g_state.load()) {
        result.phase=state->phase.load();
        result.demanded=state->demand.load();
        const auto now=GetTickCount64(), heartbeat=state->heartbeat.load();
        result.heartbeatAge=now>=heartbeat?now-heartbeat:0;
        result.published=state->published.load();
    }
    return result;
}
const char* PhaseText(WorkerPhase phase) {
    switch (phase) {
    case WorkerPhase::Missing:return "nao iniciado";
    case WorkerPhase::Starting:return "iniciando";
    case WorkerPhase::Idle:return "sem demanda/foco";
    case WorkerPhase::Identity:return "validando executavel";
    case WorkerPhase::Camera:return "lendo camera";
    case WorkerPhase::Entities:return "lendo entidades";
    case WorkerPhase::Published:return "snapshot publicado";
    case WorkerPhase::Stopped:return "encerrado";
    case WorkerPhase::Failed:return "falhou; consultar nfsmod_log.txt";
    }
    return "estado desconhecido";
}
} // namespace nfsmod::esp
