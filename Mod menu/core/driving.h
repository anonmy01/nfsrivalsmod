#pragma once
#include "../modules/esp_service.h"
#include <algorithm>
#include <cmath>

namespace nfsmod::arcade {
using Vector3=std::array<float,3>;

inline bool HasVelocity(const esp::Entity& car) {
    if (!car.velocityValid || !car.speedKmhValid) return false;
    const auto& velocity=car.velocity;
    const float squared=velocity[0]*velocity[0]+velocity[1]*velocity[1]+velocity[2]*velocity[2];
    return squared<=174000 && std::abs(squared-car.speedKmh*car.speedKmh/12.96f)<.1f;
}

struct Turn {
    std::uintptr_t identity=0;
    std::uint64_t at=0;
    Vector3 velocity{},position{};
    float rate=0;

    float Observe(const esp::Entity& car) {
        if (!HasVelocity(car) || !car.identity || !car.observedAt) { *this={}; return 0; }
        const auto delta=car.observedAt-at;
        if (identity!=car.identity || delta>=250) rate=0;
        else if (delta<80) return rate;
        else {
            const auto& next=car.velocity;
            const float speed=std::hypot(next[0],next[2]);
            const float distance=std::hypot(car.position[0]-position[0],car.position[2]-position[2]);
            const float angle=std::atan2(velocity[2]*next[0]-velocity[0]*next[2],velocity[0]*next[0]+velocity[2]*next[2]);
            const float measured=angle*1000.f/delta;
            if (speed<5 || std::hypot(velocity[0],velocity[2])<5 || distance>6+delta*.32f || std::abs(measured)>1.5f) rate=0;
            else rate=.5f*rate+.5f*std::clamp(measured,-.75f,.75f);
        }
        identity=car.identity; at=car.observedAt; velocity=car.velocity; position=car.position;
        return rate;
    }
};

struct Driving {
    Vector3 velocity{},acceleration{},anchor{};
    float longitudinal=0,lateral=0,angle=0,lateralG=0,accel=0,braking=0;
    unsigned elapsed=0,flight=0;
    bool valid=false,oriented=false,measured=false,reverse=false,drift=false,falling=false;

    void Update(const esp::Entity& car,unsigned delta) {
        if (!HasVelocity(car)) { *this={}; return; }
        const bool continuous=valid && delta && delta<250;
        if (!continuous) { *this={}; anchor=car.velocity; }
        velocity=car.velocity;
        valid=true;
        elapsed+=continuous?delta:0;
        if (elapsed>=80) {
            const float scale=1000.f/elapsed;
            const float change=(std::hypot(velocity[0],velocity[2])-std::hypot(anchor[0],anchor[2]))*scale;
            accel=std::max(change,0.f);
            braking=std::max(-change,0.f);
            for (int axis=0;axis<3;++axis) acceleration[axis]=(velocity[axis]-anchor[axis])*scale;
            const bool ballistic=acceleration[1]<-3 && acceleration[1]>-24;
            if (ballistic && (flight || anchor[1]>2.5f || velocity[1]<-3.5f)) flight+=elapsed;
            else flight=0;
            falling=flight>=160 && velocity[1]<-.8f;
            anchor=velocity;
            elapsed=0;
            measured=true;
        }
        const float length=std::hypot(car.forward[0],car.forward[2]);
        oriented=car.forwardValid && std::isfinite(length) && length>.15f;
        reverse=drift=false;
        if (!oriented) return;
        const float frontX=car.forward[0]/length,frontZ=car.forward[2]/length;
        longitudinal=frontX*velocity[0]+frontZ*velocity[2];
        lateral=frontZ*velocity[0]-frontX*velocity[2];
        lateralG=(frontZ*acceleration[0]-frontX*acceleration[2])/9.80665f;
        reverse=longitudinal<-.8f && -longitudinal>std::abs(lateral);
        angle=std::hypot(longitudinal,lateral)>.8f?std::atan2(lateral,std::abs(longitudinal))*57.29578f:0;
        drift=!flight && longitudinal>0 && car.speedKmh>=70 && std::abs(angle)>=20 && std::abs(angle)<=75;
    }

    const char* State() const {
        if (!valid) return "Sem vetor";
        if (falling) return "Queda provável";
        if (flight>=160) return "Salto provável";
        if (!oriented) return "Sem direção";
        if (reverse) return "Movimento em ré";
        if (drift) return "Drift";
        if (std::hypot(longitudinal,lateral)<.8f) return "Parado";
        return "Em movimento";
    }
};
}
