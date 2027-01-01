#include "../modules/lan_race.h"
#include "../core/arcade.h"
#include "../core/career.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <thread>
#include <chrono>

using namespace nfsmod::lan;

static void TestDriving() {
    using namespace nfsmod;
    esp::Entity car;
    car.forwardValid=car.speedKmhValid=car.velocityValid=true;
    car.forward={0,0,1}; car.identity=1; car.observedAt=2000;
    car.rpm=5500; car.gearCode=4; car.nitro=80;
    arcade::Run run;
    const auto& motion=run.driving;
    auto sample=[&](Point velocity,unsigned delay=100) {
        car.velocity=velocity;
        car.speedKmh=Distance(velocity,{})*3.6f;
        car.observedAt+=delay;
        for (int axis=0;axis<3;++axis) car.position[axis]+=velocity[axis]*delay*.001f;
        run.Sample(car,false,20261215);
    };
    sample({0,0,20}); assert(!motion.measured && !run.rateValid);
    car.nitro=78; sample({0,0,21});
    assert(motion.measured && motion.accel==10 && motion.braking==0 && run.rateValid && run.rate==-20);
    sample({0,0,20}); assert(motion.braking==10 && motion.accel==0);
    sample({.980665f,0,20}); assert(std::abs(motion.lateralG-1)<.001f);
    sample({0,0,-25}); assert(motion.reverse && !motion.drift && !run.corner);
    for (int step=0;step<4;++step) sample({20,0,20});
    assert(motion.drift && std::abs(motion.angle-45)<.01f && run.book.sessions[0].points==100);
    sample({0,5,20}); sample({0,5,20}); assert(!motion.flight);
    sample({0,4,20}); sample({0,3,20}); assert(motion.flight==200 && !motion.falling);
    for (int up=2;up>=-1;--up) sample({0,float(up),20});
    assert(motion.falling && !motion.drift);
    sample({0,0,20}); assert(!motion.flight && !motion.falling);
    sample({0,0,50},300); assert(!motion.measured && !run.rateValid);
    sample({0,0,51}); car.position[0]+=1000; sample({0,0,52}); assert(!motion.measured);
    car.identity=2; sample({0,0,21}); assert(!motion.measured);
    car.velocityValid=false; sample({0,0,21}); assert(!motion.valid);
    car.velocityValid=true; car.rpm=std::numeric_limits<float>::quiet_NaN(); car.nitro=101;
    sample({0,0,21}); assert(run.gear==-1 && run.rpm==-1 && !run.rateValid && run.nitro==-1);
    car.position={}; car.velocity={0,0,20}; car.speedKmh=72;
    auto other=car; other.position={0,0,40}; other.velocity={0,0,-20};
    arcade::Forecast forecast{};
    assert(arcade::Collision(car,other,forecast) && forecast.back()[2]==10);
    assert(!arcade::Collision(car,other,forecast,0,.7f) && forecast.back()[0]<-10);
    other.position[1]=10; assert(!arcade::Collision(car,other,forecast));
    other.velocity={20,0,0}; assert(!arcade::Collision(car,other,forecast) && forecast.back()[0]==30);
    arcade::Turn turn;
    assert(turn.Observe(car)==0); car.observedAt+=100;
    car.velocity={20*std::sin(.05f),0,20*std::cos(.05f)};
    assert(std::abs(turn.Observe(car)-.25f)<.001f);
    car.identity=3; assert(turn.Observe(car)==0);
    puts("OK: XYZ, slip, reverse, jump, fall, acceleration, braking, lateral g, gaps, nitro and curved radar");
}
static void TestArcade() {
    using namespace nfsmod;
    arcade::Run run;
    esp::Entity car;
    car.model="One"; car.identity=1; car.forwardValid=car.speedKmhValid=true;
    car.forward={1,0,0}; car.speedKmh=216; car.observedAt=1500; car.nitro=100;
    auto drive=[&](bool police=false) {
        run.Sample(car,police,20261214);
        car.observedAt+=100;
        car.position[0]+=6;
    };
    run.Start(arcade::Challenge::Speed);
    run.replay.Record();
    car.speedKmh=0; drive(); assert(run.replay.take.empty());
    car.speedKmh=216;
    drive(); car.nitro=70; drive(); car.nitro=80;
    for (int step=0;step<49;++step) drive();
    assert(run.book.sessions[0].points==500 && run.book.cars[0].challenges==1);
    assert(run.book.sessions[0].spent==30 && run.book.sessions[0].gained==10);
    assert(run.replay.Save() && run.replay.saved.back().ms==5000);
    run.replay.Arm(); drive(); assert(run.replay.waiting);
    car.position=run.replay.saved.front().position; drive(); assert(run.replay.playing);
    car.observedAt+=50; drive(); assert(run.replay.current.position[0]==15);
    run.Start(arcade::Challenge::Escape);
    drive(true); drive(); assert(!run.progress);
    for (int step=0;step<100;++step) drive(true);
    assert(run.book.sessions[0].points==1250 && !run.replay.playing && run.replay.finished);
    arcade::Career history;
    const auto key=run.replay.Key();
    assert(history.SaveTime(key,run.replay) && !history.SaveTime(key,run.replay));
    assert(history.Find(key)->best==run.replay.elapsed);
    car.forward={.8f,0,.6f};
    car.velocityValid=true; car.velocity={60,0,0};
    for (int step=0;step<4;++step) drive();
    assert(run.book.sessions[0].points==1350);
    car.model="Two"; car.identity=2; drive();
    assert(!run.book.sessions[0].points && run.book.sessions[1].points==1350 && run.book.cars[1].peak==216);
    car.observedAt+=500; car.nitro=0; drive();
    assert(!run.book.sessions[0].spent && run.book.Valid());
    car.nitro=132; car.rpm=90000; car.gearCode=240; drive();
    assert(run.gear==-1 && run.rpm==-1 && run.nitro==-1 && !run.book.sessions[0].gained);
    car.nitro=25; car.rpm=6200; car.gearCode=4; drive();
    assert(run.gear==4 && run.rpm==6200 && run.nitro==25);
    puts("OK: arcade goals, nitro, drift, replay interpolation, sessions and records");
}

