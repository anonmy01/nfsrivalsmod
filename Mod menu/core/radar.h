#pragma once
#include "../modules/esp_service.h"
#include "esp_offsets.h"
#include <algorithm>
#include <cmath>

namespace nfsmod::radar {
using World=std::array<float,3>;
struct Vector { float right=0, ahead=0; };
inline bool Direction(const World& world,Vector& unit) {
    const float length=std::hypot(world[0],world[2]);
    if (!std::isfinite(length) || length<.15f) return false;
    unit={world[0]/length,world[2]/length};
    return true;
}
struct Frame {
    Vector up{0,1};
    float side=1;
    int mode=0;
    Vector Rotate(Vector delta) const {
        return {(delta.right*up.ahead-delta.ahead*up.right)*side,
                delta.right*up.right+delta.ahead*up.ahead};
    }
};
struct Compass {
    std::uintptr_t manager=0,car=0;
    std::uint64_t last=0;
    int requested=-1;
    float side=1;
    Frame previous{};
    Frame Resolve(const esp::Snapshot& snapshot,const esp::Entity& player,int mode,bool mirror) {
        if (manager!=snapshot.managerIdentity || car!=player.identity || player.observedAt<last) {
            side=1;
            last=0;
            manager=snapshot.managerIdentity;
            car=player.identity;
        }
        if (requested!=mode) last=0;
        requested=mode;
        Vector camera,vehicle;
        const auto& pose=snapshot.cameraPose;
        const bool native=snapshot.cameraValid && snapshot.cameraHeadingValid;
        const bool cameraOk=native?Direction(snapshot.cameraForward,camera):
            snapshot.cameraFov>0 && Direction({-pose[8],-pose[9],-pose[10]},camera);
        const bool vehicleOk=player.forwardValid && Direction(player.forward,vehicle);
        if (cameraOk) {
            const auto& matrix=snapshot.viewProjection;
            const float horizontal=native?matrix[0]*camera.ahead-matrix[8]*camera.right:pose[0]*camera.ahead-pose[2]*camera.right;
            if (std::isfinite(horizontal) && std::abs(horizontal)>.05f) side=horizontal>0?1.f:-1.f;
        }
        Frame frame;
        if (mode==2 && cameraOk) frame={camera,1,2};
        else if (last && player.observedAt-last<220 && previous.mode==mode && (mode==2 || !vehicleOk)) frame=previous;
        else if (mode && vehicleOk) frame={vehicle,1,1};
        if (mode && frame.mode==mode && (mode==2?cameraOk:vehicleOk)) {
            last=player.observedAt;
            previous=frame;
        }
        frame.side=mirror?-side:side;
        return frame;
    }
};
struct Motion {
    std::uintptr_t manager=0,car=0;
    std::uint64_t last=0;
    Frame view{};
    float range=0;
    bool Update(const esp::Snapshot& snapshot,const esp::Entity& player,Frame target,
                float base,bool zoom,bool smooth,std::uint64_t now) {
        const bool reset=!last || now<last || now-last>=250 || manager!=snapshot.managerIdentity || car!=player.identity;
        const float elapsed=reset?0.f:float(now-last);
        const float speed=player.speedKmhValid && std::isfinite(player.speedKmh)?player.speedKmh:120.f;
        const float desired=zoom?std::clamp(base*std::clamp(.5f+speed/240.f,.5f,2.f),100.f,3000.f):base;
        range=reset || !zoom?desired:range+(desired-range)*(1-std::exp(-elapsed/420.f));
        if (!reset && smooth && target.mode && view.mode==target.mode) {
            const auto delta=Frame{view.up}.Rotate(target.up);
            const float angle=std::atan2(delta.right,delta.ahead)*(1-std::exp(-elapsed/85.f));
            const float sine=std::sin(angle),cosine=std::cos(angle);
            target.up={view.up.right*cosine+view.up.ahead*sine,view.up.ahead*cosine-view.up.right*sine};
        }
        view=target;
        manager=snapshot.managerIdentity;
        car=player.identity;
        last=now;
        return reset;
    }
};
struct Trail {
    struct Sample { World position; float distance; std::uint64_t at; };
    std::array<Sample,7> samples{};
    std::uintptr_t id=0;
    int count=0;
    void Observe(std::uintptr_t identity,const World& position,float distance,std::uint64_t at) {
        if (!at) return;
        if (count) {
            const auto& prev=samples[0];
            if (id!=identity || at<prev.at || at-prev.at>=250) count=0;
            else if (at-prev.at<80) return;
            else {
                const float limit=3.f+.18f*float(at-prev.at);
                if (std::abs(distance-prev.distance)>limit ||
                    std::hypot(position[0]-prev.position[0],position[2]-prev.position[2])*esp::off::PositionMetersPerUnit>limit) count=0;
            }
        }
        id=identity;
        count=std::min(count+1,int(samples.size()));
        std::move_backward(samples.begin(),samples.begin()+count-1,samples.begin()+count);
        samples[0]={position,distance,at};
    }
    bool Closing(const esp::Entity& player,std::uint64_t now) const {
        Vector front,relative;
        const auto& current=samples[0];
        if (count<3 || !player.forwardValid || !Direction(player.forward,front) || now<current.at ||
            now-current.at>=200 || current.distance>100 ||
            !Direction({current.position[0]-player.position[0],0,current.position[2]-player.position[2]},relative) ||
            Frame{front}.Rotate(relative).ahead>-.72f) return false;
        const auto& previous=samples[2];
        return previous.distance-current.distance>.005f*float(current.at-previous.at) && samples[1].distance>current.distance;
    }
};
struct Contact {
    Vector bearing;
    float meters=0,radius=0;
    bool outside=false;
};
inline bool Project(const Frame& frame,const World& origin,const World& position,float range,
                    bool expand,bool showEdge,Contact& contact) {
    const Vector delta{position[0]-origin[0],position[2]-origin[2]};
    const float length=std::hypot(delta.right,delta.ahead);
    const float meters=length*esp::off::PositionMetersPerUnit;
    if (!std::isfinite(meters) || !(range>0) || (meters>range && !showEdge)) return false;
    const float ratio=std::min(meters/range,1.f);
    const auto bearing=length>.001f?frame.Rotate({delta.right/length,delta.ahead/length}):Vector{};
    contact={bearing,meters,expand?std::sqrt(ratio):ratio,meters>range};
    return true;
}
}
