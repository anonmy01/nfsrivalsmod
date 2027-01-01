#pragma once
#include "../core/career.h"
#include "../core/league.h"
#include "hud_settings.h"
#include "lan_ghost.h"

namespace nfsmod::ui::club {
inline arcade::Run run;
inline arcade::Season season;
inline lan::Room room;
inline lan::League league;
inline bool leagueDirty=false;
struct LanProfiles {
    unsigned version=1,selected=0,solid=1,smooth=1;
    char aliases[3][16]{};
    char recent[3][16]{};
    struct Result {
        char winner[16]{};
        unsigned date=0,mode=0,rank=0,participants=0;
    };
    std::array<Result,8> history{};
    bool Valid() const {
        if (version!=1 || selected>=3 || solid>1 || smooth>1) return false;
        for (int i=0;i<3;++i) if (aliases[i][15] || recent[i][15] || (recent[i][0] && !lan::PrivateAddress(recent[i]))) return false;
        for (const auto& r:history) if (r.winner[15] || r.mode>lan::Match || r.rank>lan::Seats || r.participants>lan::Seats) return false;
        return true;
    }
    void Remember(const char* ip) {
        if (!lan::PrivateAddress(ip)) return;
        int n=0;
        while (n<2 && strcmp(recent[n],ip)) ++n;
        for (;n>0;--n) strcpy_s(recent[n],recent[n-1]);
        strcpy_s(recent[0],ip);
    }
    void Record(const lan::Grid& grid,unsigned mine,unsigned date) {
        if (mine>=lan::Seats || grid.phase!=lan::Results) return;
        std::rotate(history.rbegin(),history.rbegin()+1,history.rend());
        auto& r=history[0];
        r={}; r.date=date; r.mode=grid.mode; r.rank=grid.pilots[mine].rank; r.participants=grid.Count();
        for (const auto& row:grid.pilots) if (row.car.id && row.rank==1) {
            if (r.winner[0]) { strcpy_s(r.winner,"Equipe / empate"); break; }
            strcpy_s(r.winner,row.car.name);
        }
    }
};
inline LanProfiles profiles;
inline bool profilesDirty=false;
inline const char* LanName() {
    const auto& alias=profiles.aliases[profiles.selected];
    return alias[0]?alias:season.data.name[0]?season.data.name:"Piloto";
}
inline int slot=0;
inline unsigned lapKey=0;
inline bool mapOpen=false, guidance=true, marked=false;
inline lan::Point destination{};
inline roads::Atlas atlas;
inline bool shareRoads=true,mapFailed=false,mapDamaged=false;
inline lan::Tick saveMapAt=0,routeAt=0;
inline std::vector<lan::Point> path;
inline lan::Point mapHeading{};
inline constexpr const char* placeTypes[]={"Favorito","Esconderijo","Oficina","Encontro"};
inline lan::Course itinerary;
inline unsigned stopIndex=0;
inline void Navigate(const lan::Point& target,bool keepStops=false) {
    if (!keepStops) { itinerary={}; stopIndex=0; }
    destination=target; marked=true;
    path=run.live?atlas.Route(run.previous,target):std::vector<lan::Point>{};
    routeAt=GetTickCount64()+1000;
}
inline void ClearRoute() { marked=false; path.clear(); itinerary={}; stopIndex=0; }
inline void FollowCourse(const lan::Course& course) {
    if (!course.count || !course.Valid()) return;
    itinerary=course; stopIndex=0;
    Navigate(itinerary.gates[0],true);
}
inline void AdvanceRoute(bool continuous,lan::Tick now) {
    if (!marked) return;
    if (itinerary.count && lan::Distance(run.previous,destination)<=25) {
        if (++stopIndex==itinerary.count) { ClearRoute(); return; }
        Navigate(itinerary.gates[stopIndex],true);
    } else if (!continuous || now>=routeAt) Navigate(destination,true);
}
inline auto& replay=run.replay;
inline lan::Tick saveAt=0, until=0;
inline bool failed=false, loaded=false;
inline bool instruments=false;
inline std::string toast;
inline unsigned Date() {
    SYSTEMTIME local{};
    GetLocalTime(&local);
    return local.wYear*10000+local.wMonth*100+local.wDay;
}
inline void Notify(const char* text) { toast=text; until=GetTickCount64()+2400; }
inline std::wstring Library(int index) {
    if (hud::store.path.empty()) return {};
    if (index<0) return hud::store.path+L".troca.volta";
    return hud::store.path+L".volta"+(index?std::to_wstring(index+1):L"");
}
inline bool ReadLap(int index) {
    return hud::Store::Read(Library(index),[](FILE* file){
        if (fseek(file,0,SEEK_END)) return false;
        const long length=ftell(file);
        if (length<2*sizeof(arcade::Pose) || length>6001*sizeof(arcade::Pose) || length%sizeof(arcade::Pose)) return false;
        rewind(file);
        std::vector<arcade::Pose> poses(length/sizeof(arcade::Pose));
        if (fread(poses.data(),1,length,file)!=length) return false;
        unsigned previous=0;
        for (const auto& pose:poses) {
            if (!pose.Valid() || (&pose==poses.data()?pose.ms!=0:pose.ms<=previous)) return false;
            previous=pose.ms;
        }
        if (previous<1000) return false;
        replay.Stop(); replay.saved.swap(poses); lapKey=replay.Key(); return true;
    });
}
inline bool WriteLap(int index) {
    return loaded && !replay.saved.empty() && hud::Store::WriteBytes(Library(index),replay.saved.data(),replay.saved.size()*sizeof(arcade::Pose));
}
inline void Load() {
    if (loaded || hud::store.path.empty()) return;
    loaded=true;
    auto restore=[](const std::wstring& suffix,auto& data){
        const auto path=hud::store.path+suffix;
        if (!hud::Store::Restore(path,data) && GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES) failed=true;
    };
    restore(L".arcade",run.book);
    restore(L".liga",league);
    restore(L".lan1590",profiles);
    const auto mapFile=hud::store.path+L".mapa";
    mapDamaged=!hud::Store::Read(mapFile,[](FILE* file){return atlas.Read(file);}) &&
        (GetFileAttributesW(mapFile.c_str())!=INVALID_FILE_ATTRIBUTES || GetFileAttributesW((mapFile+L".bak").c_str())!=INVALID_FILE_ATTRIBUTES);
    const auto careerPath=hud::store.path+L".carreira";
    if (!hud::Store::Read(careerPath,[](FILE* file){return arcade::Career::Read(file,season.data);}) &&
        GetFileAttributesW(careerPath.c_str())!=INVALID_FILE_ATTRIBUTES) failed=true;
    ReadLap(slot);
}
inline void Flush(lan::Tick now,bool force=false) {
    if (loaded && atlas.dirty && !mapDamaged && (force || now>=saveMapAt)) {
        const auto data=atlas.Encode();
        mapFailed=atlas.dirty=!hud::Store::WriteBytes(hud::store.path+L".mapa",data.data(),data.size());
        saveMapAt=now+5000;
    }
    if (!loaded || (!run.dirty && !season.dirty && !leagueDirty && !profilesDirty) || (!force && now<saveAt)) return;
    saveAt=now+15000;
    if (run.dirty) run.dirty=!hud::Store::WriteBytes(hud::store.path+L".arcade",&run.book,sizeof(run.book));
    if (season.dirty) season.dirty=!hud::Store::WriteBytes(hud::store.path+L".carreira",&season.data,sizeof(season.data));
    if (leagueDirty) leagueDirty=!hud::Store::WriteBytes(hud::store.path+L".liga",&league,sizeof(league));
    if (profilesDirty) profilesDirty=!hud::Store::WriteBytes(hud::store.path+L".lan1590",&profiles,sizeof(profiles));
    failed=run.dirty || season.dirty || leagueDirty || profilesDirty;
}
inline bool showServices=true;
inline void GpsControls() {
    ImGui::Text("%.2f km mapeados",atlas.meters/1000.);
    ImGui::Checkbox("Oficinas e esconderijos no radar",&showServices);
    if (!run.live) { ImGui::TextDisabled("Entre na pista para usar o GPS."); return; }
    static const char* result="";
    static lan::Tick until=0;
    const auto now=GetTickCount64();
    for (unsigned type:{2u,1u}) {
        ImGui::PushID(int(type));
        const auto* place=atlas.Closest(run.previous,type);
        if (place) {
            ImGui::Text("%s   %.0f m",placeTypes[type],lan::Distance(run.previous,place->position));
            if (ImGui::Button("Ir")) Navigate(place->position);
            ImGui::SameLine();
        } else ImGui::TextDisabled("%s sem registro",placeTypes[type]);
        if (!mapDamaged && ImGui::Button("Salvar aqui")) {
            if (atlas.SaveService(run.previous,type)) {
                Flush(now,true);
                result=mapFailed?"Falha ao gravar mapa":"Local marcado";
            } else result="Local repetido ou lista cheia";
            until=now+3500;
        }
        ImGui::PopID();
    }
    if (ImGui::Button("Explorar fim de trecho")) {
        lan::Point end{};
        if (atlas.Frontier(run.previous,end)) { Navigate(end); until=0; }
        else { result="Sem ponta conectada a 150 m ou mais"; until=now+3500; }
    }
    if (now<until) ImGui::TextWrapped("%s",result);
    if (marked) ImGui::TextDisabled("%s · %.0f m em linha reta",path.empty()?"Direto":"Via mapa",lan::Distance(run.previous,destination));
}
inline void Update(const esp::Snapshot* world,lan::Tick now) {
    Load();
    const esp::Entity* player=nullptr;
    if (world && world->selectionValidated && world->managerIdentity && now>=world->at && now-world->at<250)
        for (const auto& car:world->entities)
            if (car.selected && now>=car.observedAt && now-car.observedAt<250) player=&car;
    if (!player) {
        const bool wasLive=run.live;
        if (wasLive) { run.Break(); path.clear(); routeAt=0; }
        Flush(now,wasLive);
        return;
    }
    bool police=false;
    if (player->observedAt==run.at && player->identity==run.identity) return;
    if (run.challenge==arcade::Challenge::Escape || season.trial==arcade::Fugitive) for (const auto& car:world->entities)
        if (!car.selected && car.role==esp::VehicleRole::Police && now>=car.observedAt && now-car.observedAt<250 &&
            lan::Distance(player->position,car.position)<=150) police=true;
    const unsigned date=Date(),before=run.book.sessions[0].points;
    const bool wasPlaying=replay.playing;
    const auto start=run.previous;
    const auto elapsed=player->observedAt-run.at;
    const bool continuous=run.live && run.identity==player->identity && elapsed && elapsed<250 &&
        lan::Distance(start,player->position)<=6+elapsed*.32f;
    run.Sample(*player,police,date);
    if (!run.live) return;
    const auto points=run.book.sessions[0].points;
    season.Update(*player,police,date,points>=before?points-before:0);
    if (continuous && run.driving.flight<160) atlas.Trace(start,player->position);
    mapHeading=player->forwardValid?player->forward:lan::Point{};
    AdvanceRoute(continuous,now);
    const bool best=wasPlaying && replay.finished && season.data.SaveTime(lapKey,replay);
    if (best && replay.elapsed<replay.saved.back().ms) season.Award(8,"Conquista   /   Mais rápido que o fantasma");
    if (run.notice) { Notify(run.notice); run.notice=nullptr; }
    const bool reward=season.message!=nullptr;
    if (reward) { Notify(season.message); season.message=nullptr; }
    Flush(now,reward || best);
}
inline void Hud(const esp::Entity* player,const esp::Snapshot* world,const ghost::Options& options,lan::Tick now) {
    auto* viewport=ImGui::GetMainViewport();
    const auto size=viewport->Size;
    if (player && world && replay.playing && run.live) {
        esp::Matrix matrix{};
        const auto view=ghost::Resolve(*world,*player,options,hud::prefs.mirror,size.y>0?size.x/size.y:0,matrix);
        if (view!=ghost::View::None) {
            ghost::Motion car;
            car.Update(replay.current.position,&replay.current.forward,now);
            ghost::Draw(car,matrix,lan::Distance(player->position,car.position),view==ghost::View::Chase,true,"VOLTA",true);
        }
    }
    auto* draw=ImGui::GetBackgroundDrawList();
    float top=viewport->Pos.y+size.y*.80f;
    auto line=[&](const char* label) {
        const auto bounds=ImGui::CalcTextSize(label);
        const float left=viewport->Pos.x+(size.x-bounds.x)/2;
        draw->AddRectFilled({left-12,top-5},{left+bounds.x+12,top+bounds.y+5},hud::Background(),6);
        draw->AddText({left,top},hud::Tint(hud::prefs.accent),label);
        top-=bounds.y+14;
    };
    char text[128];
    if (guidance && run.live) {
        if (const auto* place=atlas.Nearby(run.previous)) {
            snprintf(text,sizeof(text),"%s    /    %s    %.0f m",placeTypes[place->type],place->name,lan::Distance(place->position,run.previous));
            line(text);
        }
    }
    if (season.trial!=arcade::Free) {
        if (season.trial==arcade::Drag) sprintf_s(text,"Arrancada   %.0f / %d m   %.2f s",season.meters,season.lengths[season.distance],season.time*.001);
        if (season.trial==arcade::Drift) sprintf_s(text,"Drift   %u pts   %.1f / 60 s",season.score,season.time*.001);
        if (season.trial==arcade::Explore) sprintf_s(text,"Exploração   %u / %u   %.1f s",season.score,season.tour.count,season.time*.001);
        if (season.trial==arcade::Fugitive) sprintf_s(text,"Fugitivo   %.1f s   /   70 km/h perto da polícia",season.time*.001);
        line(text);
    }
    if (replay.section && (replay.playing || (replay.finished && now<until))) {
        const auto* record=season.data.Find(lapKey);
        const int split=replay.splits[replay.section-1];
        if (record && replay.playing) sprintf_s(text,"Trecho %u / %u   Recorde %+.2f s",replay.section,replay.sections,(split-record->splits[replay.section-1])*.001);
        else sprintf_s(text,"Trecho %u / %u   Fantasma %+.2f s",replay.section,replay.sections,split*.001);
        line(text);
    }
    if (instruments && run.live) {
        const auto& motion=run.driving;
        if (motion.valid) {
            if (motion.measured && motion.oriented)
                sprintf_s(text,"%s   %.0f°   /   %+.1f m/s²   /   Lateral %+.2f g",motion.State(),motion.angle,motion.accel-motion.braking,motion.lateralG);
            else sprintf_s(text,"%s   /   Vertical %+.1f m/s",motion.State(),motion.velocity[1]);
            line(text);
        }
        if (run.rpm>0) {
            if (motion.reverse) sprintf_s(text,"%.0f RPM   /   Ré pelo movimento",run.rpm);
            else if (run.gear>=2) sprintf_s(text,"%.0f RPM   /   Marcha ~%d",run.rpm,run.gear-1);
            else sprintf_s(text,"%.0f RPM   /   Marcha indisponível",run.rpm);
            line(text);
        }
        if (run.nitro>=0) {
            if (run.rateValid) sprintf_s(text,"Nitro   %.0f%%   %+.1f pontos/s",run.nitro,run.rate);
            else sprintf_s(text,"Nitro   %.0f%%",run.nitro);
            line(text);
        }
        // PATCH 15.20: buildup config (estudo estatico). O limiar de velocidade
        // usa a mesma comparacao do jogo; os pesos por fonte sao configuracao.
        if (player && player->nitroBuildupValid) {
            const bool fast=player->speedKmhValid && player->speedKmh>=player->nitroHighSpeedThreshold;
            sprintf_s(text,"Ganho de nitro   %s de %.0f km/h",fast?"acima":"abaixo",player->nitroHighSpeedThreshold);
            line(text);
            sprintf_s(text,"Fontes   drift %.2f   /   rasante %.2f   /   derrubada %.2f",
                player->nitroBoostDrift,player->nitroBoostNearMiss,player->nitroBoostTakedown);
            line(text);
        }
    }
    if (hud::prefs.notices && now<until) line(toast.c_str());
    if (run.challenge!=arcade::Challenge::Off) {
        const bool speed=run.challenge==arcade::Challenge::Speed;
        sprintf_s(text,"%s    %.1f / %d s",speed?"200 km/h":"100 km/h + polícia a 150 m",run.progress*.001,speed?5:10);
        line(text);
    }
    if (replay.waiting && player) {
        sprintf_s(text,"Largada   %.0f m   /   acelere a menos de 20 m",lan::Distance(player->position,replay.saved.front().position));
        line(text);
    } else if (replay.recording && replay.take.empty()) line("Acelere para iniciar a gravação");
    else if (replay.recording || replay.playing) {
        sprintf_s(text,"%s   %.1f / %.1f s",replay.recording?"Gravando":"Fantasma",replay.elapsed*.001,
            replay.recording?600.:replay.saved.back().ms*.001);
        line(text);
    }
}
inline void Races() {
    if (!ImGui::CollapsingHeader("Histórico LAN")) return;
    unsigned wins=0,total=0;
    for (const auto& race:run.book.races) if (race.start) {
        ++total; wins+=race.mine<race.rival;
        ImGui::Text("%08u  %s  %s   %.2f x %.2f s",race.date,race.name,
            race.mine==race.rival?"Empate":race.mine<race.rival?"Vitória":"Derrota",race.mine*.001,race.rival*.001);
    }
    ImGui::Text("%u vitórias em %u rodadas recentes",wins,total);
}
inline void RouteEditor(lan::Course& route) {
    ImGui::Text("Percurso   %u / 9 pontos",route.count);
    ImGui::TextWrapped("Marque os pontos em ordem, a pelo menos 60 m entre si. O último é a chegada.");
    if (run.live && ImGui::Button("Adicionar aqui")) {
        if (!route.Add(run.previous)) Notify("Ponto próximo demais ou percurso cheio");
        else season.dirty=true;
    }
    if (route.count) {
        ImGui::SameLine();
        if (ImGui::Button("Desfazer ponto")) { --route.count; season.dirty=true; }
    }
    static int courseSlot=0;
    ImGui::SetNextItemWidth(130);
    ImGui::Combo("##rotas",&courseSlot,"Rota 1\0Rota 2\0Rota 3\0Rota 4\0");
    const auto path=hud::store.path+L".rota"+std::to_wstring(courseSlot+1);
    ImGui::SameLine();
    if (ImGui::Button("Carregar rota")) {
        if (loaded && hud::Store::Restore(path,route)) { season.dirty=true; Notify("Percurso carregado"); }
        else Notify("Rota vazia ou inválida");
    }
    if (route.count && ImGui::Button("Salvar nesta vaga"))
        Notify(loaded && hud::Store::WriteBytes(path,&route,sizeof(route))?"Percurso salvo":"Falha ao salvar rota");
}
inline void DriverPanel() {
    auto& data=season.data;
    ImGui::SetNextItemWidth(160);
    if (ImGui::InputText("Piloto",data.name,sizeof(data.name))) season.dirty=true;
    if (ImGui::IsItemDeactivatedAfterEdit()) Flush(GetTickCount64(),true);
    ImGui::TextColored(hud::prefs.accent,"NÍVEL %u      %u XP      %u CR",1+data.xp/1000,data.xp,data.credits);
    ImGui::ProgressBar(data.xp%1000*.001f,{-1,6},"");
    ImGui::TextDisabled("Créditos exclusivos do mod. Cada nível exige 1.000 XP.");
    ImGui::Separator();
    ImGui::TextUnformatted("MISSÕES DE HOJE     /     200 XP CADA");
    ImGui::Text("Distância   %.2f / 5 km     Pontos   %u / 1.000",std::min(5000.f,data.dailyMeters)*.001,std::min(1000u,data.dailyPoints));
    ImGui::Text("Bronze %u    Prata %u    Ouro %u    Platina %u",data.medals[0],data.medals[1],data.medals[2],data.medals[3]);
    if (ImGui::CollapsingHeader("Conquistas e recordes")) {
        const char* goals[]={"250 km/h","Primeira derrapagem","10 km no dia","Vencer o fantasma","Vencer na sala LAN"};
        for (int index=0;index<5;++index) ImGui::Text("%s   %s",data.awards&(1u<<index)?"OK":"--",goals[index]);
        ImGui::Text("Drift %u pts    Fugitivo %.1f s    Explorações %u",data.drift,data.longest*.001,data.explored);
        for (int index=0;index<3;++index) if (data.drag[index]) ImGui::Text("%d m     %.2f s",season.lengths[index],data.drag[index]*.001);
    }
}
inline void Events() {
    using namespace arcade;
    if (season.trial!=Free) {
        ImGui::Text("Prova em andamento   %.1f s",season.time*.001);
        if (ImGui::Button("Encerrar prova")) season.Begin(Free);
        return;
    }
    if (!run.live) { ImGui::TextWrapped("Entre no mundo livre para iniciar uma prova."); return; }
    ImGui::SetNextItemWidth(115);
    ImGui::Combo("##distancia",&season.distance,"400 m\0 800 m\0 1.000 m\0");
    ImGui::SameLine();
    if (ImGui::Button("Arrancada")) {
        if (season.lastSpeed>3) Notify("Pare o carro antes de largar");
        else season.Begin(Drag);
    }
    ImGui::TextWrapped("Pare e acelere. A medalha depende da velocidade média no percurso.");
    if (ImGui::Button("Drift   /   60 s")) season.Begin(Drift);
    ImGui::SameLine();
    if (ImGui::Button("Fugitivo")) season.Begin(Fugitive);
    ImGui::TextWrapped("Derrape para pontuar ou mantenha 70 km/h perto de uma viatura (150 m). Após 3 s fora da condição, a fuga acaba.");
    if (!replay.saved.empty() && !replay.recording && ImGui::Button("Contrarrelógio com a volta carregada")) { replay.Arm(); hud::prefs.radar=true; }
    if (ImGui::CollapsingHeader("Exploração e percursos")) {
        RouteEditor(season.data.course);
        if (season.data.course.count>=2 && ImGui::Button("Explorar em qualquer ordem")) { season.Begin(Explore); hud::prefs.radar=true; }
    }
}
inline void Panel() {
    using arcade::Challenge;
    const auto& lap=run.book.sessions.front();
    ImGui::TextColored(hud::prefs.accent,"ARCADE     /     %u PTS     /     NÍVEL %u",run.identity?lap.points:0,1+season.data.xp/1000);
    if (run.live) ImGui::Text("%s   %.2f km   Pico %.0f km/h",lap.model,lap.meters*.001,lap.peak);
    else ImGui::TextDisabled("Entre no mundo livre para iniciar a leitura.");
    if (failed || !loaded) ImGui::TextWrapped("Não foi possível acessar o histórico local.");
    if (GetTickCount64()<until) ImGui::TextWrapped("%s",toast.c_str());
    if (!ImGui::BeginTabBar("arcade",ImGuiTabBarFlags_FittingPolicyScroll)) return;
    if (ImGui::BeginTabItem("Carreira")) { DriverPanel(); ImGui::EndTabItem(); }
    if (ImGui::BeginTabItem("Provas")) { Events(); ImGui::EndTabItem(); }
    if (ImGui::BeginTabItem("Desafios")) {
        ImGui::Spacing();
        ImGui::TextWrapped("Mantenha a velocidade sem interrupções. A contagem reinicia se sair das condições.");
        if (ImGui::Button("Velocidade   +500")) run.Start(Challenge::Speed);
        ImGui::TextWrapped("Mantenha 200 km/h por 5 segundos.");
        if (ImGui::Button("Perseguição   +750")) run.Start(Challenge::Escape);
        ImGui::TextWrapped("Mantenha 100 km/h por 10 segundos com uma viatura a até 150 m. A proximidade estima a perseguição.");
        if (run.challenge!=Challenge::Off) {
            ImGui::ProgressBar(run.progress/(run.challenge==Challenge::Speed?5000.f:10000.f),{-1,8},"");
            if (ImGui::Button("Cancelar desafio")) run.Start(Challenge::Off);
        }
        ImGui::Separator();
        ImGui::TextColored(hud::prefs.accent,"MANOBRAS   /   AUTOMÁTICAS");
        ImGui::TextWrapped("A partir de 70 km/h, faça uma curva rápida (+75) ou derrape entre 20° e 75° por 0,4 s (+100). Intervalo de 1,5 s entre prêmios.");
        ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Fantasma")) {
        ImGui::TextWrapped("Selecione uma vaga, grave parado e salve ao chegar. A gravação começa acima de 5 km/h e dura até 10 min.");
        if (!replay.recording && !replay.playing && !replay.waiting) {
            ImGui::SetNextItemWidth(105);
            ImGui::Combo("Biblioteca",&slot,"Volta 1\0Volta 2\0Volta 3\0Volta 4\0Volta 5\0Volta 6\0Volta 7\0Volta 8\0");
            ImGui::SameLine();
            if (ImGui::Button("Carregar volta")) Notify(ReadLap(slot)?"Volta carregada":"Vaga vazia ou inválida");
            if (ImGui::CollapsingHeader("Compartilhar gravação")) {
                ImGui::TextWrapped("Exporte e copie %%LOCALAPPDATA%%\\RivalsMod\\interface.dat.troca.volta para a mesma pasta no outro PC. Depois importe e salve na vaga desejada.");
                if (ImGui::Button("Exportar")) Notify(WriteLap(-1)?"Arquivo exportado":"Falha ao exportar");
                ImGui::SameLine();
                if (ImGui::Button("Importar")) Notify(ReadLap(-1)?"Volta importada":"Arquivo ausente ou inválido");
                if (!replay.saved.empty() && ImGui::Button("Copiar para a vaga escolhida")) Notify(WriteLap(slot)?"Volta salva":"Falha ao salvar");
            }
        }
        for (unsigned index=0;index<replay.section;++index) ImGui::Text("Parcial %u   %+.2f s",index+1,replay.splits[index]*.001);
        if (replay.finished) ImGui::Text("Você  %.2f s    Fantasma  %.2f s",replay.elapsed*.001,replay.saved.back().ms*.001);
        if (auto* record=season.data.Find(lapKey)) ImGui::Text("Recorde pessoal   %.2f s",record->best*.001);
        if (replay.recording) {
            ImGui::Text("Gravação  %.1f s",replay.elapsed*.001);
            if (ImGui::Button("Salvar e substituir a vaga escolhida")) {
                if (replay.Save()) {
                    lapKey=replay.Key();
                    const bool saved=WriteLap(slot);
                    Notify(saved?"Volta salva":"Volta disponível só nesta sessão");
                } else Notify("Grave pelo menos um segundo com orientação válida");
            }
        } else if (!replay.waiting && !replay.playing) {
            if (run.live && ImGui::Button("Gravar trajetória")) replay.Record();
            if (!replay.saved.empty()) {
                ImGui::Text("Volta salva   %.1f s",replay.saved.back().ms*.001);
                if (ImGui::Button("Correr contra meu fantasma")) { replay.Arm(); hud::prefs.radar=true; }
            }
        }
        if ((replay.playing || replay.waiting || replay.recording) && ImGui::Button("Cancelar")) replay.Stop();
        ImGui::TextWrapped("Volte ao ponto roxo no radar e passe de 5 km/h a até 20 m dele. A câmera estimada usa os ajustes da LAN.");
        ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Telemetria")) {
        ImGui::Checkbox("Mostrar física, RPM, marcha e nitro na pista",&instruments);
        const auto& motion=run.driving;
        ImGui::TextColored(hud::prefs.accent,"MOVIMENTO   /   %s",motion.State());
        if (run.live && motion.valid) {
            ImGui::Text("XYZ   %+.1f   %+.1f   %+.1f m/s",motion.velocity[0],motion.velocity[1],motion.velocity[2]);
            if (motion.oriented) ImGui::Text("Frente %+.1f   Lado %+.1f m/s   Ângulo %+.1f°",motion.longitudinal,motion.lateral,motion.angle);
            if (motion.measured) {
                ImGui::Text("Aceleração %.1f   Frenagem %.1f m/s²",motion.accel,motion.braking);
                if (motion.oriented) ImGui::Text("Lateral %+.2f g   Vertical %+.1f m/s²",motion.lateralG,motion.acceleration[1]);
            }
            if (motion.flight>=160) ImGui::Text("Voo estimado   %.2f s",motion.flight*.001);
        } else ImGui::TextDisabled("Aguardando dados do veículo");
        ImGui::Separator();
        if (run.live && run.rpm>0 && motion.reverse) ImGui::Text("%.0f RPM    Movimento em ré    Código %d",run.rpm,run.gear);
        else if (run.live && run.rpm>0 && run.gear>=2) ImGui::Text("%.0f RPM    Marcha estimada %d    Código %d",run.rpm,run.gear-1,run.gear);
        else if (run.live && run.rpm>0) ImGui::Text("%.0f RPM    Marcha indisponível",run.rpm);
        else ImGui::TextDisabled("RPM e marcha indisponíveis");
        ImGui::TextWrapped("Ré e voo estimados pelo movimento. Frenagem mede desaceleração. Compare RPM, marcha e nitro com o painel do jogo.");
        if (run.live && run.nitro>=0) {
            if (run.rateValid) ImGui::Text("Nitro   %.1f%%   %+.1f pontos/s",run.nitro,run.rate);
            else ImGui::Text("Nitro   %.1f%%",run.nitro);
            ImGui::ProgressBar(run.nitro*.01f,{-1,8},"");
            ImGui::Text("Consumo   %.1f    Recuperação   %.1f pontos",lap.spent,lap.gained);
        } else ImGui::TextDisabled("Nitro indisponível");
        ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Histórico")) {
        ImGui::TextColored(hud::prefs.accent,"RECORDES POR CARRO");
        for (const auto& car:run.book.cars) if (car.model[0])
            ImGui::TextWrapped("%s   %.0f km/h   %.2f km   %u pts   %u desafios",car.model,car.peak,car.meters*.001,car.points,car.challenges);
        ImGui::Separator();
        ImGui::TextColored(hud::prefs.accent,"ÚLTIMAS 32 SESSÕES");
        for (const auto& entry:run.book.sessions) if (entry.model[0])
            ImGui::TextWrapped("%02u/%02u/%04u   %s   %.2f km   %.0f km/h   %u pts",entry.date%100,entry.date/100%100,entry.date/10000,entry.model,entry.meters*.001,entry.peak,entry.points);
        Races();
        ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
}
}
