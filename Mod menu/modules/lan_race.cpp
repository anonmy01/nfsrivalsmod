#include "lan_race.h"
#include "grid.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace nfsmod::lan {
struct JoinPacket {
    unsigned magic=0x36504c52,room=0,sequence=0,revision=0,lastHost=0;
    Driver car{};
};
static_assert(sizeof(JoinPacket)<1200);
struct RoadPacket {
    unsigned magic=0x31564d52,room=0,pilot=0,requested=0,start=0,count=0;
    std::array<roads::Edge,80> edges{};
};
static_assert(sizeof(RoadPacket)<1200 && sizeof(RoadPacket)!=sizeof(Grid) && sizeof(RoadPacket)!=sizeof(JoinPacket));
int Room::Open(bool hosting,unsigned id,unsigned short port) {
    Close();
    WSADATA data{};
    if (int error=WSAStartup(MAKEWORD(2,2),&data)) return error;
    socketId=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    sockaddr_in local{};
    local.sin_family=AF_INET;
    local.sin_port=htons(hosting?port:port?port+1:0);
    u_long nonblocking=1;
    const BOOL enabled=TRUE;
    if (!Active() || bind(socketId,reinterpret_cast<sockaddr*>(&local),sizeof(local)) ||
        ioctlsocket(socketId,FIONBIO,&nonblocking) || (hosting && setsockopt(socketId,SOL_SOCKET,SO_BROADCAST,reinterpret_cast<const char*>(&enabled),sizeof(enabled)))) {
        const int error=WSAGetLastError();
        if (Active()) Close(); else WSACleanup();
        return error;
    }
    host=hosting;
    self.id=id?id:1;
    if (host) grid.room=self.id;
    return 0;
}
void Room::Close() {
    if (Active()) { closesocket(socketId); WSACleanup(); }
    *this=Room{};
}
// Voluntary recovery after a lost host. Never replay an interrupted finish or award XP.
int Room::TakeOver(Tick now,unsigned short port) {
    if (!CanTakeOver(now)) return WSAEINVAL;
    Room next;
    const int error=next.Open(true,self.id,port);
    if (error) return error;
    next.self=self;
    next.self.ready=0;
    next.grid.route=grid.route;
    next.grid.mode=grid.mode;
    next.grid.round=grid.round;
    next.grid.capacity=grid.capacity;
    next.grid.pilots[0].car=next.self;
    const int mine=grid.Find(self.id);
    if (mine>0) next.grid.stats[0]=grid.stats[mine];
    Close();
    *this=next;
    return 0;
}
void Room::Join(unsigned ip,unsigned room) {
    motion={}; lostAt=probeAt=replacementAt=0; replacement={};
    sync={}; sharedAt=0;
    address=ip; grid={}; grid.room=room; self.ready=0; seen=sent=0; quality={};
}
bool Room::Direct(const char* ip) {
    IN_ADDR parsed{};
    if (!Active() || host || !PrivateAddress(ip) || InetPtonA(AF_INET,ip,&parsed)!=1) return false;
    Join(parsed.s_addr,0);
    return true;
}
void Room::Pump(Tick now,unsigned short port,roads::Atlas* atlas) {
    if (!Active()) return;
    auto sendPacket=[&](unsigned ip,unsigned short destination,const auto& packet) {
        sockaddr_in target{};
        target.sin_family=AF_INET; target.sin_addr.s_addr=ip; target.sin_port=htons(destination);
        if (sendto(socketId,reinterpret_cast<const char*>(&packet),sizeof(packet),0,reinterpret_cast<sockaddr*>(&target),sizeof(target))==SOCKET_ERROR) {
            lastError=WSAGetLastError(); ++errors;
        } else ++sentPackets;
    };
    self.echo=unsigned(now);
    if (host) grid.pilots[0].car=self;
    auto observe=[&](unsigned slot,unsigned gap,unsigned echo) {
        auto& stats=quality[slot];
        stats.Observe(gap);
        const auto elapsed=unsigned(now)-echo;
        if (echo && elapsed<2500) { stats.ping=int(elapsed); stats.answered=now; }
    };
    for (int attempt=0;attempt<32;++attempt) {
        sockaddr_in source{}; int length=sizeof(source);
        char bytes[1200];
        const int size=recvfrom(socketId,bytes,sizeof(bytes),0,reinterpret_cast<sockaddr*>(&source),&length);
        if (size<0) {
            const int code=WSAGetLastError();
            if (code!=WSAEWOULDBLOCK) {lastError=code; ++errors;}
            break;
        }
        ++receivedPackets;
        char text[INET_ADDRSTRLEN]{};
        if (!InetNtopA(AF_INET,&source.sin_addr,text,sizeof(text)) || !PrivateAddress(text)) continue;
        const unsigned ip=source.sin_addr.s_addr;
        const auto origin=ntohs(source.sin_port);
        if (atlas && size==sizeof(RoadPacket) && grid.room) {
            RoadPacket packet;
            memcpy(&packet,bytes,sizeof(packet));
            if (packet.magic!=RoadPacket{}.magic || packet.room!=grid.room || !packet.pilot ||
                packet.count>packet.edges.size() || packet.start>roads::Atlas::MaxEdges-packet.count || packet.requested>atlas->edges.size()) continue;
            const int slot=grid.Find(packet.pilot);
            if (host) {
                if (slot<=0 || channels[slot].ip!=ip || channels[slot].port!=origin || now-channels[slot].at>=HostTimeout) continue;
            } else if (slot!=0 || ip!=address || origin!=port || !seen || now-seen>=HostTimeout) continue;
            auto& state=sync[slot];
            state.outgoing=packet.requested;
            if (packet.start!=state.incoming || !std::all_of(packet.edges.begin(),packet.edges.begin()+packet.count,[](const auto& edge){return edge.Valid();})) continue;
            for (unsigned index=0;index<packet.count;++index) atlas->Add(packet.edges[index]);
            state.incoming+=packet.count;
        } else if (host && size==sizeof(JoinPacket)) {
            JoinPacket packet;
            memcpy(&packet,bytes,sizeof(packet));
            if (packet.magic!=JoinPacket{}.magic || !packet.car.id || !packet.car.Valid()) continue;
            if (!packet.room && grid.Admission()) {
                Beacon reply; reply.room=grid.room; reply.mode=grid.mode; reply.capacity=grid.mode==Match?2:grid.capacity; reply.count=grid.Count();
                memcpy(reply.name,DisplayName(),sizeof(reply.name));
                sendPacket(ip,origin,reply);
                continue;
            }
            if (packet.room!=grid.room) continue;
            int slot=grid.Find(packet.car.id);
            if (slot<0 && grid.Admission()) slot=grid.Find(0);
            if (slot<=0) continue;
            auto& channel=channels[slot];
            if (channel.at && (channel.ip!=ip || channel.port!=origin || !Newer(packet.sequence,channel.sequence))) continue;
            observe(slot,channel.at?packet.sequence-channel.sequence:1,packet.lastHost);
            const auto delay=unsigned(now)-packet.lastHost;
            Tick confirmed=channel.at?channel.confirmed:now;
            if (packet.lastHost && delay<HostTimeout && delay<=now) confirmed=now-delay;
            if (grid.phase==Running && grid.elapsed<0 && channel.Disconnected(now)) line[slot]=packet.car.pos;
            channel={ip,packet.sequence,origin,now,confirmed};
            auto& driver=grid.pilots[slot].car;
            if (packet.revision!=grid.revision) packet.car.ready=0;
            if (grid.phase!=Lobby) packet.car.police=driver.police;
            driver=packet.car;
            motion[slot].Push(driver,now);
        } else if (!host && (!address || (address==ip && (!grid.room || lostAt))) && origin==port && size==sizeof(Beacon)) {
            Beacon packet;
            memcpy(&packet,bytes,sizeof(packet));
            if (packet.magic==Beacon{}.magic && packet.room && !packet.name[15] && packet.mode<=Match &&
                packet.capacity>=2 && packet.capacity<=Seats && packet.count && packet.count<packet.capacity) {
                if (lostAt) {
                    if (packet.room!=grid.room) { replacement=packet; replacementAt=now; }
                    continue;
                }
                List(ip,packet,now);
                found=packet; offer=ip; advertised=now;
                if (address) Join(ip,packet.room);
            }
        } else if (!host && address==ip && origin==port && size==sizeof(Grid)) {
            Grid packet;
            memcpy(&packet,bytes,sizeof(packet));
            if (!packet.Valid() || !grid.room || packet.room!=grid.room || ((seen || lostAt) && !Newer(packet.sequence,grid.sequence)) || !packet.pilots[0].car.id || packet.Find(self.id)<1) continue;
            if (packet.phase!=Lobby || packet.revision!=grid.revision) self.ready=0;
            observe(0,seen?packet.sequence-grid.sequence:1,packet.pilots[packet.Find(self.id)].car.echo);
            if (lostAt) ++reconnects;
            for (unsigned i=0;i<Seats;++i) motion[i].Push(packet.pilots[i].car,now);
            lostAt=0; replacement={}; grid=packet; seen=now;
        }
    }
    if (host) {
        bool missing=false;
        for (unsigned slot=1;slot<Seats;++slot) {
            auto& channel=channels[slot];
            if (!channel.at) continue;
            auto& row=grid.pilots[slot];
            const bool disconnected=channel.Disconnected(now);
            if (!disconnected && Age(slot,now)<250) continue;
            row.car.live=row.car.ready=0;
            if (disconnected && grid.phase==Running && row.finish<0) missing=true;
            if (!disconnected || pauseUsed>=PauseLimit) row.contact=0;
            if (grid.phase==Lobby && now-channel.at>=5000) {
                row={}; grid.stats[slot]={}; channel={}; quality[slot]={}; sync[slot]={};
                if (grid.mode==Match) { grid.Reset(); self.ready=0; }
            }
        }
        if (grid.phase==Running) {
            const bool wasPaused=grid.paused!=0;
            if (missing || wasPaused) {
                const auto hold=std::min<Tick>(now-lastStep,PauseLimit-pauseUsed);
                start+=hold;
                pauseUsed+=unsigned(hold);
                grid.paused=missing?PauseLimit-pauseUsed:0;
            }
            lastStep=now;
            if (now<start) for (unsigned slot=0;slot<Seats;++slot) {
                const auto& car=grid.pilots[slot].car;
                if (!car.id || channels[slot].Disconnected(now)) continue;
                if (wasPaused) line[slot]=car.pos;
                else if (!car.live || Distance(car.pos,line[slot])>10) {
                    grid.Reset(grid.mode==Match); self.ready=0; break;
                }
            }
            grid.Step(int(std::int64_t(now)-std::int64_t(start)));
        }
        for (unsigned i=0;i<Seats;++i) {
            const auto& car=grid.pilots[i].car;
            if (car.id && car.live && car.speed>=0 && car.speed<=1500)
                grid.stats[i].peak=std::max<unsigned>(grid.stats[i].peak,unsigned(car.speed+.5f));
        }
        if (grid.Admission() && now-advertised>=1000) {
            Beacon packet; packet.room=grid.room; packet.mode=grid.mode; packet.capacity=grid.mode==Match?2:grid.capacity; packet.count=grid.Count();
            memcpy(packet.name,DisplayName(),sizeof(packet.name));
            sendPacket(port==39715?INADDR_BROADCAST:htonl(INADDR_LOOPBACK),port+1,packet); advertised=now;
        }
    } else {
        for (auto& item:listings) if (item.ip && now-item.at>3200) item={};
        if (now-advertised>3200) offer=0;
        if (replacement.room && now-replacementAt>3200) replacement={};
        // Preserve the original endpoint and race while checking for a restarted host.
        if (lostAt && address && now-lostAt>=2000 && now-probeAt>=1500) {
            JoinPacket probe;
            probe.car=self;
            sendPacket(address,port,probe);
            probeAt=now;
        }
        if (seen && now-seen>=HostTimeout) {
            lostAt=now; seen=0; self.ready=0; quality={};
            if (grid.phase==Lobby) for (auto& row:grid.pilots) row.car.live=row.car.ready=0;
        }
    }
    if (atlas && grid.room && now-sharedAt>=100) {
        sharedAt=now;
        auto share=[&](unsigned slot,unsigned ip,unsigned short destination) {
            const auto& state=sync[slot];
            RoadPacket packet;
            packet.room=grid.room; packet.pilot=self.id; packet.requested=state.incoming;
            packet.start=std::min<unsigned>(state.outgoing,unsigned(atlas->edges.size()));
            packet.count=unsigned(std::min<size_t>(packet.edges.size(),atlas->edges.size()-packet.start));
            std::copy_n(atlas->edges.begin()+packet.start,packet.count,packet.edges.begin());
            sendPacket(ip,destination,packet);
        };
        if (host) {
            for (unsigned slot=1;slot<Seats;++slot) {
                const auto& channel=channels[slot];
                if (channel.at && now-channel.at<HostTimeout) share(slot,channel.ip,channel.port);
            }
        } else if (seen && now-seen<HostTimeout) share(0,address,port);
    }
    if (now-sent<(!host && !grid.room?400:33)) return;
    sent=now;
    if (host) {
        ++grid.sequence;
        auto snapshot=grid;
        for (unsigned slot=1;slot<Seats;++slot) if (channels[slot].at) {
            snapshot.pilots[slot].car.age=Age(slot,now);
        }
        for (const auto& channel:channels) if (channel.at && now-channel.at<5000) sendPacket(channel.ip,channel.port,snapshot);
    } else if (address) {
        JoinPacket packet; packet.room=grid.room; packet.sequence=++serial; packet.car=self; packet.revision=grid.revision;
        packet.lastHost=grid.pilots[0].car.echo;
        sendPacket(address,port,packet);
    }
}
namespace {
bool Sane(const Point& point);
struct Heading {
    std::uint32_t tag=0x31484c52, sequence=0, host=0;
    Point forward{};
};
static_assert(sizeof(Heading)==24);
struct Score {
    std::uint32_t tag=0x31444c52, sequence=0, hostWins=0, guestWins=0;
};
static_assert(sizeof(Score)==16);
struct Probe {
    std::uint32_t tag=0x31504c52, sequence=0, reply=0;
};
static_assert(sizeof(Probe)==12);
bool UnitVector(const Point& value) {
    return Sane(value) && std::abs(Distance(value,{})-1.f)<.01f;
}
bool Sane(const Point& point) {
    for (float value : point)
        if (!std::isfinite(value) || std::abs(value) > 10000000.f) return false;
    return true;
}
}

