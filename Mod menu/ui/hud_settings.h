#pragma once
#include <windows.h>
#include <imgui.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <chrono>

namespace nfsmod::ui::hud {
struct Metric {
    double total=0,maximum=0;
    unsigned samples=0;
    void Add(double value) { total+=value; maximum=std::max(maximum,value); ++samples; }
    double Mean() const { return samples?total/samples:0; }
};
enum Task { Sensors, Arcade, Network, List, Compass, Map, Drawing, Visible, Hidden, Tasks };
inline std::array<Metric,Tasks> metrics{};
template<class Work> inline void Measure(Task id,Work work) {
    using Clock=std::chrono::steady_clock;
    const auto begin=Clock::now();
    work();
    metrics[id].Add(std::chrono::duration<double,std::milli>(Clock::now()-begin).count());
}
enum Panel { Fps, Cpu, Gpu, Memory, Position, Vehicles, Radar, Sprint, Count };
inline constexpr const char* names[]={"FPS", "CPU", "GPU", "Memória", "Posição", "Veículos próximos", "Radar", "Corrida LAN"};
struct Placement { float horizontal,vertical,scale; };
struct Preferences {
    std::array<Placement,Count> panels{{{0,0,1},{0,-1,1},{0,-1,1},{0,-1,1},{0,-1,1},{1,0,1},{1,1,1},{.5f,0,1}}};
    bool performance=true,list=true,radar=true,health=true;
    int orientation=1;
    bool radarPolice=true,radarRacers=true,radarOthers=true,edge=true,expandNear=true,mirror=false;
    bool zoom=true,trails=true,rear=true,smooth=true,updates=false;
    int rows=5,opacity=76,menuOpacity=97;
    std::array<int,4> shortcuts{1,6,7,8};
    bool notices=true,reducedMotion=false;
    float range=500;
    ImVec4 accent{.26f,.89f,.78f,1},police{.4f,.70f,1,1},racer{1,.82f,.35f,1};
    float menuWidth=874,menuHeight=594,menuX=.5f,menuY=.5f;
};
inline Preferences prefs;
inline bool editing=false, resetMenu=false;
inline ImFont *regular=nullptr,*bold=nullptr,*wordmark=nullptr;
inline bool floatingMenu=false,closeMenu=false;
inline float menuScale=1.f,menuZoom=1.f;
inline ImU32 Accent(float factor=1.f) {
    auto c=prefs.accent;
    c.x*=factor; c.y*=factor; c.z*=factor;
    return ImGui::ColorConvertFloat4ToU32(c);
}
inline float Ease(float current,float target,float dt) {
    if (prefs.reducedMotion) return target;
    return current+(target-current)*(1.f-std::exp(-16.f*std::clamp(dt,0.f,.3f)));
}
inline constexpr ImU32 rule=IM_COL32(157,185,204,123);
inline void LoadFonts() {
    auto* fonts=ImGui::GetIO().Fonts;
    fonts->AddFontDefault();
    char directory[MAX_PATH]{};
    const UINT length=GetWindowsDirectoryA(directory,MAX_PATH);
    if (!length || length>=MAX_PATH) return;
    auto load=[&](const char* name) -> ImFont* {
        std::string path=std::string(directory)+"\\Fonts\\"+name;
        if (GetFileAttributesA(path.c_str())==INVALID_FILE_ATTRIBUTES) return nullptr;
        return fonts->AddFontFromFileTTF(path.c_str(),16);
    };
    regular=load("segoeui.ttf");
    bold=load("seguisb.ttf");
    wordmark=load("arialbi.ttf");
}
inline ImU32 Tint(const ImVec4& color,float alpha=1) {
    return ImGui::ColorConvertFloat4ToU32({color.x,color.y,color.z,alpha});
}
inline ImU32 Background() { return IM_COL32(7,13,22,prefs.opacity*255/100); }
struct Box { ImVec2 pos,size; float scale; };
inline ImVec2 Room(ImVec2 size) {
    const auto screen=ImGui::GetMainViewport()->WorkSize;
    return {std::max(0.f,screen.x-size.x-24),std::max(0.f,screen.y-size.y-24)};
}
inline ImVec2 Origin() {
    auto pos=ImGui::GetMainViewport()->WorkPos;
    return {pos.x+12,pos.y+12};
}
inline Box Bounds(Panel id,int rows=0) {
    const auto screen=ImGui::GetMainViewport()->WorkSize;
    const auto& panel=prefs.panels[id];
    float width=378,height=85;
    if (id==Fps) {width=334; height=36;}
    if (id==Gpu || id==Position) height=111;
    if (id==Vehicles) {width=20+(prefs.health?25.f:21.5f)*16; height=6+24.f*(1+(rows?rows:prefs.rows));}
    if (id==Radar) {width=220; height=302;}
    if (id==Sprint) {width=310; height=132;}
    const float fit=std::min({1.f,screen.y/920.f,screen.x/1160.f});
    const float base=std::max(.75f,fit);
    const float scale=std::max(.01f,std::min({panel.scale*base,(screen.x-24)/width,(screen.y-24)/height}));
    const ImVec2 size(width*scale,height*scale),space=Room(size),origin=Origin();
    const float stack[]={0,46,141,262,357};
    const float top=panel.vertical<0 && id<=Position?std::min(space.y,stack[id]*base):space.y*panel.vertical;
    return {{origin.x+space.x*panel.horizontal,origin.y+top},size,scale};
}
using Record=std::array<int,16+3*Count>;
inline Record Encode() {
    auto fixed=[](float value){return int(std::round(value*10000));};
    const int radarOptions=prefs.orientation | (prefs.radarPolice<<2) | (prefs.radarRacers<<3) |
        (prefs.radarOthers<<4) | (prefs.edge<<5) | (prefs.expandNear<<6) | (prefs.mirror<<7) |
        (prefs.zoom<<8) | (prefs.trails<<9) | (prefs.rear<<10) | (prefs.smooth<<11) | (prefs.updates<<12);
    int options=radarOptions | (prefs.notices<<29) | (prefs.reducedMotion<<30);
    for (int slot=0;slot<4;++slot) options|=prefs.shortcuts[slot]<<(13+4*slot);
    Record record{4,prefs.performance,prefs.list,prefs.radar,prefs.health,options,prefs.rows,prefs.opacity,prefs.menuOpacity,
        int(prefs.range),int(Tint(prefs.accent)),int(Tint(prefs.police)),int(Tint(prefs.racer)),
        int(prefs.menuWidth)*10000+int(prefs.menuHeight),fixed(prefs.menuX),fixed(prefs.menuY)};
    int index=16;
    for (auto panel:prefs.panels) {
        record[index++]=fixed(panel.horizontal);
        record[index++]=fixed(panel.vertical);
        record[index++]=fixed(panel.scale);
    }
    return record;
}
inline bool Decode(const Record& record) {
    if (record[0]<1 || record[0]>4) return false;
    auto keys=Preferences{}.shortcuts;
    if (record[0]==4) for (int slot=0;slot<4;++slot) {
        const int key=(record[5]>>(13+4*slot))&15;
        if (!key || key>12 || std::find(keys.begin(),keys.begin()+slot,key)!=keys.begin()+slot) return false;
        keys[slot]=key;
    }
    prefs.shortcuts=keys;
    prefs.reducedMotion=record[0]>=4 && (record[5]&(1<<30));
    prefs.notices=record[0]<4 || (record[5]&(1<<29));
    auto fixed=[](int value){return std::clamp(value,0,10000)*.0001f;};
    auto color=[](int value){return ImGui::ColorConvertU32ToFloat4(ImU32(value)|IM_COL32_A_MASK);};
    prefs.performance=record[1]!=0; prefs.list=record[2]!=0; prefs.radar=record[3]!=0;
    prefs.health=record[4]!=0;
    const int options=record[0]==1?(record[5]?0x7d:0x7c):record[5];
    prefs.orientation=std::min(options&3,2);
    prefs.radarPolice=(options&4)!=0; prefs.radarRacers=(options&8)!=0;
    prefs.radarOthers=(options&16)!=0; prefs.edge=(options&32)!=0;
    prefs.expandNear=(options&64)!=0; prefs.mirror=(options&128)!=0;
    prefs.zoom=record[0]<3 || (options&256)!=0;
    prefs.trails=record[0]<3 || (options&512)!=0;
    prefs.rear=record[0]<3 || (options&1024)!=0;
    prefs.smooth=record[0]<3 || (options&2048)!=0;
    prefs.updates=record[0]>=3 && (options&4096)!=0;
    prefs.rows=std::clamp(record[6],1,10);
    prefs.opacity=std::clamp(record[7],10,100); prefs.menuOpacity=std::clamp(record[8],65,100);
    prefs.range=float(std::clamp(record[9],100,3000));
    prefs.accent=color(record[10]); prefs.police=color(record[11]); prefs.racer=color(record[12]);
    prefs.menuWidth=float(std::clamp(record[13]/10000,560,9999));
    prefs.menuHeight=float(std::clamp(record[13]%10000,360,9999));
    prefs.menuX=fixed(record[14]); prefs.menuY=fixed(record[15]);
    int index=16;
    for (auto& panel:prefs.panels) {
        panel.horizontal=fixed(record[index++]);
        panel.vertical=record[index]==-10000 && index<=16+3*Position+1?-1.f:fixed(record[index]);
        ++index;
        panel.scale=std::clamp(record[index++],7000,16500)*.0001f;
    }
    return true;
}
struct Store {
    std::wstring path;
    Record saved{},pending{};
    ULONGLONG deadline=0;
    bool failed=false;
    static inline unsigned recovered=0,restoreFailed=0;
    template<class Reader> static bool Read(const std::wstring& target,Reader read) {
        for (int attempt=0;attempt<2;++attempt) {
            FILE* file=nullptr;
            if (_wfopen_s(&file,(attempt?target+L".bak":target).c_str(),L"rb")) continue;
            const bool ok=read(file) && !ferror(file);
            fclose(file);
            if (ok) {
                if (attempt) {
                    ++recovered;
                    if (!CopyFileW((target+L".bak").c_str(),target.c_str(),FALSE)) ++restoreFailed;
                }
                return true;
            }
        }
        return false;
    }
    template<class Data> static bool Restore(const std::wstring& target,Data& value) {
        return Read(target,[&](FILE* file){
            Data next{};
            if (fread(&next,sizeof(next),1,file)!=1 || fgetc(file)!=EOF || !next.Valid()) return false;
            value=next;
            return true;
        });
    }
    static bool ReadProfile(const std::wstring& target) {
        return Read(target,[](FILE* file){
            Record record{};
            return fread(&record,sizeof(record),1,file)==1 && fgetc(file)==EOF && Decode(record);
        });
    }
    void Load() {
        wchar_t base[MAX_PATH]{};
        const DWORD length=GetEnvironmentVariableW(L"LOCALAPPDATA",base,MAX_PATH);
        if (!length || length>=MAX_PATH) {failed=true; return;}
        path=std::wstring(base)+L"\\RivalsMod";
        if (!CreateDirectoryW(path.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) {failed=true; path.clear(); return;}
        path+=L"\\interface.dat";
        failed=!ReadProfile(path) && GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES;
        saved=pending=Encode();
    }
    static bool WriteBytes(const std::wstring& target,const void* data,size_t length) {
        const auto temp=target+L".tmp";
        FILE* stream=nullptr;
        if (_wfopen_s(&stream,temp.c_str(),L"wb")) return false;
        const bool written=fwrite(data,length,1,stream)==1;
        if (fclose(stream) || !written) return false;
        if (GetFileAttributesW(target.c_str())!=INVALID_FILE_ATTRIBUTES)
            return ReplaceFileW(target.c_str(),temp.c_str(),(target+L".bak").c_str(),0,nullptr,nullptr)!=0;
        return MoveFileExW(temp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING)!=0;
    }
    static bool Write(const std::wstring& target,const Record& current) {
        return WriteBytes(target,&current,sizeof(current));
    }
    bool Profile(int slot,bool save) {
        if (path.empty() || slot<1 || slot>3) return false;
        const auto target=path+L".perfil"+std::to_wstring(slot);
        if (save) return Write(target,Encode());
        const bool updates=prefs.updates;
        if (!ReadProfile(target)) return false;
        prefs.updates=updates;
        resetMenu=true;
        return true;
    }
    void Update(bool flush=false) {
        if (path.empty()) return;
        const auto current=Encode();
        const auto now=GetTickCount64();
        if (pending!=current) {pending=current; deadline=now+450;}
        if (current==saved || (!flush && now<deadline)) return;
        deadline=now+5000;
        failed=!Write(path,current);
        if (failed) return;
        saved=current;
    }
};
inline Store store;
inline void Report() {
    if (!ImGui::CollapsingHeader("Diagnóstico do mod e comparação de FPS")) return;
    ImGui::TextWrapped("Percorra a mesma rota com o menu fechado, primeiro com o HUD visível e depois oculto. A telemetria continua nos dois casos.");
    for (Task task:{Visible,Hidden}) {
        const auto& metric=metrics[task];
        ImGui::Text("%s   %.1f FPS   /   %u quadros",task==Visible?"Com HUD":"Sem HUD",metric.total?1000/metric.Mean():0,metric.samples);
    }
    const char* labels[]={"Leitura de veículos","Carreira e telemetria","LAN e fantasmas","Lista","Radar","Mapa","Desenho do HUD Arcade"};
    for (int index=0;index<Visible;++index) {
        const auto& metric=metrics[index];
        if (metric.samples) ImGui::Text("%s   %.3f ms   /   pico %.2f ms",labels[index],metric.Mean(),metric.maximum);
    }
    ImGui::Text("Recuperações de arquivo   %u",Store::recovered);
    if (store.failed) ImGui::TextWrapped("Falha ao acessar preferências. Verifique espaço e acesso à pasta RivalsMod.");
    if (metrics[Sensors].Mean()>16) ImGui::TextWrapped("Leituras lentas. Confira se o radar está recebendo posições recentes.");
    if (ImGui::Button("Zerar medições")) metrics={};
}
}
