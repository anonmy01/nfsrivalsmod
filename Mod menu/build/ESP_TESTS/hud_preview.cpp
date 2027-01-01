#define NFSMOD_QUIET_INPUT
#define NFSMOD_TELEMETRY
#define NFSMOD_FPS_HUD
#define NFSMOD_HARDWARE_HUD
#define NFSMOD_ESP_TEST
#define NFSMOD_ESP_LIVE
#define NFSMOD_LAN
#pragma comment(lib,"winhttp.lib")
#include "../../overlay.cpp"
#include "../../ui/panels_esp_live.cpp"
#include "../../ui/panels_telemetry.cpp"
#include <d3d11.h>
#include <backends/imgui_impl_dx11.h>
#include <cassert>
static void TestRadar() {
    using namespace nfsmod;
    using namespace nfsmod::ui;
    esp::Snapshot world;
    esp::Entity player;
    player.observedAt=400;
    player.forwardValid=true;
    radar::Compass compass;
    radar::Contact contact;
    for (const radar::World& heading:std::array<radar::World,5>{{{1,0,0},{0,0,1},{-1,0,0},{0,0,-1},{.6f,0,.8f}}}) {
        player.forward=heading;
        const auto frame=compass.Resolve(world,player,1,false);
        assert(radar::Project(frame,{},heading,500,true,true,contact));
        assert(contact.bearing.ahead>.999f && std::abs(contact.bearing.right)<.001f);
        assert(radar::Project(frame,{},{heading[2],0,-heading[0]},500,true,true,contact));
        assert(contact.bearing.right>.999f);
    }
    player.forwardValid=false;
    player.observedAt=500;
    assert(compass.Resolve(world,player,1,false).mode==1);
    player.observedAt=700;
    assert(compass.Resolve(world,player,1,false).mode==0);
    player.forwardValid=true;
    player.forward={1,0,0};
    world.cameraHeadingValid=world.cameraValid=true;
    world.cameraForward={0,0,1};
    world.viewProjection[0]=-1;
    const auto camera=compass.Resolve(world,player,2,false);
    assert(camera.mode==2 && camera.Rotate({1,0}).right==-1);
    assert(compass.Resolve(world,player,2,true).Rotate({1,0}).right==1);
    world.cameraValid=false;
    player.observedAt+=300;
    assert(compass.Resolve(world,player,2,false).mode==1);
    assert(radar::Project({},{},{0,3,125},500,true,true,contact) && contact.radius==.5f);
    assert(radar::Project({},{},{0,3,125},500,false,true,contact) && contact.radius==.25f);
    assert(!radar::Project({},{},{0,0,501},500,false,false,contact));
    assert(radar::Project({},{},{0,0,-501},500,true,true,contact) && contact.outside && contact.bearing.ahead==-1);
    assert(!radar::Project({},{},{0,0,NAN},500,false,true,contact));
    radar::Motion motion;
    player.forward={0,0,1};
    player.speedKmhValid=true;
    assert(motion.Update(world,player,{{0,1},1,1},500,true,true,400));
    assert(motion.range==250);
    player.speedKmh=360;
    assert(!motion.Update(world,player,{{1,0},1,1},500,true,true,450));
    assert(motion.range>250 && motion.range<1000 && motion.view.up.right>0 && motion.view.up.ahead>0);
    assert(motion.Update(world,player,{{1,0},1,1},500,true,true,800) && motion.range==1000);
    motion.Update(world,player,{{0,1},1,1},500,false,false,810);
    assert(motion.range==500 && motion.view.up.ahead==1);
    radar::Trail trail;
    for (int step=0;step<3;++step) {
        const float distance=42.f-2*step;
        trail.Observe(7,{0,0,-distance},distance,800+step*100);
    }
    assert(trail.Closing(player,1050) && !trail.Closing(player,1200));
    player.forward={1,0,0};
    assert(!trail.Closing(player,1050));
    player.forward={0,0,1};
    trail.Observe(7,{0,0,-41},41,1100);
    assert(!trail.Closing(player,1100));
    trail.Observe(8,{0,0,-37},37,1200);
    assert(trail.count==1);
    trail.Observe(8,{0,0,-100},100,1300);
    assert(trail.count==1);
    assert(updates::Version("; RivalsMod 16.41\r\n")>updates::Installed());
    assert(updates::Version("; RivalsMod 16.40\n")==updates::Installed());
    assert(updates::Version("; RivalsMod 13.2X\n")<0 && updates::Version("404")<0);
    puts("PASS adaptive zoom, smooth turning, approach, receding, stale, identity, teleport, versions");
    club::LanProfiles p;
    assert(p.Valid());
    p.Remember("192.168.2.3"); p.Remember("10.0.0.5"); p.Remember("192.168.2.3"); p.Remember("8.8.8.8");
    assert(!strcmp(p.recent[0],"192.168.2.3") && !strcmp(p.recent[1],"10.0.0.5") && !p.recent[2][0]);
    lan::Grid session;
    session.pilots[0].car.id=1; session.pilots[0].rank=1; session.phase=lan::Results;
    p.Record(session,0,20261230); p.Record(session,0,20261231);
    assert(p.Valid() && p.history[1].date==20261230 && p.history[0].rank==1);
    p.selected=3; assert(!p.Valid());
    hud::prefs.reducedMotion=true;
    auto quiet=hud::Encode();
    hud::prefs.reducedMotion=false;
    assert(hud::Decode(quiet) && hud::Ease(0,1,.01f)==1);
    hud::prefs.reducedMotion=false;
    assert(hud::Ease(0,1,.01f)>0 && hud::Ease(0,1,.01f)<1);
    puts("PASS 16.40 motion and preference storage");
    auto old=hud::Encode();
    old[0]=1; old[5]=0;
    assert(hud::Decode(old) && !hud::prefs.orientation && hud::prefs.edge && hud::prefs.radarPolice);
    old[5]=1;
    assert(hud::Decode(old) && hud::prefs.orientation==1);
    hud::prefs={};
    puts("PASS radar axes, camera, fallback, mirror, range, invalid input, old preferences");
}
using namespace nfsmod;
using namespace nfsmod::ui;
int main(int argc,char** argv) {
    if (argc==2 && std::string(argv[1])=="--check-update") {
        updates::Start();
        for (int attempt=0;attempt<200 && updates::result.load()==-2;++attempt) Sleep(100);
        printf("GitHub version = %d, installed = %d\n",updates::result.load(),updates::Installed());
        return updates::result.load()==updates::Installed()?0:1;
    }
    ID3D11Device* device=nullptr;
    ID3D11DeviceContext* context=nullptr;
    if (FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context))) return 1;
    ImGui::CreateContext();
    hud::LoadFonts();
    ImGui::GetIO().IniFilename=nullptr;
    ImGui_ImplDX11_Init(device,context);
    TestRadar();
    const esp::Matrix banked{.8f,.6f,0,0,-.6f,.8f,0,0,0,0,1,0,0,0,0,1};
    assert(esp::VehicleRoll(banked,{0,0,1})==.6f && esp::VehicleRoll(banked,{0,1,0})==0);
    esp::Snapshot sample;
    display=&sample;
    gameFocused=true;
    sample.selectionValidated=true;
    sample.entities.resize(9);
    sample.entities[0].selected=true;
    auto& player=sample.entities[0];
    player.forwardValid=player.speedKmhValid=player.healthCandidateValid=true;
    player.forward={.8f,0,.6f};
    player.speedKmh=238; player.healthCandidate=84; player.healthMaximumCandidate=100;
    const char* names[]={"","Car_GT-R","Car_911_Turbo","Car_Aventador","Car_McLaren_P1","Car_Ferrari_458_Italia","Car_Viper","Car_F12","Car_Traffic"};
    const float distances[]={0,38,76,127,285,430,650,810,1};
    const float angles[]={0,-.6f,.5f,1.6f,-2.f,2.7f,-1.25f,.2f,0};
    for(int index=1;index<=8;++index) {
        auto& car=sample.entities[index];
        car.slot=index;
        car.model=names[index];
        car.role=index==8?esp::VehicleRole::Traffic:index%3==1?esp::VehicleRole::Police:esp::VehicleRole::Racer;
        const float angle=angles[index]+std::atan2(.8f,.6f);
        car.position={distances[index]*std::sin(angle),0,distances[index]*std::cos(angle)};
        car.forwardValid=true;
        car.forward={std::sin(angle*.6f),0,std::cos(angle*.6f)};
        car.speedKmhValid=index!=5;
        car.speedKmh=193+index*12;
        car.healthCandidateValid=index!=5;
        car.healthCandidate=std::max(0.f,110.f-22.f*index);
        car.healthMaximumCandidate=100.f;
    }
    assert(HudRows(sample).empty());
    for(int pass=0;pass<14;++pass) {
        if (pass==13) {
            auto road=[](lan::Point start,lan::Point end) {
                const int steps=int(lan::Distance(start,end)/16)+1;
                auto last=start;
                for (int step=1;step<=steps;++step) {
                    lan::Point next{};
                    for (int axis=0;axis<3;++axis) next[axis]=start[axis]+(end[axis]-start[axis])*step/steps;
                    club::atlas.Trace(last,next); last=next;
                }
            };
            for (float height:{-400.f,0.f,400.f}) {
                road({-900,0,height},{400,0,height});
                road({400,0,height},{760,0,height+216});
            }
            road({-560,0,-400},{-560,0,400}); road({0,0,0},{400,0,400});
            road({400,0,-400},{400,0,400}); road({-160,0,-400},{-160,0,400});
            club::atlas.places={{{-560,0,400},1,"Serra Azul"},{{400,0,-400},2,"Oficina Sul"},{{-160,0,-400},3,"Ponte"}};
            club::run.live=true; club::run.previous={}; club::Navigate({760,0,616});
            assert(!club::path.empty());
        }
        if (pass==11) {
            g_page=Page::Arcade;
            club::loaded=true;
            club::run.Sample(player,false,20261214);
        }
        if (pass==12) {
            g_page=Page::Lan;
            assert(!club::room.Open(true,1,0));
            auto& lobby=club::room.grid;
            lobby.pilots[0].car.id=1;
            lobby.pilots[1].car.id=2;
            strcpy_s(lobby.pilots[0].car.name,"Lucas");
            strcpy_s(lobby.pilots[1].car.name,"Rafa");
            lobby.pilots[1].car.live=1;
            club::room.quality[1].ping=12;
            club::room.quality[1].answered=GetTickCount64();
        }
        const auto drawDuel=[&]() {
            lan::Grid grid;
            grid.mode=lan::Match;
            auto& rival=grid.pilots[1];
            strcpy_s(rival.car.name,"Eduardo"); strcpy_s(rival.car.model,"One:1");
            grid.pilots[0].wins=1; rival.wins=1;
            if (pass==10) {
                grid.phase=lan::Results; rival.wins=2;
                grid.pilots[0].finish=52690; rival.finish=51630;
            }
            club::DriverCard(grid,0,1,14);
        };
        if (pass==8) {
            g_page=Page::Vehicle;
            sample.managerIdentity=1;
            player.identity=2;
            player.model="GT-R (simulação)";
            const auto end=GetTickCount64();
            for (int step=0;step<=120;++step) {
                sample.at=player.observedAt=end-(120-step)*100;
                player.speedKmh=step<5?0.f:step<=105?(step-5)*2.2f:220.f-(step-105)*3.f;
                VehicleSession().Update(sample,sample.at);
            }
            assert(VehicleSession().bestZeroToTwoHundredValid);
            latest=std::make_shared<esp::Snapshot>(sample);
        }
        const int width=pass==0?1920:pass==1?1280:pass==2?800:pass==5?800:1280;
        ImGui::GetIO().DisplaySize=ImVec2(float(width),float(width)*9/16);
        if (pass==6) {
            hud::editing=false;
            hud::prefs.panels[hud::Radar].scale=1.65f;
            hud::prefs.orientation=0;
        } else if (pass>=3 && pass!=7) {
            hud::editing=pass==4;
            for(int frame=0;frame<3;++frame) {
                ImGui_ImplDX11_NewFrame();
                ImGui::NewFrame();
                if (pass==13) club::Map(nullptr);
                else if (pass==9 || pass==10) drawDuel();
                else overlay::DrawOverlayWindow();
                ImGui::Render();
            }
        }
        ImGui_ImplDX11_NewFrame();
        ImGui::NewFrame();
        if (pass==13) {
            club::Map(nullptr);
        } else if (pass==9 || pass==10) {
            drawDuel();
        } else if (pass==7) {
            esp::Matrix view{};
            const lan::Point parked{4,0,90};
            ghost::Motion received;
            received.Place({4,0,89},{0,0,1});
            received.Place(parked,{0,0,1});
            const bool unchanged=received.position==parked;
            esp::ScreenPoint pixel{};
            esp::Snapshot scene;
            esp::Entity local;
            local.position={0,0,68}; local.forward={0,0,1}; local.forwardValid=true;
            assert(ghost::Resolve(scene,local,{},false,16.f/9,view)==ghost::View::None);
            scene.cameraFov=.96f;
            scene.cameraPose={1,0,0,0,0,1,0,0,0,0,1,0,0,2,74,1};
            assert(ghost::Resolve(scene,local,{},false,16.f/9,view)==ghost::View::Pose);
            const bool followsHood=esp::WorldToScreen(view,parked,0,0,1920,1080,pixel);
            if (radar::Compass{}.Resolve(scene,local,2,false).up.ahead>-.99f) {
                puts("FAIL: rotating camera ignored on radar"); return 45;
            }
            printf("LAN received %.2f rendered %.2f, facing road while camera looks back: visible=%d\n",parked[2],received.position[2],followsHood);
            if (!unchanged || followsHood) return 44;
            float rightmost=960;
            for (float travel:{0.f,21.f,68.f}) {
                scene.cameraPose={-1,0,0,0,0,1,0,0,0,0,-1,0,0,2,travel-6,1};
                local.position[2]=travel;
                assert(ghost::Resolve(scene,local,{},false,16.f/9,view)==ghost::View::Pose);
                assert(esp::WorldToScreen(view,received.position,0,0,1920,1080,pixel));
                assert(pixel.x<rightmost && received.position==parked);
                rightmost=pixel.x;
            }
            local.position[2]=115;
            assert(ghost::Resolve(scene,local,{},false,16.f/9,view)==ghost::View::None);
            scene.cameraPose[14]=109;
            assert(ghost::Resolve(scene,local,{},false,16.f/9,view)==ghost::View::Pose);
            assert(!esp::WorldToScreen(view,parked,0,0,1920,1080,pixel));
            scene.cameraPose={1,0,0,0,0,1,0,0,0,0,1,0,0,2,121,1};
            assert(ghost::Resolve(scene,local,{},false,16.f/9,view)==ghost::View::Pose);
            assert(esp::WorldToScreen(view,parked,0,0,1920,1080,pixel) && received.position==parked);
            scene.cameraPose[0]=0;
            assert(ghost::Resolve(scene,local,{},false,16.f/9,view)==ghost::View::None);
            assert(!ghost::Chase({},{},{},false,16.f/9,view));
            assert(ghost::Chase({},{0,0,1},{},false,16.f/9,view));
            ghost::Motion other;
            const lan::Point direction{.6f,0,.8f};
            other.Update({0,0,-15},&direction,100);
            assert(!ghost::Draw(other,view,15,true,true));
            other.Update({0,0,6},&direction,150);
            assert(other.position[2]==6);
            assert(!ghost::Draw(other,view,301,false,true));
            assert(!ghost::Draw(other,view,0,false,true));
            other.roll=.085f; other.wheel=1.18f;
            other.drifting=true; other.braking=true;
            assert(ghost::Draw(other,view,6,false,true,"Eduardo",false,true,false,"Corredor"));
            ghost::Motion front;
            front.Place({-6,0,6},{.72f,0,-.694f});
            assert(ghost::Draw(front,view,8.49f,false,true,"Frente",false,true,true,"Policia"));
            ghost::Motion jump;
            jump.Place({6,1.1f,6},{.8944f,.18f,-.4472f});
            jump.airborne=true; jump.roll=-.24f; jump.wheel=.42f;
            assert(ghost::Draw(jump,view,8.56f,false,true,"Voo"));
            ghost::Motion replayCar;
            replayCar.Update({-9,0,24},&direction,166);
            assert(ghost::Draw(replayCar,view,25.63f,false,true,"VOLTA",true));
            assert(ImGui::GetBackgroundDrawList()->VtxBuffer.Size>200);
            const lan::Point next{.25f,.5f,8};
            other.Update(next,&direction,166);
            assert(other.position==next);
            assert(!replayCar.airborne && !replayCar.drifting && !replayCar.braking && replayCar.roll==0 && replayCar.wheel==0);
            puts("PASS ghost view, rear rejection, clipping, geometry, exact XYZ, replay defaults");
        } else if (pass>=3 && pass!=6) {
            overlay::DrawOverlayWindow();
            if (pass==8) ImGui::GetForegroundDrawList()->AddText({16,12},IM_COL32_WHITE,"SIMULAÇÃO");
        } else {
        float previous=0;
        for (int index=0;index<hud::Count;++index) {
            const auto box=hud::Bounds(hud::Panel(index));
            if (index<=hud::Position && box.pos.y<previous+3) return 21;
            previous=box.pos.y+box.size.y;
            if (box.pos.x<0 || box.pos.x+box.size.x>width || previous>width*9/16) return 22;
        }
        sample.at=sample.entities[0].observedAt=GetTickCount64();
        assert(HudRows(sample).size()==7);
        auto* draw=ImGui::GetBackgroundDrawList();
        DrawVehicleList(false);
        gameFocused=false;
        DrawVehicleList(true);
        gameFocused=true;
        listVisible=false;
        DrawVehicleList(true);
        listVisible=true;
        sample.selectionValidated=false;
        DrawVehicleList(true);
        sample.selectionValidated=true;
        assert(draw->VtxBuffer.empty());
        DrawVehicleList(true);
        assert(!draw->VtxBuffer.empty());
        float minLeft=float(width),maxBottom=0.f;
        for(const auto& vertex:draw->VtxBuffer) {
            minLeft=std::min(minLeft,vertex.pos.x);
            maxBottom=std::max(maxBottom,vertex.pos.y);
            assert(vertex.pos.x<width && vertex.pos.y>=0);
        }
        printf("%d: left %.1f bottom %.1f\n",width,minLeft,maxBottom);
        if (pass==6) {
            hud::prefs.orientation=1;
            player.forward={0,0,1};
            player.speedKmh=120;
            const auto stamp=GetTickCount64();
            const auto cars=sample.entities;
            for (int step=6;step>=0;--step) {
                sample.at=player.observedAt=GetTickCount64();
                for (int index=1;index<=7;++index) {
                    auto& car=sample.entities[index];
                    car.observedAt=stamp-step*90;
                    car.position=cars[index].position;
                    car.position[0]-=step*9.f;
                    car.position[2]-=step*6.f;
                    if (index==4) car.position={-15.f,0,-42.f-step*6.f};
                }
                if (step) {
                    auto* layer=ImGui::GetForegroundDrawList();
                    const auto start=layer->VtxBuffer.Size;
                    DrawRadarAndSelected(true,stamp-step*90);
                    for (int vertex=start;vertex<layer->VtxBuffer.Size;++vertex) layer->VtxBuffer[vertex].col=0;
                }
            }
        }
        DrawRadarAndSelected(true);
        overlay::DrawFps();
        }
        ImGui::Render();
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=width; desc.Height=width*9/16; desc.ArraySize=desc.MipLevels=desc.SampleDesc.Count=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BindFlags=D3D11_BIND_RENDER_TARGET;
        ID3D11Texture2D *target=nullptr,*staging=nullptr;
        ID3D11RenderTargetView* view=nullptr;
        if(FAILED(device->CreateTexture2D(&desc,nullptr,&target)) || FAILED(device->CreateRenderTargetView(target,nullptr,&view))) return 2;
        context->OMSetRenderTargets(1,&view,nullptr);
        const float sky[]={.28f,.36f,.46f,1.f};
        context->ClearRenderTargetView(view,sky);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        desc.Usage=D3D11_USAGE_STAGING; desc.BindFlags=0; desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        if(FAILED(device->CreateTexture2D(&desc,nullptr,&staging))) return 3;
        context->CopyResource(staging,target);
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if(FAILED(context->Map(staging,0,D3D11_MAP_READ,0,&mapped))) return 4;
        FILE* output=nullptr;
        fopen_s(&output,(std::to_string(width)+(pass==13?"-map.rgba":pass==12?"-lan.rgba":pass==11?"-arcade.rgba":pass==10?"-duel-result.rgba":pass==9?"-duel.rgba":pass==8?"-session-menu.rgba":pass==7?"-ghost.rgba":pass==6?"-fixed.rgba":pass==4?"-editor.rgba":pass>=3?"-menu.rgba":"-full.rgba")).c_str(),"wb");
        for(unsigned row=0;row<desc.Height;++row) fwrite(static_cast<char*>(mapped.pData)+mapped.RowPitch*row,4,width,output);
        fclose(output);
        context->Unmap(staging,0);
        staging->Release(); view->Release(); target->Release();
        if (pass==12) club::room.Close();
    }
    ImGui::GetIO().DisplaySize={1920,1080};
    // Exercise the dock with actual ImGui clicks, independent of network traffic.
    hud::editing=false;
    hud::floatingMenu=false;
    auto clickMenu=[](float x,float y) {
        auto& io=ImGui::GetIO();
        for (int frame=0;frame<5;++frame) {
            io.AddMousePosEvent(x,y);
            io.AddMouseButtonEvent(0,frame==2);
            ImGui_ImplDX11_NewFrame();
            ImGui::NewFrame();
            overlay::DrawOverlayWindow();
            ImGui::Render();
        }
    };
    const float scale=1920.f*.35f/803.f;
    const float left=1920.f*.018f,top=1080.f*.15f;
    auto nav=[&](int index,Page expected) {
        clickMenu(left+95*scale,top+(183+index*78)*scale);
        assert(g_page==expected);
    };
    nav(0,Page::Home); nav(2,Page::Radar); nav(3,Page::Map);
    nav(4,Page::Vehicle); nav(5,Page::Appearance); nav(1,Page::Lan);
    assert(!club::room.Open(true,123,0));
    club::room.grid.pilots[0].car.id=123;
    const bool beforeShare=club::shareRoads;
    clickMenu(left+700*scale,top+646*scale);
    assert(club::shareRoads!=beforeShare);
    clickMenu(left+490*scale,top+775*scale);
    assert(club::room.self.ready);
    club::shareRoads=beforeShare;
    club::room.Close();
    puts("PASS dock navigation, sharing switch and ready button");
    auto move=[](float horizontal,float vertical,bool pressed) {
        auto& io=ImGui::GetIO();
        io.AddMousePosEvent(horizontal,vertical);
        io.AddMouseButtonEvent(0,pressed);
        ImGui_ImplDX11_NewFrame();
        ImGui::NewFrame();
        hud::editing=true;
        overlay::DrawOverlayWindow();
        ImGui::Render();
    };
    move(60,25,false); move(60,25,true); move(250,140,true); move(250,140,false);
    auto box=hud::Bounds(hud::Fps);
    if (std::abs(box.pos.x-202)>2 || std::abs(box.pos.y-127)>2) return 11;
    const auto right=box.pos.x+box.size.x-4,bottom=box.pos.y+box.size.y-4;
    move(right,bottom,true); move(right+90,bottom+10,true); move(right+90,bottom+10,false);
    if (hud::Bounds(hud::Fps).scale<1.2f) return 12;
    wchar_t directory[MAX_PATH]{};
    GetCurrentDirectoryW(MAX_PATH,directory);
    SetEnvironmentVariableW(L"LOCALAPPDATA",directory);
    hud::Store test;
    test.Load();
    hud::prefs.rows=hud::prefs.rows==9?6:9;
    hud::prefs.opacity=32; hud::prefs.police={.5f,.1f,.6f,1};
    hud::prefs.orientation=2; hud::prefs.radarOthers=false; hud::prefs.mirror=true;
    hud::prefs.shortcuts={2,4,9,12};
    hud::prefs.notices=false;
    const auto expected=hud::Encode();
    test.Update(true);
    hud::prefs={};
    test.Load();
    if (test.failed || expected!=hud::Encode()) return 13;
    assert(!test.Profile(0,true) && !test.Profile(4,false));
    assert(test.Profile(1,true));
    hud::prefs.rear=false; hud::prefs.zoom=false; hud::prefs.smooth=false; hud::prefs.trails=false;
    assert(test.Profile(2,true));
    assert(test.Profile(1,false) && expected==hud::Encode());
    assert(test.Profile(2,false) && !hud::prefs.rear && !hud::prefs.zoom && !hud::prefs.smooth && !hud::prefs.trails);
    puts("PASS independent interface profiles and radar settings");
    puts("PASS drag, resize, settings round trip");
    hud::store.path=test.path+L".sandbox";
    club::LanProfiles savedLan,readLan;
    strcpy_s(savedLan.aliases[1],"LAN teste"); savedLan.selected=1;
    const auto lanFile=hud::store.path+L".lan-test";
    assert(hud::Store::WriteBytes(lanFile,&savedLan,sizeof(savedLan)));
    assert(hud::Store::WriteBytes(lanFile,"x",1));
    assert(hud::Store::Restore(lanFile,readLan) && readLan.selected==1 && !strcmp(readLan.aliases[1],"LAN teste"));
    puts("PASS LAN alias, recent IPs, results, damaged profile recovery");
    const auto mapFile=hud::store.path+L".mapa";
    const auto count=club::atlas.edges.size();
    club::Flush(10,true);
    assert(!club::mapFailed && !club::atlas.dirty);
    auto damaged=club::atlas.Encode(); damaged.back()^=1;
    assert(hud::Store::WriteBytes(mapFile,damaged.data(),damaged.size()));
    club::atlas={}; club::loaded=false; club::Load();
    assert(!club::mapDamaged && club::atlas.edges.size()==count && club::atlas.places.size()==3);
    assert(club::atlas.places[1].type==2 && !strcmp(club::atlas.places[1].name,"Oficina Sul"));
    assert(club::atlas.Route({},{760,0,616})==club::path);
    lan::Course planned;
    assert(planned.Add({400,0,400}) && planned.Add({760,0,616}));
    club::FollowCourse(planned);
    assert(club::destination==planned.gates[0] && !club::path.empty());
    club::run.previous=planned.gates[0]; club::AdvanceRoute(true,100);
    assert(club::destination==planned.gates[1] && !club::path.empty());
    club::run.previous=planned.gates[1]; club::AdvanceRoute(true,200);
    assert(!club::marked && club::path.empty());
    puts("PASS multi-stop route, advance and arrival");
    puts("PASS map persistence, named places, checksum, backup and restored route");
    lan::Grid result;
    result.phase=lan::Results;
    auto& first=result.pilots[0]; auto& second=result.pilots[1];
    first.car.id=1; second.car.id=2; first.rank=1; second.rank=2;
    first.score=10; second.score=6;
    lan::League history;
    assert(!history.Record(result,true));
    strcpy_s(second.car.name,"Eduardo");
    assert(history.Record(result,true) && history.victories[0][1]==1);
    const auto leagueFile=hud::store.path+L".liga-teste";
    assert(hud::Store::WriteBytes(leagueFile,&history,sizeof(history)));
    history={};
    assert(hud::Store::Restore(leagueFile,history));
    result.Reset(); std::swap(first,second); first.score=second.score=0;
    history.Restore(result);
    assert(first.score==6 && second.score==10);
    history.NextSeason(); history.Restore(result);
    assert(!first.score && !second.score && history.victories[0][1]==1);
    puts("PASS LAN championship reload, swapped seats, duplicates and lifetime rivalries");
    club::run.book.sessions[0].points=725;
    club::run.dirty=true;
    club::Flush(10,true);
    const arcade::Pose poses[]={{0,{},{1,0,0}},{1000,{12,0,0},{1,0,0}}};
    assert(hud::Store::WriteBytes(hud::store.path+L".volta",poses,sizeof(poses)));
    arcade::Career oldCareer;
    oldCareer.version=1; oldCareer.xp=2345;
    assert(hud::Store::WriteBytes(hud::store.path+L".carreira",&oldCareer,sizeof(oldCareer)-sizeof(oldCareer.records)));
    club::loaded=false;
    club::run.book={};
    club::Load();
    assert(club::season.data.version==2 && club::season.data.xp==2345);
    puts("PASS career v1 migration preserving XP");
    assert(!club::failed && club::run.book.sessions[0].points==725 && club::replay.saved.size()==2);
    puts("PASS arcade journal and saved ghost reload");
    assert(club::WriteLap(3) && club::WriteLap(-1));
    club::replay.saved.clear();
    assert(club::ReadLap(3) && club::ReadLap(-1) && club::replay.saved.size()==2);
    club::season.data.xp=1910; club::season.dirty=true;
    club::Flush(100,true);
    const auto file=hud::store.path+L".carreira";
    const unsigned invalid=0;
    assert(hud::Store::WriteBytes(file,&invalid,sizeof(invalid)));
    arcade::Career recovered;
    assert(hud::Store::Restore(file,recovered) && recovered.xp==1910 && hud::Store::recovered);
    puts("PASS library, exchange file and recovery of damaged career");
    ImGui_ImplDX11_Shutdown();
    ImGui::DestroyContext();
    context->Release(); device->Release();
}