static void TestRoomRecovery() {
    Driver sample;
    sample.roll=-.6f; sample.wheel=6.284f; sample.effects=7;
    assert(sample.Valid());
    sample.roll=.601f; assert(!sample.Valid());
    sample.roll=-.601f; assert(!sample.Valid());
    sample.roll=std::numeric_limits<float>::quiet_NaN(); assert(!sample.Valid());
    sample.roll=.6f; sample.wheel=-.001f; assert(!sample.Valid());
    sample.wheel=6.285f; assert(!sample.Valid());
    sample.wheel=std::numeric_limits<float>::quiet_NaN(); assert(!sample.Valid());
    sample.wheel=0; sample.effects=8; assert(!sample.Valid());
    Grid check;
    check.room=1; check.paused=1; assert(!check.Valid());
    check.phase=Running; check.paused=PauseLimit; assert(check.Valid());
    ++check.paused; assert(!check.Valid());
    check.Reset(); assert(!check.paused && check.Valid());
    check.magic=0x34444c52; assert(!check.Valid());

    constexpr unsigned short port=39838;
    constexpr unsigned loopback=0x0100007f;
    Room host,guest;
    assert(!host.Open(true,91,port) && !guest.Open(false,92,0));
    guest.Join(loopback,91);
    host.self.ready=host.self.live=guest.self.ready=guest.self.live=1;
    guest.self.roll=-.6f; guest.self.wheel=6.284f; guest.self.effects=7;
    auto& grid=host.grid;
    assert(grid.route.Add({200,0,0}) && grid.route.Add({400,0,0}));
    Tick now=1000;
    auto pump=[&](unsigned steps) {
        for (unsigned step=0;step<steps;++step) {
            now+=50;
            guest.Pump(now,port); host.Pump(now,port);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    };
    pump(12);
    auto& rival=grid.pilots[1];
    const auto& copy=guest.grid.pilots[1];
    assert(rival.car.id==92 && copy.car.roll==-.6f && copy.car.wheel==6.284f && copy.car.effects==7);
    rival.score=6;
    assert(host.Start(now));
    pump(8);
    for (unsigned step=0;step<12;++step) {
        guest.sent=now+50;
        pump(1);
    }
    assert(grid.paused && guest.grid.paused && grid.elapsed<0 && !rival.car.live);
    const int countdown=grid.elapsed;
    host.self.pos={30,0,0}; guest.self.pos={40,0,0};
    guest.address=0;
    pump(26);
    assert(!guest.seen && copy.score==6 && grid.elapsed==countdown && grid.phase==Running);
    guest.address=loopback;
    pump(10);
    assert(guest.seen && !grid.paused && grid.phase==Running && grid.elapsed<0 && grid.elapsed>=countdown);
    pump(100);
    assert(grid.elapsed>0 && grid.round==1);
    host.self.pos=guest.self.pos={200,0,0};
    pump(10);
    assert(rival.passed==1 && copy.passed==1);
    guest.address=0;
    pump(10);
    const int frozen=grid.elapsed;
    const unsigned remaining=grid.paused;
    host.self.pos={400,0,0};
    pump(110);
    assert(!guest.seen && copy.passed==1 && copy.score==6 && grid.elapsed==frozen);
    assert(grid.paused && grid.paused+5500==remaining && grid.pilots[0].finish<0 && rival.score==6);
    guest.address=loopback;
    pump(10);
    assert(guest.seen && !grid.paused && !guest.grid.paused && grid.round==1 && rival.car.live);
    assert(grid.elapsed>=frozen && grid.elapsed<=frozen+500 && grid.pilots[0].finish>=0 && copy.passed==1);
    guest.address=0;
    pump(10);
    assert(grid.paused && grid.paused<remaining-5500);
    const int beforeLimit=grid.elapsed;
    now+=grid.paused;
    pump(1);
    assert(!grid.paused && grid.elapsed==beforeLimit+50 && rival.car.id==92 && rival.passed==1);
    guest.self.pos={400,0,0}; guest.address=loopback;
    pump(12);
    assert(grid.phase==Results && guest.grid.phase==Results && rival.finish>=0 && copy.passed==2);
    assert(grid.pilots[0].score==10 && rival.score==12 && copy.score==12 && guest.grid.round==1);
    guest.Close(); host.Close();
    puts("OK: UDP effects, countdown recovery, reserved progress, bounded pause and single scoring");
}

static void TestGrid() {
    Room server,browser;
    assert(!server.Open(true,11,39834) && !browser.Open(false,22,39834));
    strcpy_s(server.self.name,"Anfitriao"); strcpy_s(server.self.model,"One:1"); server.self.speed=228;
    server.Pump(1100,39834);
    for (Tick now=1110;now<1400 && !browser.offer;now+=20) {
        std::this_thread::sleep_for(std::chrono::milliseconds(2)); browser.Pump(now,39834);
    }
    assert(browser.offer && browser.found.room==11 && !strcmp(browser.found.name,"Anfitriao"));
    browser.Join(browser.offer,browser.found.room);
    for (Tick now=1500;now<2000;now+=50) {
        browser.Pump(now,39834); server.Pump(now,39834);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    assert(browser.seen && !strcmp(browser.grid.pilots[0].car.model,"One:1") && browser.grid.pilots[0].car.speed==228);
    browser.Close(); server.Close();
    assert(!server.Open(true,81,39836) && !browser.Open(false,82,0));
    server.self.live=browser.self.live=1;
    server.self.pos={112.75f,18.125f,-701.375f};
    browser.Join(0x0100007f,0);
    assert(!browser.Direct("8.8.8.8") && browser.Direct("127.0.0.1"));
    for (Tick now=3000;now<3800;now+=50) {
        browser.self.pos={float(now-3000),10,99};
        browser.Pump(now,39836); server.Pump(now,39836);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    if (!browser.seen || browser.grid.room!=81 || browser.grid.pilots[0].car.pos!=server.self.pos) {
        puts("FAIL: direct IPv4 join without a broadcast or a room ID"); std::exit(31);
    }
    assert(browser.quality[0].Ping(3800)>=0 && server.quality[1].Ping(3800)>=0);
    assert(browser.Age(0,3800)<250 && browser.Age(0,4050)>=250);
    assert(server.Age(1,4050)>=250 && server.grid.pilots[1].car.pos==browser.self.pos);
    server.Pump(4050,39836);
    if (server.grid.pilots[1].car.live) { puts("FAIL: stale pilot still counted on track"); std::exit(32); }
    browser.self.pos={0,0,322};
    for (Tick now=4100;now<4500;now+=50) {
        browser.Pump(now,39836); server.Pump(now,39836);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    assert(server.grid.pilots[1].car.live && server.grid.pilots[1].car.pos==browser.self.pos);
    server.Close(); browser.Close();
    Grid duel;
    duel.mode=Match; duel.room=8;
    auto& first=duel.pilots[0]; auto& second=duel.pilots[1];
    first.car.id=8; second.car.id=9;
    first.car.live=second.car.live=first.car.ready=second.car.ready=1;
    assert(duel.route.Add({100,0,0}) && duel.route.Add({300,0,0}) && duel.Ready());
    duel.phase=Running; first.car.pos=second.car.pos={100,0,0}; duel.Step(100);
    first.car.pos={300,0,0}; duel.Step(200); second.car.pos=first.car.pos; duel.Step(300);
    assert(first.wins==1 && !duel.Complete()); duel.Next();
    assert(duel.route.gates[1]==Point{} && first.wins==1 && !first.car.ready);
    duel.phase=Running; first.car.pos=second.car.pos={100,0,0}; duel.Step(100);
    first.car.pos={}; duel.Step(200); second.car.pos={}; duel.Step(300);
    assert(duel.Complete() && first.wins==2); duel.Next(); assert(!first.wins);
    puts("OK: IP handshake, exact XYZ, round trip, stale signals, best of three and reverse course");
    puts("OK: loopback discovery, join, pilot, model and speed");
    Room host,guest,third;
    std::array<Room,3> extras;
    assert(!host.Open(true,10,39832));
    assert(!guest.Open(false,20,0) && !third.Open(false,30,0));
    guest.Join(0x0100007f,10); third.Join(0x0100007f,10);
    for (unsigned index=0;index<extras.size();++index) {
        auto& extra=extras[index];
        assert(!extra.Open(false,40+index,0));
        extra.Join(0x0100007f,10); extra.self.live=extra.self.ready=1;
    }
    for (auto* room:{&host,&guest,&third}) room->self.ready=room->self.live=1;
    auto& grid=host.grid;
    assert(grid.route.Add({200,0,0}) && !grid.route.Add({210,0,0}));
    auto pump=[&](Tick now) {
        guest.Pump(now,39832); third.Pump(now,39832);
        for (auto& extra:extras) extra.Pump(now,39832);
        host.Pump(now,39832);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    };
    for (Tick now=100;now<500;now+=50) pump(now);
    assert(grid.Find(0)<0 && grid.Find(30)>0 && guest.grid.Find(30)>0 && grid.Ready() && host.Start(500));
    for (Tick now=500;now<5500;now+=50) pump(now);
    assert(third.grid.elapsed<0 && grid.phase==Running);
    host.self.pos={200,0,0}; pump(5500);
    guest.self.pos={200,0,0}; third.self.pos={200,0,0};
    for (auto& extra:extras) extra.self.pos={200,0,0};
    for (Tick now=5550;now<6000;now+=50) pump(now);
    assert(grid.phase==Results && grid.pilots[0].score==10 && guest.grid.pilots[0].rank==1 && third.grid.phase==Results);
    assert(guest.grid.stats[0].victories==1 && guest.grid.stats[1].races==1);
    for (auto& extra:extras) { assert(extra.grid.phase==Results); extra.Close(); }
    grid.Reset(); grid.mode=Hunt; grid.pilots[0].car.police=1;
    for (auto& row:grid.pilots) if (row.car.id) row.car.ready=1;
    assert(grid.Ready()); grid.phase=Running;
    for (int time=100;time<=2000;time+=100) grid.Step(time);
    assert(grid.phase==Results && grid.pilots[0].score==20);
    grid.Reset(); grid.mode=Crown; grid.phase=Running;
    for (auto& row:grid.pilots) row.car.pos={};
    grid.pilots[0].car.pos={150,0,0};
    for (int time=100;time<=60000;time+=100) grid.Step(time);
    assert(grid.phase==Results && grid.pilots[0].lead==60000 && grid.pilots[0].score==30);
    grid.Reset(); host.self.ready=1;
    host.self.pos=grid.pilots[0].car.pos;
    for (auto& row:grid.pilots) if (row.car.id) { row.car.ready=1; row.car.pos={}; }
    assert(host.Start(6100)); host.Pump(6200,39832); assert(grid.phase==Lobby && !host.self.ready);
    grid.route.count=10; assert(!grid.Valid());
    guest.Close(); third.Close(); host.Close();
    puts("OK: six UDP pilots, countdown, false start, championship, capture, crown, invalid course");
}
static void TestCareer() {
    using namespace nfsmod;
    arcade::Season season;
    esp::Entity car;
    car.identity=1; car.speedKmh=180; car.speedKmhValid=car.forwardValid=true; car.forward={1,0,0};
    auto step=[&](bool cop=false,unsigned gained=0) {
        car.observedAt+=100; car.position[0]+=5; season.Update(car,cop,20261214,gained);
    };
    step(); season.Begin(arcade::Drag);
    for (int tick=0;tick<80;++tick) step();
    assert(season.data.drag[0]==8000 && season.medal==3);
    season.Begin(arcade::Drift);
    for (int tick=0;tick<600;++tick) step(false,tick%60?0:100);
    assert(season.data.drift==1000 && season.data.missions==2 && season.medal==4);
    season.Begin(arcade::Fugitive);
    for (int tick=0;tick<90;++tick) step(tick<60);
    assert(season.data.longest==6000 && season.medal==1);
    assert(season.data.course.Add({4000,0,0}) && season.data.course.Add({4100,0,0}));
    season.Begin(arcade::Explore);
    for (int tick=0;tick<60;++tick) step();
    assert(season.data.explored==1 && season.trial==arcade::Free);
    assert(!season.data.Daily(20261215,0,0) && !season.data.missions);
    auto other=car; other.forward={-1,0,0}; other.position[0]+=100;
    arcade::Forecast forecast{}; assert(arcade::Collision(car,other,forecast));
    other.position[1]=10; assert(!arcade::Collision(car,other,forecast));
    arcade::Run run;
    for (unsigned number=0;number<=12;++number) run.replay.saved.push_back({number*1000,{float(number*40),0,0},{1,0,0}});
    run.replay.Arm(); car.position={}; car.speedKmh=144;
    for (int tick=0;tick<=120;++tick) {
        car.observedAt+=100; car.position={float(tick*4),0,0}; run.Sample(car,false,20261214);
    }
    assert(run.replay.finished && run.replay.section==4 && run.replay.splits[3]==-300);
    run.replay.Arm();
    for (int tick=0;tick<=120;++tick) {
        car.observedAt+=100; car.position={float(tick*4),0,float(std::min(tick,120-tick))}; run.Sample(car,false,20261214);
    }
    assert(!run.replay.finished && !run.replay.section);
    puts("OK: partial times and missed sector");
    puts("OK: four trials, medals, daily rollover, collision and bridge");
}
static void TestAtlas() {
    using nfsmod::roads::Atlas;
    Atlas sample;
    for (int i=0;i<25;++i) sample.Trace({i*8.f,0,0},{i*8.f+8,0,0});
    sample.Trace({0,0,0},{8,0,0});
    Point end{};
    assert(sample.meters==200 && sample.Frontier({},end) && end[0]==200);
    assert(!sample.Frontier({0,80,0},end));
    assert(sample.SaveService({},2) && !sample.SaveService({8,0,0},2));
    assert(sample.SaveService(end,2) && sample.SaveService({},1));
    assert(sample.Closest({190,0,0},2)->position==end && !sample.Closest({},3));
    const auto path=sample.Route({},end);
    using nfsmod::roads::Direction;
    assert(!std::strcmp(Direction({},{0,0,1},end,path,false),"Direita"));
    assert(!std::strcmp(Direction({},{0,0,1},end,path,true),"Esquerda"));
    assert(!std::strcmp(Direction({},{},end,{},false),"GPS direto"));
    assert(!std::strcmp(Direction(end,{},end,path,false),"Chegou"));
    Atlas local,remote;
    local.Trace({-16,0,0},{16,0,0});
    local.Trace({16,0,0},{-16,0,0});
    local.Trace({16,0,0},{300,0,0});
    local.Trace({NAN,0,0},{16,0,0});
    assert(local.edges.size()==4 && local.Route({-16,0,0},{16,0,0}).size()==5);
    local.Trace({0,9,-16},{0,9,16});
    assert(local.Route({-16,0,0},{0,9,16}).empty());
    assert(!local.Add({{0,0,0},{8,0,0}}));
    local.places.push_back({{16,0,0},2,"Oficina"});
    assert(local.Nearby({}) && local.Nearby({})->type==2 && !local.Nearby({16,9,0}) && !local.Nearby({100,0,0}));
    for (int step=0;step<120;++step) remote.Trace({0,0,step*8.f},{0,0,step*8.f+8});
    Room host,guest;
    constexpr unsigned short port=39842;
    assert(!host.Open(true,81,port) && !guest.Open(false,82,0));
    guest.Join(0x0100007f,81);
    for (Tick now=1000;now<2600;now+=50) {
        guest.Pump(now,port,now<1450?nullptr:&remote);
        host.Pump(now,port,&local);
        if (now==1400) assert(local.edges.size()==8 && remote.edges.size()==120);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    assert(local.edges.size()==128 && remote.edges.size()==128 && remote.places.empty());
    assert(local.Route({-16,0,0},{0,0,960}).size()==123);
    assert(remote.Route({-16,0,0},{0,0,960}).size()==123);
    host.Close(); guest.Close();
    puts("OK: 3D roads, overpass, duplicate, jump, invalid data, routes, private favorites and bidirectional LAN pages");
}
static void TestRestart() {
    Room host,peer;
    constexpr unsigned short port=39848;
    assert(!host.Open(true,321,port) && !peer.Open(false,322,0));
    strcpy_s(host.title,"Serra");
    assert(peer.Direct("127.0.0.1"));
    auto tick=[&](Tick t) {
        host.Pump(t,port); peer.Pump(t,port);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    };
    for (Tick t=1000;t<2000;t+=50) tick(t);
    assert(peer.seen && !strcmp(peer.found.name,"Serra"));
    host.Close();
    assert(!host.Open(true,411,port));
    for (Tick t=2000;t<6500;t+=50) tick(t);
    assert(peer.lostAt && peer.grid.room==321 && peer.replacement.room==411);
    assert(!peer.AcceptReplacement(11000));
    assert(peer.AcceptReplacement(6500) && !peer.self.ready);
    for (Tick t=6500;t<7400;t+=50) tick(t);
    assert(peer.seen && peer.grid.room==411 && peer.restarts==1);
    host.Close();peer.Close();
    puts("OK 16.10: named rooms and confirmed recovery after host restart");
}
static void TestAlpha() {
    assert(Newer(0,0xffffffffu) && !Newer(2,2) && !Newer(1,2) && !Newer(0x80000000u,0));
    Room::Blend filter;
    Driver sample; sample.live=1; sample.id=1;
    for (Tick t:{100,133,166,240,250}) filter.Push(sample,t);
    assert(filter.jitter>0 && filter.duration<=80 && filter.interval>25);
    filter.Push(sample,500);
    assert(!filter.duration && !filter.jitter);
    puts("OK 16.00: sequence wrap, stale and variable cadence");
    Grid g;
    g.room=88; g.capacity=2; g.pilots[0].car.id=1;
    assert(g.Valid() && g.Admission());
    g.pilots[1].car.id=1; assert(!g.Valid());
    g.pilots[1].car.id=2; assert(g.Valid() && !g.Admission());
    g.stats[0].peak=1501; assert(!g.Valid());
    g.stats[0]={}; g.stats[1].victories=1; assert(!g.Valid());
    Room::Blend blend;
    Driver car; car.id=55; car.live=1;
    blend.Push(car,100); car.pos[0]=10; blend.Push(car,140);
    assert(blend.headingValid && blend.heading[0]==1 && blend.At(160)[0]==5 && blend.At(180)[0]==10);
    car.pos[0]=100; blend.Push(car,190); assert(!blend.headingValid && blend.At(190)[0]==100);
    car.id=56; car.pos[0]=101; blend.Push(car,220); assert(blend.At(220)[0]==101);
    Room server,client,late;
    constexpr unsigned short port=39846;
    assert(!server.Open(true,101,port) && !client.Open(false,102,0));
    assert(client.Direct("127.0.0.1"));
    server.grid.locked=1;
    server.self.live=client.self.live=1; client.self.speed=245;
    server.grid.mode=Crown; assert(server.grid.route.Add({350,0,0}));
    auto step=[&](Tick t) {
        client.Pump(t,port); server.Pump(t,port);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    };
    for (Tick t=1000;t<2000;t+=50) step(t);
    assert(!client.seen && !client.grid.room);
    server.grid.locked=0;
    for (Tick t=2000;t<3000;t+=50) step(t);
    assert(client.seen && client.grid.stats[1].peak==245 && client.receivedPackets && server.sentPackets);
    server.grid.locked=1;
    client.Pump(4100,port); client.Pump(5200,port);
    assert(!client.seen && !client.CanTakeOver(5200));
    for (Tick t=5300;t<6000;t+=50) step(t);
    assert(client.reconnects==1 && client.seen);
    server.Close(); client.Pump(6100,port); client.Pump(7500,port);
    assert(client.CanTakeOver(12000) && !client.TakeOver(12000,port));
    assert(client.host && client.grid.mode==Crown && client.grid.phase==Lobby &&
        client.grid.route.count==1 && client.grid.stats[0].peak==245 && !client.self.ready);
    assert(!late.Open(false,103,0) && late.Direct("127.0.0.1"));
    for (Tick t=12100;t<13300;t+=50) {
        late.Pump(t,port); client.Pump(t,port);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    assert(late.seen && late.grid.room==102 && late.grid.route.count==1);
    client.Close(); late.Close();
    puts("OK: LAN 15.90 admission, stats, interpolation, reconnect, takeover and rejoin");
}
int main() {
    TestAlpha(); TestRestart();
    TestAtlas();
    TestGrid(); TestRoomRecovery(); TestCareer();
    TestDriving();
    TestArcade();
    const auto addresses = LocalAddresses();
    puts(addresses.empty()?"No private IPv4 in test environment":"Private IPv4 available");
    assert(PrivateAddress("192.168.1.42") && PrivateAddress("10.1.2.3") && PrivateAddress("172.31.1.1"));
    assert(!PrivateAddress("172.32.1.1") && !PrivateAddress("8.8.8.8") && !PrivateAddress("host"));
    Frame invalid;
    invalid.position[0] = std::numeric_limits<float>::infinity();
    assert(!Valid(invalid));
    invalid = {};
    invalid.tag = 0;
    assert(!Valid(invalid));
    Race race, mirror;
    Point start{0,0,0}, friendStart{0,0,8}, goal{300,0,0};
    race.Mark(goal);
    assert(race.Ready(start,friendStart) && !race.Ready(start,goal));
    race.Begin(100,start,friendStart);
    race.Update(200,&start,nullptr);
    assert(!race.state.racing && race.state.goal == goal);
    Link host, guest;
    const Point firstHeading{1,0,0}, secondHeading{0,0,-1};
    bool sendHeading=true;
    assert(host.Open("127.0.0.1",true,39715,39716) == 0);
    assert(guest.Open("127.0.0.1",false,39716,39715) == 0);
    auto pump = [&](Tick now, const Point& first, const Point& second) {
        for (int step=0; step<6; ++step) {
            assert(!host.Exchange(now+step*50,&first,race,sendHeading?&firstHeading:nullptr));
            assert(!guest.Exchange(now+step*50,&second,mirror,sendHeading?&secondHeading:nullptr));
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    };
    Quality stats;
    assert(stats.Loss()<0);
    stats.Observe(1);
    stats.Observe(3);
    assert(stats.Loss()==50.f);
    for (int step=0;step<64;++step) stats.Observe(1);
    assert(stats.Loss()==0);
    stats.Observe(640);
    assert(stats.Loss()>98.f);
    pump(500,start,friendStart);
    assert(host.Diagnostics().Ping(800)>=0 && guest.Diagnostics().Ping(800)>=0);
    assert(host.Diagnostics().Ping(4000)<0);
    assert(host.Diagnostics().Loss()==0 && guest.Diagnostics().Loss()==0);
    puts("OK: LAN ping, timeout and sliding packet loss window");
    assert(host.Peer(800) && host.Peer(800)->position == friendStart);
    assert(guest.Peer(800) && mirror.state.goal == goal);
    assert(host.Direction(800) && *host.Direction(800)==secondHeading);
    assert(guest.Direction(800) && *guest.Direction(800)==firstHeading);
    assert(!guest.Direction(1100));
    sendHeading=false;
    race.Begin(900,start,friendStart);
    for (Tick now=900; now<6000; now+=300) pump(now,start,friendStart);
    assert(mirror.state.racing && mirror.state.elapsed > 0);
    assert(!guest.Direction(6000) && !host.Direction(6000));
    pump(6200,start,goal);
    assert(mirror.state.guestTime > 0 && mirror.state.hostTime == -1);
    pump(6700,goal,goal);
    assert(mirror.state.hostTime > mirror.state.guestTime && mirror.state.hostTime == race.state.hostTime);
    assert(!mirror.duel.enabled && race.duel.guestWins==0);
    assert(!host.Peer(8000));
    assert(!guest.Exchange(8000,nullptr,mirror));
    assert(!mirror.state.marked && !mirror.state.racing);
    race.Mark(goal);
    race.duel={true};
    sendHeading=true;
    pump(8200,start,friendStart);
    assert(mirror.duel.enabled && guest.Direction(8500));
    race.Begin(8500,start,friendStart);
    pump(13500,goal,friendStart);
    assert(race.duel.hostWins==0 && !race.Finished());
    pump(13800,goal,goal);
    assert(mirror.Finished() && mirror.duel.hostWins==1 && mirror.duel.guestWins==0);
    race.Reverse();
    assert(!race.state.racing && race.state.goal==start && race.Ready(goal,goal));
    race.Begin(14100,goal,goal);
    race.Update(14200,&goal,nullptr);
    assert(!race.state.racing && race.duel.hostWins==1);
    race.Begin(14400,goal,goal);
    race.Update(19400,&start,&start);
    assert(race.Finished() && race.duel.hostWins==1 && race.duel.guestWins==0);
    race.Reverse();
    race.Begin(19500,start,start);
    race.Update(24600,&start,&goal);
    race.Update(24700,&goal,&goal);
    assert(race.duel.guestWins==1 && !race.duel.Complete());
    race.Reverse();
    race.Begin(24800,goal,goal);
    race.Update(29900,&goal,&start);
    pump(30000,start,start);
    assert(mirror.duel.Complete() && mirror.duel.guestWins==2 && mirror.duel.hostWins==1);
    race.Reverse();
    assert(race.Finished() && !race.Ready(goal,goal));
    assert(!guest.Exchange(31600,nullptr,mirror) && !mirror.duel.enabled);
    pump(31700,start,start);
    assert(mirror.duel.Complete());
    race.duel={true};
    race.Reverse();
    pump(32000,start,start);
    assert(mirror.state.goal==goal && mirror.duel.enabled && !mirror.duel.hostWins && !mirror.duel.guestWins);
    race.duel={};
    pump(32400,start,start);
    assert(!mirror.duel.enabled && guest.Direction(32700));
    puts("OK: duel scoring, reverse, cancelled start, tie, winner, reconnect and reset");
    const Point gateOne{100,0,0},gateTwo{200,0,0};
    race={}; race.Mark(goal);
    assert(race.Append(gateOne) && !race.Append(gateOne) && race.Append(gateTwo));
    host.localPilot.speed=201;
    snprintf(host.localPilot.name,16,"Pilot");
    pump(33000,start,start);
    assert(guest.Rival(33300) && guest.Rival(33300)->speed==201 && mirror.Target(false)==gateOne);
    race.Begin(33300,start,start);
    pump(38400,goal,gateOne);
    assert(race.state.hostTime==-1 && race.hostPassed==0 && mirror.Target(false)==gateTwo);
    pump(38700,gateOne,gateTwo);
    assert(race.hostPassed==1 && mirror.Target(false)==goal);
    pump(39000,gateTwo,goal);
    pump(39300,goal,goal);
    assert(mirror.Finished() && mirror.start==race.start && mirror.state.guestTime<mirror.state.hostTime);
    nfsmod::arcade::Journal history;
    assert(history.Finish(mirror,false,"Pilot",20261214) && !history.Finish(mirror,false,"Pilot",20261214));
    assert(history.races[0].mine<history.races[0].rival);
    race.duel.enabled=true; race.Reverse();
    assert(race.gates[0]==gateTwo && race.gates[1]==gateOne && race.state.goal==start);
    puts("OK: LAN 2.0 pilot, ordered checkpoints, independent progress, results and reversal");
    host.Close();
    guest.Close();
    assert(!host.Active() && !guest.Active());
    puts("OK: UDP loopback, validation, start, finish order, timeout and disconnect");
}