float Distance(const Point& first, const Point& second) {
    return std::hypot(first[0]-second[0], first[1]-second[1], first[2]-second[2]);
}

bool Valid(const Frame& frame) {
    return frame.tag == Frame{}.tag && frame.host <= 1 && frame.driving <= 1 &&
        frame.marked <= 1 && frame.racing <= frame.marked &&
        Sane(frame.position) && Sane(frame.goal) && frame.elapsed >= -5000 && frame.elapsed <= MaxTime &&
        frame.hostTime >= -1 && frame.hostTime <= MaxTime && frame.guestTime >= -1 && frame.guestTime <= MaxTime;
}

bool PrivateAddress(const char* address) {
    IN_ADDR parsed{};
    if (InetPtonA(AF_INET, address, &parsed) != 1) return false;
    const auto ip = ntohl(parsed.s_addr);
    return (ip >> 24) == 10 || (ip >> 20) == 0xac1 || (ip >> 16) == 0xc0a8 || ip == 0x7f000001;
}

std::string LocalAddresses() {
    ULONG bytes = 0;
    if (GetIpAddrTable(nullptr,&bytes,FALSE) != ERROR_INSUFFICIENT_BUFFER) return {};
    std::vector<unsigned char> buffer(bytes);
    auto* table = reinterpret_cast<MIB_IPADDRTABLE*>(buffer.data());
    if (GetIpAddrTable(table,&bytes,FALSE) != NO_ERROR) return {};
    std::string addresses;
    for (DWORD index=0; index<table->dwNumEntries; ++index) {
        const auto& row = table->table[index];
        char text[INET_ADDRSTRLEN]{};
        if (row.dwAddr == htonl(INADDR_LOOPBACK) || !InetNtopA(AF_INET,&row.dwAddr,text,sizeof(text)) ||
            !PrivateAddress(text)) continue;
        if (!addresses.empty()) addresses += "  |  ";
        addresses += text;
    }
    return addresses;
}

