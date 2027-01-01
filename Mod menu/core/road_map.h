#pragma once
#include "../modules/lan_race.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <queue>
#include <unordered_map>
#include <vector>

namespace nfsmod::roads {
using lan::Point;
struct Cell {
    std::int16_t east,height,north;
    std::uint64_t Id() const {
        return (std::uint64_t(std::uint16_t(east))<<32) | (std::uint64_t(std::uint16_t(height))<<16) | std::uint16_t(north);
    }
    Point Center() const { return {east*8.f,height*3.f,north*8.f}; }
};
inline Cell Locate(const Point& position) {
    return {std::int16_t(std::round(position[0]/8)),std::int16_t(std::round(position[1]/3)),std::int16_t(std::round(position[2]/8))};
}
inline bool Valid(const Point& position) {
    return std::abs(position[0])<=100000 && std::abs(position[1])<=10000 && std::abs(position[2])<=100000;
}
struct Edge {
    Cell first,second;
    bool Valid() const {
        return first.Id()<second.Id() && roads::Valid(first.Center()) && roads::Valid(second.Center()) &&
            std::abs(first.east-second.east)<=1 && std::abs(first.north-second.north)<=1 && std::abs(first.height-second.height)<=1;
    }
};
struct Favorite {
    Point position{};
    unsigned type=0;
    char name[48]{};
    bool Valid() const { return roads::Valid(position) && type<4 && name[0] && !name[47]; }
};
static_assert(sizeof(Edge)==12 && sizeof(Favorite)==64);
inline const char* Direction(const Point& from,const Point& heading,const Point& target,
                             const std::vector<Point>& path,bool mirror) {
    if (lan::Distance(from,target)<15) return "Chegou";
    if (path.empty()) return "GPS direto";
    if (std::hypot(heading[0],heading[2])<.01f) return "GPS";
    size_t nearest=0;
    for (size_t i=1;i<path.size() && i<24;++i)
        if (lan::Distance(from,path[i])<lan::Distance(from,path[nearest])) nearest=i;
    Point aim=target;
    for (size_t i=nearest;i<path.size();++i)
        if (lan::Distance(from,path[i])>=35) { aim=path[i]; break; }
    const float x=aim[0]-from[0],z=aim[2]-from[2];
    const float angle=std::atan2(heading[2]*x-heading[0]*z,heading[0]*x+heading[2]*z)*(mirror?-1.f:1.f);
    if (std::abs(angle)>2.4f) return "Retorne";
    if (std::abs(angle)<.38f) return "Em frente";
    return angle>0?"Direita":"Esquerda";
}
struct Atlas {
    double meters=0;
    static constexpr unsigned MaxEdges=150000,MaxPlaces=128;
    std::vector<Edge> edges;
    std::vector<Favorite> places;
    const Favorite* Nearby(const Point& position) const {
        const Favorite* found=nullptr;
        float closest=55.f;
        for (const auto& place:places) {
            if (!place.type || std::abs(place.position[1]-position[1])>5) continue;
            const float distance=lan::Distance(position,place.position);
            if (distance<closest) { closest=distance; found=&place; }
        }
        return found;
    }
    struct Node { Point center; std::vector<unsigned> neighbors; };
    std::vector<Node> nodes;
    std::unordered_map<std::uint64_t,unsigned> lookup;
    bool dirty=false;
    struct Header { unsigned magic=0x314d5652,segments=0,favorites=0,checksum=0; };
    static unsigned Checksum(const unsigned char* bytes,size_t length) {
        unsigned hash=2166136261u;
        for (size_t index=0;index<length;++index) hash=(hash^bytes[index])*16777619u;
        return hash;
    }
    std::vector<unsigned char> Encode() const {
        Header header;
        header.segments=unsigned(edges.size()); header.favorites=unsigned(places.size());
        const auto length=edges.size()*sizeof(Edge);
        std::vector<unsigned char> bytes(sizeof(header)+length+places.size()*sizeof(Favorite));
        auto* data=bytes.data()+sizeof(header);
        if (length) std::memcpy(data,edges.data(),length);
        if (!places.empty()) std::memcpy(data+length,places.data(),places.size()*sizeof(Favorite));
        header.checksum=Checksum(data,bytes.size()-sizeof(header));
        std::memcpy(bytes.data(),&header,sizeof(header));
        return bytes;
    }
    bool Read(FILE* file) {
        Header header;
        if (fread(&header,sizeof(header),1,file)!=1 || header.magic!=Header{}.magic || header.segments>MaxEdges || header.favorites>MaxPlaces) return false;
        const auto length=header.segments*sizeof(Edge);
        std::vector<unsigned char> data(length+header.favorites*sizeof(Favorite));
        if ((!data.empty() && fread(data.data(),1,data.size(),file)!=data.size()) || fgetc(file)!=EOF || ferror(file) || Checksum(data.data(),data.size())!=header.checksum) return false;
        Atlas next;
        for (size_t offset=0;offset<length;offset+=sizeof(Edge)) {
            Edge edge;
            std::memcpy(&edge,data.data()+offset,sizeof(edge));
            if (!next.Add(edge)) return false;
        }
        next.places.resize(header.favorites);
        if (header.favorites) std::memcpy(next.places.data(),data.data()+length,header.favorites*sizeof(Favorite));
        for (const auto& place:next.places) if (!place.Valid()) return false;
        next.dirty=false;
        *this=std::move(next);
        return true;
    }
    unsigned Index(Cell cell) {
        const auto result=lookup.emplace(cell.Id(),unsigned(nodes.size()));
        if (result.second) nodes.push_back({cell.Center(),{}});
        return result.first->second;
    }
    bool Add(Edge edge) {
        if (!edge.Valid() || edges.size()>=MaxEdges) return false;
        const auto first=Index(edge.first),second=Index(edge.second);
        auto& adjacent=nodes[first].neighbors;
        if (std::find(adjacent.begin(),adjacent.end(),second)!=adjacent.end()) return false;
        adjacent.push_back(second);
        nodes[second].neighbors.push_back(first);
        meters+=lan::Distance(edge.first.Center(),edge.second.Center());
        edges.push_back(edge);
        dirty=true;
        return true;
    }
    void Trace(const Point& start,const Point& end) {
        if (!Valid(start) || !Valid(end)) return;
        const float length=lan::Distance(start,end);
        if (length>45 || length<.01f) return;
        Cell previous=Locate(start);
        const int steps=int(std::ceil(length/3));
        for (int step=1;step<=steps;++step) {
            Point sample{};
            for (int axis=0;axis<3;++axis) sample[axis]=start[axis]+(end[axis]-start[axis])*step/steps;
            const Cell next=Locate(sample);
            if (next.Id()!=previous.Id()) Add(previous.Id()<next.Id()?Edge{previous,next}:Edge{next,previous});
            previous=next;
        }
    }
    int Nearest(const Point& position,bool flat=false,float radius=24) const {
        int best=-1;
        for (int index=0;index<int(nodes.size());++index) {
            const auto& center=nodes[index].center;
            if (!flat && std::abs(center[1]-position[1])>4.5f) continue;
            const float distance=flat?std::hypot(center[0]-position[0],center[2]-position[2]):lan::Distance(center,position);
            if (distance<radius) { radius=distance; best=index; }
        }
        return best;
    }
    const Favorite* Closest(const Point& from,unsigned type) const {
        const Favorite* best=nullptr;
        for (const auto& place:places)
            if (place.type==type && (!best || lan::Distance(from,place.position)<lan::Distance(from,best->position))) best=&place;
        return best;
    }
    bool SaveService(const Point& from,unsigned type) {
        if (!Valid(from) || (type!=1 && type!=2) || places.size()>=MaxPlaces) return false;
        for (const auto& place:places)
            if (type==place.type && std::abs(from[1]-place.position[1])<=5 && lan::Distance(from,place.position)<30) return false;
        Favorite item{from,type};
        std::snprintf(item.name,sizeof(item.name),"%s %zu",type==1?"Esconderijo":"Oficina",places.size()+1);
        places.push_back(item);
        dirty=true;
        return true;
    }
    bool Frontier(const Point& from,Point& out) const {
        const int start=Nearest(from);
        if (start<0) return false;
        std::vector<unsigned char> seen(nodes.size());
        std::vector<unsigned> pending{unsigned(start)};
        seen[start]=1;
        float best=1e30f;
        for (size_t i=0;i<pending.size();++i) {
            const auto& node=nodes[pending[i]];
            if (node.neighbors.size()==1) {
                const float distance=lan::Distance(from,node.center);
                if (distance>=150 && distance<best) { best=distance; out=node.center; }
            }
            for (auto next:node.neighbors) if (!seen[next]) { seen[next]=1; pending.push_back(next); }
        }
        return best<1e30f;
    }
    std::vector<Point> Route(const Point& from,const Point& to) const {
        const int first=Nearest(from),last=Nearest(to);
        if (first<0 || last<0) return {};
        using Step=std::pair<float,unsigned>;
        std::priority_queue<Step,std::vector<Step>,std::greater<Step>> pending;
        std::vector<float> distances(nodes.size(),1e30f);
        std::vector<int> before(nodes.size(),-1);
        distances[first]=0;
        pending.emplace(0.f,unsigned(first));
        while (!pending.empty()) {
            const auto [cost,current]=pending.top();
            pending.pop();
            if (cost>distances[current]) continue;
            if (current==unsigned(last)) {
                std::vector<Point> path;
                for (int index=last;index>=0;index=before[index]) path.push_back(nodes[index].center);
                std::reverse(path.begin(),path.end());
                return path;
            }
            for (const auto next:nodes[current].neighbors) {
                const float candidate=cost+lan::Distance(nodes[current].center,nodes[next].center);
                if (candidate>=distances[next]) continue;
                before[next]=int(current);
                distances[next]=candidate;
                pending.emplace(candidate,next);
            }
        }
        return {};
    }
};
}
