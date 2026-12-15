#pragma once
#include "arcade.h"
#include "../modules/grid.h"

namespace nfsmod::arcade {
enum Trial { Free, Drag, Drift, Fugitive, Explore };
struct Career {
    struct Record {
        unsigned key=0,best=0;
        std::array<int,8> splits{};
    };
    unsigned version=2,xp=0,credits=0,day=0,awards=0,missions=0;
    float dailyMeters=0;
    unsigned dailyPoints=0;
    std::array<unsigned,3> drag{};
    unsigned longest=0,drift=0,explored=0,medals[4]{};
    char name[16]="Piloto";
    lan::Course course{};
    std::array<Record,8> records{};
    static bool Read(FILE* file,Career& value) {
        Career next{};
        const auto length=fread(&next,1,sizeof(next),file);
        if (length==sizeof(next)-sizeof(next.records) && next.version==1) next.version=2;
        else if (length!=sizeof(next) || fgetc(file)!=EOF) return false;
        if (!next.Valid()) return false;
        value=next;
        return true;
    }
    bool Valid() const {
        for (const auto& record:records) {
            if (record.best>720000) return false;
            for (int delta:record.splits) if (delta< -600000 || delta>720000) return false;
        }
        return version==2 && !name[15] && dailyMeters>=0 && dailyMeters<1e9f && course.Valid();
    }
    Record* Find(unsigned key) {
        if (key) for (auto& record:records) if (record.key==key) return &record;
        return nullptr;
    }
    bool SaveTime(unsigned key,const Replay& replay) {
        if (!key || !replay.finished) return false;
        auto* record=Find(key);
        if (!record) {
            std::move_backward(records.begin(),records.end()-1,records.end());
            record=&records.front();
        } else if (replay.elapsed>=record->best) return false;
        *record={key,replay.elapsed,replay.splits};
        return true;
    }
    void Earn(unsigned amount) { xp+=amount; credits+=amount/2; }
    unsigned Daily(unsigned date,float meters,unsigned points) {
        if (day!=date) { day=date; dailyMeters=0; dailyPoints=missions=0; }
        dailyMeters+=meters; dailyPoints+=points;
        const unsigned earned=((dailyMeters>=5000?1:0)|(dailyPoints>=1000?2:0))&~missions;
        missions|=earned;
        Earn(200*((earned&1)+(earned>>1)));
        return earned;
    }
    unsigned Medal(unsigned value,unsigned bronze,unsigned silver,unsigned gold,unsigned platinum) {
        unsigned level=(value>=bronze)+(value>=silver)+(value>=gold)+(value>=platinum);
        if (level) { ++medals[level-1]; Earn(level*75); }
        return level;
    }
};
struct Season {
    Career data{};
    Trial trial=Free;
    int distance=0;
    static constexpr int lengths[]={400,800,1000};
    unsigned time=0,score=0,miss=0,medal=0;
    bool moving=false,dirty=false;
    float meters=0,lastSpeed=0;
    lan::Course tour{};
    unsigned visited=0;
    Point previous{};
    Tick last=0;
    std::uintptr_t identity=0;
    const char* message=nullptr;
    void Begin(Trial kind) {
        trial=kind; time=score=miss=medal=visited=0; moving=false; meters=0;
        if (kind==Explore) tour=data.course;
    }
    void Award(unsigned bit,const char* label) {
        if (data.awards&bit) return;
        data.awards|=bit; data.Earn(150); message=label; dirty=true;
    }
    void Finish(unsigned level) {
        static const char* labels[]={"Sem medalha","Bronze   +75 XP","Prata   +150 XP","Ouro   +225 XP","Platina   +300 XP"};
        message=labels[level]; medal=level; trial=Free; dirty=true;
    }
    void Update(const esp::Entity& car,bool police,unsigned date,unsigned gained) {
        const auto now=car.observedAt;
        lastSpeed=car.speedKmh;
        if (now==last) return;
        unsigned delta=identity==car.identity && last && now>last && now-last<250?unsigned(now-last):0;
        const float travel=lan::Distance(previous,car.position);
        if (travel>6+delta*.32f) delta=0;
        if (!delta && last && trial!=Free) { Begin(Free); message="Prova interrompida por troca de carro ou sinal"; }
        last=now; previous=car.position; identity=car.identity;
        if (!delta) return;
        const float step=car.speedKmh*delta/3600.f;
        dirty=true;
        if (data.Daily(date,step,gained)) message="Missão diária concluída";
        data.Earn(gained/5);
        if (car.speedKmh>=250) Award(1,"Conquista   /   250 km/h");
        if (gained==100) Award(2,"Conquista   /   Primeira derrapagem");
        if (data.dailyMeters>=10000) Award(4,"Conquista   /   10 km no dia");
        if (trial==Free) return;
        if (trial==Drag) {
            if (!moving && car.speedKmh<5) return;
            moving=true; time+=delta; meters+=step;
            if (meters>=lengths[distance]) {
                auto& best=data.drag[distance];
                if (!best || time<best) best=time;
                Finish(data.Medal(unsigned(meters*3600/time),80,120,160,200));
            }
        } else if (trial==Drift) {
            time+=delta;
            if (gained==100 || gained==175) score+=100;
            if (time>=60000) { data.drift=std::max(data.drift,score); Finish(data.Medal(score,100,300,600,1000)); }
        } else if (trial==Fugitive) {
            if (police && car.speedKmh>=70) { moving=true; miss=0; time+=delta; }
            else if (moving && (miss+=delta)>=3000) {
                data.longest=std::max(data.longest,time); Finish(data.Medal(time,5000,15000,30000,60000));
            }
        } else if (trial==Explore) {
            time+=delta;
            for (unsigned index=0;index<tour.count;++index) if (!(visited&(1u<<index)) && lan::Distance(car.position,tour.gates[index])<25) {
                visited|=1u<<index; ++score;
                if (score==tour.count) {
                    ++data.explored;
                    Finish(data.Medal(unsigned(120000*score/std::max(1u,time)),1,2,3,4));
                }
            }
        }
    }
};
inline bool Predictable(const esp::Entity& car) {
    return car.speedKmhValid && (HasVelocity(car) || (car.forwardValid && car.speedKmh>=0 && car.speedKmh<=1500));
}
inline Point Predict(const esp::Entity& car,float rate,float seconds) {
    Point speed=car.velocity;
    if (!HasVelocity(car)) {
        for (int axis=0;axis<3;++axis) speed[axis]=car.forward[axis]*car.speedKmh/3.6f;
        rate=0;
    }
    const bool turning=std::abs(rate)>.01f;
    const float advance=turning?std::sin(rate*seconds)/rate:seconds;
    const float side=turning?(1-std::cos(rate*seconds))/rate:0;
    return {car.position[0]+speed[0]*advance+speed[2]*side,car.position[1]+speed[1]*seconds,
            car.position[2]+speed[2]*advance-speed[0]*side};
}
using Forecast=std::array<Point,6>;
inline bool Collision(const esp::Entity& player,const esp::Entity& other,Forecast& forecast,float ownTurn=0,float otherTurn=0) {
    if (!Predictable(player) || !Predictable(other)) return false;
    Point relative{};
    for (int axis=0;axis<3;++axis) relative[axis]=other.position[axis]-player.position[axis];
    bool risk=false;
    for (unsigned index=0;index<8;++index) {
        const float seconds=(index+1)*.25f;
        const auto mine=Predict(player,ownTurn,seconds),theirs=Predict(other,otherTurn,seconds);
        if (index<forecast.size()) forecast[index]=theirs;
        Point step{};
        float closing=0,squared=0;
        for (int axis=0;axis<3;++axis) {
            step[axis]=theirs[axis]-mine[axis]-relative[axis];
            closing-=step[axis]*relative[axis]; squared+=step[axis]*step[axis];
        }
        if (closing>0 && squared>=.5625f) {
            Point nearest=relative;
            for (int axis=0;axis<3;++axis) nearest[axis]+=step[axis]*std::min(1.f,closing/squared);
            if (lan::Distance(nearest,{})<4) risk=true;
        }
        for (int axis=0;axis<3;++axis) relative[axis]=theirs[axis]-mine[axis];
    }
    return risk;
}
}
