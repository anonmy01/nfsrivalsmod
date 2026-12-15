#pragma once
#include "../modules/grid.h"
#include <cstring>

namespace nfsmod::lan {
struct League {
    struct Standing {
        char name[16]{};
        unsigned points=0,rounds=0,wins=0;
    };
    unsigned version=1,season=1;
    std::array<Standing,32> standings{};
    unsigned victories[32][32]{};

    int Find(const char* name) const {
        for (unsigned index=0;index<standings.size();++index)
            if (!std::strcmp(standings[index].name,name)) return int(index);
        return -1;
    }
    bool Valid() const {
        if (version!=1 || !season) return false;
        for (const auto& row:standings)
            if (row.name[15] || row.wins>row.rounds || row.rounds>10000000 || row.points>10*row.rounds) return false;
        for (unsigned index=0;index<standings.size();++index) {
            if (standings[index].name[0] && Find(standings[index].name)!=int(index)) return false;
            for (auto count:victories[index]) if (count>1000000000) return false;
        }
        return true;
    }
    void NextSeason() {
        ++season;
        for (auto& row:standings) row.points=row.rounds=row.wins=0;
    }
    static bool Unique(const Grid& grid) {
        for (const auto& row:grid.pilots) if (row.car.id) {
            if (!row.car.name[0]) return false;
            for (const auto& other:grid.pilots) if (other.car.id && &row!=&other && !std::strcmp(row.car.name,other.car.name)) return false;
        }
        return true;
    }
    void Restore(Grid& grid) const {
        if (grid.phase!=Lobby) return;
        for (auto& row:grid.pilots) if (row.car.id) {
            const auto index=Find(row.car.name);
            row.score=index<0?0:standings[index].points;
        }
    }
    bool Record(const Grid& grid,bool host) {
        if (grid.phase!=Results || !Unique(grid)) return false;
        auto next=*this;
        for (const auto& row:grid.pilots) if (row.car.id) {
            if (next.Find(row.car.name)>=0) continue;
            const auto freeSlot=next.Find("");
            if (freeSlot<0) return false;
            std::memcpy(next.standings[freeSlot].name,row.car.name,16);
        }
        for (const auto& row:grid.pilots) if (row.car.id) {
            const auto index=next.Find(row.car.name);
            if (host) {
                auto& standing=next.standings[index];
                standing.points=row.score;
                ++standing.rounds;
                if (row.rank==1) ++standing.wins;
            }
            if (!row.rank) continue;
            for (const auto& other:grid.pilots) if (other.car.id && (!other.rank || row.rank<other.rank))
                ++next.victories[index][next.Find(other.car.name)];
        }
        if (!next.Valid()) return false;
        *this=next;
        return true;
    }
};
}
