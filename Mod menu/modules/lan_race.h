#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace nfsmod::lan {
using Point = std::array<float,3>;
using Tick = std::uint64_t;
constexpr unsigned short Port = 39714;
constexpr int MaxTime = 3600000;
constexpr float FinishRadius = 25.f;

struct Frame {
    std::uint32_t tag = 0x314e4c52, sequence = 0, host = 0, driving = 0;
    Point position{};
    std::uint32_t marked = 0, racing = 0;
    Point goal{};
    int elapsed = 0, hostTime = -1, guestTime = -1;
};
static_assert(sizeof(Frame) == 60);
float Distance(const Point& first, const Point& second);
bool Valid(const Frame& frame);
bool PrivateAddress(const char* address);
std::string LocalAddresses();

struct Duel {
    bool enabled = false;
    unsigned hostWins = 0, guestWins = 0;
    bool Complete() const { return hostWins == 2 || guestWins == 2; }
};

struct Race {
    Frame state{};
    Duel duel{};
    Point origin{};
    Tick start = 0;
    std::array<Point,8> gates{};
    unsigned count=0, hostPassed=0, guestPassed=0;
    bool Append(Point gate);
    Point Target(bool hosting) const {
        const auto passed=hosting?hostPassed:guestPassed;
        return passed<count?gates[passed]:state.goal;
    }
    void Mark(Point goal);
    bool Finished() const { return state.racing && state.hostTime >= 0 && state.guestTime >= 0; }
    void Reverse();
    bool Ready(const Point& local, const Point& remote) const;
    void Begin(Tick now, const Point& local, const Point& remote);
    void Update(Tick now, const Point* local, const Point* remote);
};

struct Quality {
    std::uint64_t received=0;
    unsigned window=0;
    Tick sent=0,answered=0;
    std::uint32_t probe=0;
    int ping=-1;
    void Observe(std::uint32_t gap) {
        if (!gap) return;
        received=gap>=64?1:(received<<gap)|1;
        window=gap>=64 || window+gap>=64?64:window+gap;
    }
    float Loss() const {
        if (window<2) return -1;
        unsigned count=0;
        for (auto bits=received;bits;bits&=bits-1) ++count;
        return 100.f*(window-count)/window;
    }
    int Ping(Tick now) const { return answered && now>=answered && now-answered<2500?ping:-1; }
};

struct Pilot {
    std::uint32_t tag=0x32494c52, sequence=0;
    float speed=-1;
    char name[16]="Piloto", model[32]="";
};
static_assert(sizeof(Pilot)==60);
struct Progress {
    std::uint32_t tag=0x32434c52, sequence=0;
    Tick start=0;
    unsigned count=0, passed=0;
    Point target{};
};
class Link {
    std::uintptr_t handle = ~std::uintptr_t{0};
    Tick lastSeen = 0, lastSent = 0;
    std::uint32_t sequence = 0;
    bool host = false;
    Frame peer{};
public:
    Link() = default;
    Link(const Link&) = delete;
    Link& operator=(const Link&) = delete;
    bool Active() const { return handle != ~std::uintptr_t{0}; }
    bool Hosting() const { return host; }
    int Open(const char* address, bool hosting, unsigned short localPort = Port, unsigned short peerPort = Port);
    void Close();
    int Exchange(Tick now, const Point* local, Race& race, const Point* forward=nullptr);
    const Frame* Peer(Tick now) const;
    const Point* Direction(Tick now) const;
    Tick ReceivedAt() const { return lastSeen; }
    const Quality& Diagnostics() const { return quality; }
    Pilot localPilot{};
    const Pilot* Rival(Tick now) const;
private:
    Pilot rival{};
    Progress progress{};
    Tick pilotAt=0, progressAt=0;
    Quality quality{};
    Duel remoteDuel{};
    std::uint32_t scoreSequence=0;
    Point direction{};
    Tick directionAt=0;
    std::uint32_t directionSequence=0;
};
}