void Race::Mark(Point goal) {
    state = {};
    start=hostPassed=guestPassed=0;
    state.marked = 1;
    state.goal = goal;
}

bool Race::Append(Point gate) {
    if (state.racing || count>=gates.size() || !Sane(gate) ||
        (count && Distance(gate,gates[count-1])<60)) return false;
    gates[count++]=gate;
    return true;
}

void Race::Reverse() {
    if (!Finished() || !duel.enabled || duel.Complete()) return;
    std::reverse(gates.begin(),gates.begin()+count);
    Mark(origin);
}

bool Race::Ready(const Point& local, const Point& remote) const {
    return state.marked && !state.racing && !duel.Complete() && Distance(local, remote) < 40.f &&
        (!count || Distance(gates[count-1],state.goal)>=60) &&
        Distance(local, Target(true)) >= 100.f && Distance(remote, Target(true)) >= 100.f;
}

void Race::Begin(Tick now, const Point& local, const Point& remote) {
    if (!Ready(local,remote)) return;
    origin = local;
    start = now + 5000;
    state.racing = 1;
    state.elapsed = -5000;
}

void Race::Update(Tick now, const Point* local, const Point* remote) {
    if (!state.racing || Finished()) return;
    if (now < start) {
        if (!local || !remote || Distance(*local,*remote) >= 40.f ||
            Distance(*local,Target(true)) < 100.f || Distance(*remote,Target(true)) < 100.f) {
            Mark(state.goal);
            return;
        }
        state.elapsed = -static_cast<int>(start-now);
        return;
    }
    state.elapsed = static_cast<int>((std::min)(now-start, Tick{MaxTime}));
    if (state.elapsed == MaxTime) return;
    auto advance=[&](const Point* position,unsigned& passed,int& time) {
        if (!position || time>=0) return;
        if (passed<count) {
            if (Distance(*position,gates[passed])<=FinishRadius) ++passed;
        } else if (Distance(*position,state.goal)<=FinishRadius) time=state.elapsed;
    };
    advance(local,hostPassed,state.hostTime);
    advance(remote,guestPassed,state.guestTime);
    if (duel.enabled && Finished()) {
        if (state.hostTime < state.guestTime) ++duel.hostWins;
        if (state.guestTime < state.hostTime) ++duel.guestWins;
    }
}

