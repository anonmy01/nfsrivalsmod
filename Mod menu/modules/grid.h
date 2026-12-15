#pragma once
#include "lan_race.h"
#include "../core/road_map.h"
#include <algorithm>
#include <cmath>

namespace nfsmod::lan {
constexpr unsigned Seats=6;
constexpr unsigned PauseLimit=15000;
constexpr unsigned HostTimeout=1000;
#ifdef NFSMOD_ROOM_TEST_PORT
constexpr unsigned short RoomPort=NFSMOD_ROOM_TEST_PORT;
#else
constexpr unsigned short RoomPort=39715;
#endif
enum Event : unsigned { Circuit, Hunt, Crown, Match };
enum Phase : unsigned { Lobby, Running, Results };
struct Course {
    unsigned count=0;
    std::array<Point,9> gates{};
    bool Add(Point point) {
        if (count>=gates.size() || !(Distance(point,{})<10000000) || (count && Distance(point,gates[count-1])<60)) return false;
        gates[count++]=point;
        return true;
    }
    bool Valid() const {
        Course copy;
        if (count>gates.size()) return false;
        for (unsigned index=0;index<count;++index) if (!copy.Add(gates[index])) return false;
        return true;
    }
};
struct Driver {
    unsigned id=0,ready=0,police=0,live=0,xp=0;
    unsigned age=0,echo=0;
    Point pos{},heading{};
    float speed=0;
    char name[16]="Piloto";
    char model[32]{};
    float roll=0, wheel=0;
    unsigned effects=0;
    bool Valid() const {
        return !name[15] && !model[31] && ready<=1 && police<=1 && live<=1 && Distance(pos,{})<10000000 &&
            Distance(heading,{})<1.1f && speed>=0 && speed<=1500 && std::abs(roll)<=.6f &&
            wheel>=0 && wheel<=6.284f && effects<=7;
    }
};
struct Entry {
    Driver car{};
    unsigned passed=0,score=0,lead=0,rank=0,contact=0,wins=0;
    int finish=-1;
};
struct Grid {
    static constexpr unsigned Magic=0x35444c52;
    unsigned magic=Magic,room=0,sequence=0,mode=Circuit,phase=Lobby,round=0,revision=0;
    Point origin{};
    int elapsed=0;
    unsigned paused=0;
    Course route{};
    std::array<Entry,Seats> pilots{};
    bool Valid() const {
        if (magic!=Magic || !room || mode>Match || phase>Results || elapsed< -5000 || elapsed>MaxTime ||
            paused>PauseLimit || (paused && phase!=Running) || !route.Valid()) return false;
        for (const auto& row:pilots) if (!row.car.Valid() || row.passed>route.count || row.rank>Seats || row.wins>2) return false;
        return true;
    }
    int Find(unsigned id) const {
        for (int index=0;index<Seats;++index) if (pilots[index].car.id==id) return index;
        return -1;
    }
    bool Ready() const {
        if (phase!=Lobby || (mode!=Hunt && !route.count)) return false;
        unsigned total=0,cops=0;
        for (const auto& row:pilots) if (row.car.id) {
            if (!row.car.ready || !row.car.live || (mode!=Hunt && Distance(row.car.pos,route.gates[0])<80)) return false;
            total++; cops+=row.car.police;
        }
        return total>=2 && (mode!=Match || total==2) && (mode!=Hunt || (cops && cops<total));
    }
    bool Complete() const {
        return mode==Match && std::any_of(pilots.begin(),pilots.end(),[](const Entry& row){return row.wins>=2;});
    }
    void Reset(bool keepWins=false) {
        phase=Lobby; elapsed=0; paused=0; ++revision;
        for (auto& row:pilots) {
            const unsigned wins=keepWins?row.wins:0;
            row={row.car,0,row.score}; row.car.ready=0;
            row.wins=wins;
        }
    }
    void Next() {
        const bool keep=mode==Match && !Complete();
        const bool reverse=keep && phase==Results && route.count;
        if (reverse) {
            std::reverse(route.gates.begin(),route.gates.begin()+route.count-1);
            route.gates[route.count-1]=origin;
        }
        Reset(keep);
    }
    void Step(int time) {
        if (phase!=Running || paused) return;
        const int previous=elapsed;
        elapsed=std::clamp(time,-5000,MaxTime);
        if (elapsed<0) return;
        const unsigned delta=std::clamp(elapsed-std::max(0,previous),0,150);
        int leader=-1;
        float best=1e9f;
        bool pending=false;
        for (int index=0;index<Seats;++index) {
            auto& row=pilots[index];
            if (!row.car.id || row.finish>=0) continue;
            if (mode==Hunt && row.car.police) continue;
            if (row.car.live && mode==Hunt) {
                bool close=false;
                for (const auto& cop:pilots) if (cop.car.id && cop.car.live && cop.car.police && Distance(cop.car.pos,row.car.pos)<18) close=true;
                row.contact=close?row.contact+delta:0;
                if (row.contact>=2000) row.finish=elapsed;
            } else if (row.car.live && row.passed<route.count) {
                float distance=Distance(row.car.pos,route.gates[row.passed]);
                if (distance<=25) {
                    if (++row.passed==route.count) row.finish=elapsed;
                    else distance=Distance(row.car.pos,route.gates[row.passed]);
                }
                if (leader<0 || row.passed>pilots[leader].passed || (row.passed==pilots[leader].passed && distance<best)) {
                    leader=index; best=distance;
                }
            }
            pending|=row.finish<0;
        }
        if (mode==Crown && leader>=0) pilots[leader].lead+=delta;
        if (pending && elapsed<(mode==Hunt?90000:mode==Crown?60000:600000) && !(mode==Crown && leader>=0 && pilots[leader].finish>=0)) return;
        phase=Results;
        for (auto& row:pilots) if (row.car.id) {
            if (mode==Hunt) row.rank=(row.car.police==unsigned(!pending))?1:2;
            else if (mode==Crown || row.finish>=0) {
                row.rank=1;
                for (const auto& other:pilots) if (other.car.id && (mode==Crown?other.lead>row.lead:other.finish>=0 && other.finish<row.finish)) ++row.rank;
            }
            constexpr unsigned points[]={0,10,6,4,3,2,1};
            row.score+=mode==Hunt && row.rank!=1?0:points[row.rank];
        }
        if (mode==Match && std::count_if(pilots.begin(),pilots.end(),[](const Entry& row){return row.rank==1;})==1)
            for (auto& row:pilots) if (row.rank==1) ++row.wins;
    }
};
static_assert(sizeof(Grid)<1200);
struct Beacon {
    unsigned magic=0x35414c52,room=0;
    char name[16]{};
};
struct Room {
    Grid grid{};
    Driver self{};
    bool host=false;
    unsigned address=0,offer=0,serial=0;
    Beacon found{};
    Tick seen=0,sent=0,advertised=0,start=0,lastStep=0;
    unsigned pauseUsed=0;
    std::array<Point,Seats> line{};
    struct Channel {
        unsigned ip=0,sequence=0;
        unsigned short port=0;
        Tick at=0,confirmed=0;
        bool Disconnected(Tick now) const { return at && (now-at>=250 || now-confirmed>=HostTimeout); }
    };
    std::array<Channel,Seats> channels{};
    struct RoadSync { unsigned incoming=0,outgoing=0; };
    std::array<RoadSync,Seats> sync{};
    Tick sharedAt=0;
    std::array<Quality,Seats> quality{};
    unsigned Age(unsigned slot,Tick now) const {
        const auto stamp=host?channels[slot].at:seen;
        const auto& car=grid.pilots[slot].car;
        if (!stamp || now<stamp || !car.id || !car.live || car.id==self.id) return 1000;
        return unsigned(std::min<Tick>(1000,now-stamp+car.age));
    }
    bool Direct(const char* ip);
    std::uintptr_t socketId=~std::uintptr_t{0};
    bool Active() const { return socketId!=~std::uintptr_t{0}; }
    int Open(bool hosting,unsigned id,unsigned short port=RoomPort);
    void Close();
    void Join(unsigned ip,unsigned room);
    void Pump(Tick now,unsigned short port=RoomPort,roads::Atlas* atlas=nullptr);
    bool Start(Tick now) {
        if (!host || !grid.Ready()) return false;
        grid.origin=self.pos;
        for (unsigned slot=0;slot<Seats;++slot) line[slot]=grid.pilots[slot].car.pos;
        grid.phase=Running; grid.elapsed=-5000; ++grid.round; start=now+5000;
        lastStep=now; pauseUsed=grid.paused=0;
        return true;
    }
};
}
