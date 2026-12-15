#pragma once
#include "../modules/esp_service.h"
#include "../modules/lan_race.h"
#include "driving.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace nfsmod::arcade {
using lan::Point;
using lan::Tick;
struct Lap {
    char model[80]{};
    unsigned date=0, points=0, challenges=0;
    float peak=0, meters=0, spent=0, gained=0;
};
struct Result {
    Tick start=0;
    unsigned date=0;
    int mine=0, rival=0;
    char name[16]{};
};
struct Journal {
    unsigned version=1;
    std::array<Lap,128> cars{};
    std::array<Lap,32> sessions{};
    std::array<Result,32> races{};
    bool Valid() const {
        if (version!=1) return false;
        for (const auto& row:races) if (row.name[15]) return false;
        for (const auto& row:cars) if (row.model[79]) return false;
        for (const auto& row:sessions) if (row.model[79]) return false;
        return true;
    }
    bool Finish(const lan::Race& race,bool host,const char* name,unsigned date) {
        return race.Finished() && AddResult(race.start,date,host?race.state.hostTime:race.state.guestTime,host?race.state.guestTime:race.state.hostTime,name);
    }
    bool AddResult(Tick start,unsigned date,int mine,int rival,const char* name) {
        if (!start || (races[0].start==start && races[0].date==date)) return false;
        std::move_backward(races.begin(),races.end()-1,races.end());
        races[0]={start,date,mine,rival};
        snprintf(races[0].name,sizeof(races[0].name),"%.15s",name);
        return true;
    }
};
struct Pose {
    unsigned ms=0;
    Point position{}, forward{};
    bool Valid() const {
        return ms<=600000 && lan::Distance(position,{})<10000000 && std::abs(lan::Distance(forward,{})-1)<.02f;
    }
};
struct Replay {
    std::vector<Pose> saved, take;
    Pose current{};
    bool recording=false, waiting=false, playing=false, finished=false;
    unsigned elapsed=0;
    unsigned section=0,sections=0;
    std::array<int,8> splits{};
    unsigned Key() const {
        if (saved.empty()) return 0;
        unsigned hash=2166136261u;
        const auto* bytes=reinterpret_cast<const unsigned char*>(saved.data());
        for (size_t index=0;index<saved.size()*sizeof(Pose);++index) hash=(hash^bytes[index])*16777619u;
        return hash?hash:1;
    }
    size_t Gate(unsigned number) const { return (saved.size()-1)*number/sections; }
    void Stop() { recording=waiting=playing=finished=false; elapsed=section=sections=0; splits={}; take.clear(); }
    void Record() { Stop(); recording=true; take.reserve(6001); }
    bool Save() {
        if (!recording || take.size()<2 || take.back().ms<1000) return false;
        saved.swap(take);
        Stop();
        return true;
    }
    void Arm() {
        Stop(); waiting=saved.size()>=2;
        if (waiting) sections=std::clamp(saved.back().ms/3000u,1u,std::min(8u,unsigned(saved.size()-1)));
    }
    void Step(const esp::Entity& vehicle,unsigned delta) {
        if (recording) {
            if (elapsed>=600000 || (take.empty() && vehicle.speedKmh<=5)) return;
            if (!vehicle.forwardValid && take.empty()) return;
            elapsed=take.empty()?0:std::min(600000u,elapsed+delta);
            if (!vehicle.forwardValid) return;
            Pose next{elapsed,vehicle.position,vehicle.forward};
            if (next.Valid() && (take.empty() || elapsed>=take.back().ms+100 || elapsed==600000)) take.push_back(next);
        } else if (waiting) {
            if (lan::Distance(vehicle.position,saved.front().position)<20 && vehicle.speedKmh>5) {
                waiting=false; playing=true; current=saved.front();
            }
        } else if (playing) {
            elapsed+=delta;
            if (section+1<sections && lan::Distance(vehicle.position,saved[Gate(section+1)].position)<=18) {
                splits[section]=int(elapsed)-int(saved[Gate(section+1)].ms);
                ++section;
            }
            if (elapsed>=saved.back().ms) { current=saved.back(); return; }
            auto next=std::upper_bound(saved.begin(),saved.end(),elapsed,[](unsigned time,const Pose& pose){return time<pose.ms;});
            const auto& last=*(next-1);
            const float weight=float(elapsed-last.ms)/(next->ms-last.ms);
            current=last;
            for (int axis=0;axis<3;++axis) {
                current.position[axis]+=weight*(next->position[axis]-last.position[axis]);
                current.forward[axis]+=weight*(next->forward[axis]-last.forward[axis]);
            }
            const float length=lan::Distance(current.forward,{});
            if (length>.01f) for (float& value:current.forward) value/=length;
            else current.forward=last.forward;
        }
    }
};
enum class Challenge { Off, Speed, Escape };
struct Run {
    Journal book{};
    Replay replay;
    Driving driving;
    Tick at=0, lastAward=0;
    std::uintptr_t identity=0;
    unsigned progress=0, corner=0;
    float nitro=-1, rate=0, rpm=-1;
    int gear=-1;
    bool rateValid=false;
    Point previous{}, facing{};
    Challenge challenge=Challenge::Off;
    bool dirty=false, live=false;
    const char* notice=nullptr;
    void Break() {
        at=progress=corner=0;
        driving={}; facing={}; rateValid=false;
        rate=0; nitro=rpm=-1; gear=-1; live=false;
    }
    void Start(Challenge mode) { progress=0; challenge=mode; }
    void Sample(const esp::Entity& car,bool police,unsigned date) {
        if (!car.identity || !car.observedAt || !car.speedKmhValid || !(car.speedKmh>=0 && car.speedKmh<=1500) ||
            !std::isfinite(lan::Distance(car.position,{}))) { Break(); return; }
        auto& lap=book.sessions[0];
        const char* model=car.model.empty()?"Desconhecido":car.model.c_str();
        if (identity!=car.identity || std::strncmp(lap.model,model,sizeof(lap.model)-1)!=0) {
            if (identity && identity!=car.identity) { replay.Stop(); Start(Challenge::Off); }
            Break();
            identity=car.identity;
            std::move_backward(book.sessions.begin(),book.sessions.end()-1,book.sessions.end());
            lap={}; lap.date=date;
            snprintf(lap.model,sizeof(lap.model),"%.79s",model);
        }
        if (at && car.observedAt<=at) return;
        unsigned delta=at && car.observedAt-at<250?unsigned(car.observedAt-at):0;
        const float distance=lan::Distance(previous,car.position);
        if (!delta || distance>6+delta*.32f) {
            if ((replay.playing || (replay.recording && !replay.take.empty())) && distance>6+delta*.32f) {
                replay.Stop(); notice="Volta interrompida por salto de posição";
            }
            delta=0; Break();
        }
        live=true;
        at=car.observedAt;
        driving.Update(car,delta);
        if (delta) lap.meters+=car.speedKmh*delta/3600.f;
        lap.peak=std::max(lap.peak,car.speedKmh);
        rate=0;
        rateValid=delta && car.nitro>=0 && car.nitro<=100 && nitro>=0;
        if (rateValid) {
            const float change=car.nitro-nitro;
            rate=change*1000/delta;
            lap.spent+=std::max(0.f,-change);
            lap.gained+=std::max(0.f,change);
        }
        nitro=car.nitro>=0 && car.nitro<=100?car.nitro:-1;
        rpm=car.rpm>=300 && car.rpm<=20000 && car.gearCode>=0 && car.gearCode<=12?car.rpm:-1;
        gear=rpm>0?car.gearCode:-1;
        const auto completed=lap.challenges;
        if (challenge!=Challenge::Off) {
            const bool speed=challenge==Challenge::Speed;
            if (speed?car.speedKmh>=200:(police && car.speedKmh>=100)) progress+=delta;
            else progress=0;
            if (progress>=(speed?5000u:10000u)) {
                notice=speed?"Velocidade  +500":"Perseguição  +750";
                lap.points+=speed?500:750;
                ++lap.challenges; Start(Challenge::Off);
            }
        }
        if (delta && car.speedKmh>=70 && driving.oriented && !driving.reverse && !driving.flight) {
            if (driving.drift) corner+=delta;
            else corner=0;
            if (corner>=400 && at-lastAward>=1500) {
                lap.points+=100; lastAward=at; corner=0; notice="Derrapagem  +100";
            }
            if (lan::Distance(facing,{})>.9f && facing[0]*car.forward[0]+facing[2]*car.forward[2]<.7f && at-lastAward>=1500) {
                lap.points+=75; lastAward=at; facing=car.forward; notice="Curva rápida  +75";
            }
        } else { corner=0; facing=car.forward; }
        previous=car.position;
        replay.Step(car,delta);
        if (replay.playing) {
            const auto& finish=replay.saved.back();
            if (replay.section+1==replay.sections && replay.elapsed>=1000 && lan::Distance(car.position,finish.position)<=12 &&
                (lan::Distance(replay.saved.front().position,finish.position)>30 || replay.elapsed>finish.ms/2)) {
                replay.playing=false;
                replay.finished=true;
                replay.splits[replay.section++]=int(replay.elapsed)-int(finish.ms);
                notice=replay.elapsed<finish.ms?"Você venceu seu fantasma!":replay.elapsed==finish.ms?"Empate!":"Fantasma venceu";
            } else if (replay.elapsed>finish.ms+120000) {
                replay.Stop(); notice="Tempo da volta esgotado";
            }
        }
        if (!car.model.empty()) for (auto& record:book.cars) {
            if (record.model[0] && strcmp(record.model,lap.model)) continue;
            std::memcpy(record.model,lap.model,sizeof(lap.model));
            record.peak=std::max(record.peak,lap.peak);
            record.points=std::max(record.points,lap.points);
            record.meters+=car.speedKmh*delta/3600.f;
            record.challenges+=lap.challenges-completed;
            break;
        }
        dirty=true;
    }
};
}