int Link::Open(const char* address, bool hosting, unsigned short localPort, unsigned short peerPort) {
    Close();
    if (!PrivateAddress(address) || (localPort == peerPort && !strcmp(address,"127.0.0.1"))) return WSAEINVAL;
    WSADATA data{};
    const int error = WSAStartup(MAKEWORD(2,2), &data);
    if (error) return error;
    handle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in local{}, remote{};
    local.sin_family = remote.sin_family = AF_INET;
    local.sin_port = htons(localPort);
    remote.sin_port = htons(peerPort);
    InetPtonA(AF_INET, address, &remote.sin_addr);
    if (remote.sin_addr.s_addr == htonl(INADDR_LOOPBACK)) local.sin_addr = remote.sin_addr;
    BOOL exclusive = TRUE;
    u_long nonblocking = 1;
    if (handle == INVALID_SOCKET ||
        setsockopt(handle,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,reinterpret_cast<const char*>(&exclusive),sizeof(exclusive)) ||
        bind(handle,reinterpret_cast<sockaddr*>(&local),sizeof(local)) ||
        connect(handle,reinterpret_cast<sockaddr*>(&remote),sizeof(remote)) ||
        ioctlsocket(handle,FIONBIO,&nonblocking)) {
        const int reason = WSAGetLastError();
        if (Active()) Close(); else WSACleanup();
        return reason;
    }
    host = hosting;
    return 0;
}

void Link::Close() {
    if (Active()) {
        closesocket(handle);
        WSACleanup();
    }
    handle = INVALID_SOCKET;
    sequence = 0;
    lastSeen = lastSent = 0;
    peer = {};
    remoteDuel = {};
    scoreSequence = 0;
    directionAt = directionSequence = 0;
    quality={};
    pilotAt=progressAt=0;
}

const Pilot* Link::Rival(Tick now) const {
    return Peer(now) && pilotAt && now>=pilotAt && now-pilotAt<500?&rival:nullptr;
}

const Frame* Link::Peer(Tick now) const {
    return lastSeen && now >= lastSeen && now-lastSeen < 1000 ? &peer : nullptr;
}

const Point* Link::Direction(Tick now) const {
    const auto* current=Peer(now);
    if (!current || !current->driving || !directionAt || now<directionAt || now-directionAt>=250) return nullptr;
    const auto delta=static_cast<std::int32_t>(current->sequence-directionSequence);
    return delta>=-1 && delta<=2 ? &direction : nullptr;
}

int Link::Exchange(Tick now, const Point* local, Race& race, const Point* forward) {
    if (!Active()) return WSAENOTSOCK;
    if (local && !Sane(*local)) local = nullptr;
    if (!Peer(now)) { remoteDuel = {}; quality={}; }
    for (int count=0; count<32; ++count) {
        Frame packet{};
        const int bytes = recv(handle,reinterpret_cast<char*>(&packet),sizeof(packet),0);
        if (bytes == SOCKET_ERROR) {
            const int reason = WSAGetLastError();
            if (reason == WSAEWOULDBLOCK || reason == WSAECONNRESET) break;
            if (reason == WSAEMSGSIZE) continue;
            return reason;
        }
        if (bytes==sizeof(Pilot) && packet.tag==Pilot{}.tag) {
            Pilot info;
            std::memcpy(&info,&packet,sizeof(info));
            if (!std::isfinite(info.speed) || info.speed< -1 || info.speed>1500 ||
                info.name[15] || info.model[31] || (pilotAt && now-pilotAt<500 &&
                static_cast<std::int32_t>(info.sequence-rival.sequence)<=0)) continue;
            for (auto* text:{info.name,info.model})
                for (;*text;++text) if (static_cast<unsigned char>(*text)<32 || static_cast<unsigned char>(*text)>126) *text='?';
            rival=info;
            pilotAt=now;
            continue;
        }
        if (!host && bytes==sizeof(Progress) && packet.tag==Progress{}.tag) {
            Progress update;
            std::memcpy(&update,&packet,sizeof(update));
            if (update.count>race.gates.size() || update.passed>update.count || !Sane(update.target) ||
                (progressAt && now-progressAt<500 && static_cast<std::int32_t>(update.sequence-progress.sequence)<=0)) continue;
            progress=update;
            progressAt=now;
            continue;
        }
        if (bytes==sizeof(Probe)) {
            Probe probe;
            std::memcpy(&probe,&packet,sizeof(probe));
            if (probe.tag!=Probe{}.tag || probe.reply>1) continue;
            if (!probe.reply) {
                probe.reply=1;
                send(handle,reinterpret_cast<const char*>(&probe),sizeof(probe),0);
            } else if (quality.sent && quality.answered<quality.sent && quality.probe==probe.sequence &&
                       now>=quality.sent && now-quality.sent<1000) {
                quality.ping=int(now-quality.sent);
                quality.answered=now;
            }
            continue;
        }
        if (!host && bytes == sizeof(Score)) {
            Score score;
            std::memcpy(&score,&packet,sizeof(score));
            if (score.tag!=Score{}.tag || score.hostWins>2 || score.guestWins>2 ||
                (score.hostWins==2 && score.guestWins==2)) continue;
            if (remoteDuel.enabled && static_cast<std::int32_t>(score.sequence-scoreSequence)<=0) continue;
            remoteDuel={true,score.hostWins,score.guestWins};
            scoreSequence=score.sequence;
            continue;
        }
        if (bytes == sizeof(Heading)) {
            Heading update;
            std::memcpy(&update,&packet,sizeof(update));
            if (update.tag!=Heading{}.tag || update.host!=unsigned(!host) || !UnitVector(update.forward)) continue;
            if (directionAt && now-directionAt<250 && static_cast<std::int32_t>(update.sequence-directionSequence)<=0) continue;
            direction=update.forward;
            directionAt=now;
            directionSequence=update.sequence;
            continue;
        }
        if (bytes != sizeof(packet) || !Valid(packet) || (packet.host != 0) == host) continue;
        if (Peer(now) && static_cast<std::int32_t>(packet.sequence-peer.sequence) <= 0) continue;
        quality.Observe(Peer(now)?packet.sequence-peer.sequence:1);
        peer = packet;
        if (!packet.driving) directionAt=0;
        lastSeen = now;
    }
    const Frame* current = Peer(now);
    if (host) race.Update(now,local,current && current->driving ? &current->position : nullptr);
    else {
        race.state = current ? *current : Frame{};
        const auto delta=static_cast<std::int32_t>(race.state.sequence-scoreSequence);
        if (!current || delta>2 || delta < -1) remoteDuel={};
        race.duel=remoteDuel;
        const auto lag=static_cast<std::int32_t>(race.state.sequence-progress.sequence);
        if (current && progressAt && now-progressAt<1000 && lag>=-1 && lag<=10) {
            race.count=progress.count;
            race.guestPassed=progress.passed;
            if (progress.passed<progress.count) race.gates[progress.passed]=progress.target;
            race.start=progress.start;
        } else if (!current || !progressAt || now-progressAt>=1000) {
            race.count=race.guestPassed=0;
            race.start=0;
        }
    }
    if (lastSent && now-lastSent < 50) return 0;
    Frame packet = host ? race.state : Frame{};
    packet.sequence = ++sequence;
    packet.host = host;
    packet.driving = local != nullptr;
    packet.position = local ? *local : Point{};
    lastSent = now;
    if (send(handle,reinterpret_cast<const char*>(&packet),sizeof(packet),0) == SOCKET_ERROR) {
        const int reason = WSAGetLastError();
        if (reason != WSAEWOULDBLOCK && reason != WSAECONNRESET) return reason;
        return 0;
    }
    localPilot.sequence=sequence;
    send(handle,reinterpret_cast<const char*>(&localPilot),sizeof(localPilot),0);
    if (host) {
        Progress update;
        update.sequence=sequence;
        update.start=race.start;
        update.count=race.count;
        update.passed=race.guestPassed;
        update.target=race.Target(false);
        send(handle,reinterpret_cast<const char*>(&update),sizeof(update),0);
    }
    if (current && (!quality.sent || now-quality.sent>=1000)) {
        Probe probe;
        probe.sequence=sequence;
        quality.probe=sequence;
        quality.sent=now;
        send(handle,reinterpret_cast<const char*>(&probe),sizeof(probe),0);
    }
    if (host && race.duel.enabled) {
        Score score;
        score.sequence=sequence;
        score.hostWins=race.duel.hostWins;
        score.guestWins=race.duel.guestWins;
        send(handle,reinterpret_cast<const char*>(&score),sizeof(score),0);
    }
    if (local && forward && UnitVector(*forward)) {
        Heading update;
        update.sequence=sequence;
        update.host=host;
        update.forward=*forward;
        send(handle,reinterpret_cast<const char*>(&update),sizeof(update),0);
    }
    return 0;
}
}
