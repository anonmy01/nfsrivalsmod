#pragma once
#include "arcade_panel.h"

namespace nfsmod::ui::club {
inline unsigned rewarded=0;
inline int roomError=0;
inline const char* modes[]={"Corrida","Caçada","Rei da estrada","Duelo"};
inline ghost::View currentView=ghost::View::None;
inline void RoomMenu(ghost::Options& options) {
    auto& grid=room.grid;
    static std::string addresses=lan::LocalAddresses();
    static char manual[16]{};
    ImGui::TextColored(hud::prefs.accent,"LAN    /    2 A 6 PILOTOS");
    if (!room.Active() || room.host) {
        ImGui::TextWrapped("Seu IPv4   %s",addresses.empty()?"indisponível":addresses.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton("Atualizar")) addresses=lan::LocalAddresses();
    }
    ImGui::Checkbox("Fantasma na pista",&options.enabled);
    ImGui::SameLine(); ImGui::TextDisabled("XYZ recebido   /   sem colisão");
    if (ImGui::CollapsingHeader("Câmera e posição")) {
        ImGui::TextWrapped("O radar e o mapa usam o mesmo ponto do fantasma. Sem câmera válida, use o radar ou ative a estimativa manual.");
        ImGui::SliderFloat("Zoom da projeção",&options.zoom,.65f,1.55f,"%.2fx");
        ImGui::Checkbox("Estimar pelo carro se faltar câmera (~)",&options.approximate);
        if (options.approximate) {
            ImGui::SliderFloat("Campo de visão",&options.fov,35.f,100.f,"%.0f graus");
            ImGui::SliderFloat("Altura",&options.elevation,.5f,5.f,"%.1f m");
            ImGui::SliderFloat("Inclinação",&options.tilt,-5.f,25.f,"%.1f graus");
        }
        if (ImGui::SmallButton("Restaurar câmera")) options={};
    }
    Races();
    auto direct=[]() {
        ImGui::SetNextItemWidth(155);
        ImGui::InputTextWithHint("##ip","IPv4 do anfitrião",manual,sizeof(manual),ImGuiInputTextFlags_CharsDecimal);
        ImGui::SameLine();
        if (ImGui::Button("Entrar por IP")) {
            if (!lan::PrivateAddress(manual)) roomError=-1;
            else {
                roomError=room.Open(false,GetTickCount()^GetCurrentProcessId(),0);
                if (!roomError && room.Direct(manual)) { rewarded=0; hud::prefs.radar=true; }
            }
        }
        if (roomError==-1) ImGui::TextWrapped("Digite o IPv4 local mostrado no PC anfitrião.");
        else if (roomError) ImGui::Text("Erro de rede   %d",roomError);
    };
    if (!room.Active()) {
        ImGui::TextWrapped("Use a mesma versão em uma rede de confiança. Um PC cria a sala. Os outros procuram a partida ou entram pelo IP. Para dirigir juntos, basta entrar.");
        ImGui::SetNextItemWidth(160);
        if (ImGui::InputText("Apelido da carreira",season.data.name,sizeof(season.data.name))) season.dirty=true;
        if (ImGui::IsItemDeactivatedAfterEdit()) Flush(GetTickCount64(),true);
        auto open=[](bool host) {
            LARGE_INTEGER counter{};
            QueryPerformanceCounter(&counter);
            roomError=room.Open(host,counter.LowPart^GetCurrentProcessId());
            rewarded=0;
            if (!roomError) hud::prefs.radar=true;
        };
        if (ImGui::Button("Criar sala")) open(true);
        ImGui::SameLine();
        if (ImGui::Button("Procurar partida")) open(false);
        if (!room.Active()) direct();
        return;
    }
    if (ImGui::Button("Sair da sala")) { room.Close(); roomError=0; currentView=ghost::View::None; return; }
    if (!room.host && !room.address) {
        if (room.offer) {
            ImGui::Text("Anfitrião   %s",room.found.name);
            if (ImGui::Button("Entrar na partida")) room.Join(room.offer,room.found.room);
        } else ImGui::TextWrapped("Buscando partidas na rede local. Confira o acesso à rede privada nas portas UDP 39715 e 39716.");
        direct();
        return;
    }
    if (!room.host && !room.seen) { ImGui::TextWrapped("Esperando o anfitrião. A sala pode estar cheia ou em corrida."); return; }
    ImGui::SameLine();
    ImGui::Text("%s   /   %s",modes[grid.mode],grid.phase==lan::Lobby?"Livre":grid.phase==lan::Running?"Em prova":"Resultado");
    const char* source=currentView==ghost::View::Native?"Matriz do jogo":currentView==ghost::View::Pose?"Pose + FOV do jogo":currentView==ghost::View::Chase?"Estimada pelo carro (~)":"Sem câmera / só radar";
    ImGui::TextDisabled("Câmera   %s",source);
    std::array<unsigned,lan::Seats> order{0,1,2,3,4,5};
    std::sort(order.begin(),order.end(),[&](unsigned first,unsigned second){
        const auto& left=grid.pilots[first]; const auto& right=grid.pilots[second];
        return left.score!=right.score?left.score>right.score:left.car.xp>right.car.xp;
    });
    if (ImGui::BeginTable("campeonato",5,ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchProp)) {
        for (auto label:{"Piloto","Equipe","Estado","Pts","XP"}) ImGui::TableSetupColumn(label);
        ImGui::TableHeadersRow();
        for (unsigned index:order) {
            const auto& row=grid.pilots[index]; const auto& pilot=row.car;
            if (!pilot.id) continue;
            ImGui::TableNextColumn(); ImGui::Text("%s%s",pilot.name,pilot.id==room.self.id?" *":"");
            ImGui::TableNextColumn(); ImGui::TextUnformatted(pilot.police?"Polícia":"Corredor");
            ImGui::TableNextColumn();
            if (grid.phase==lan::Results && row.rank) ImGui::Text("%uº",row.rank);
            else ImGui::TextUnformatted(!pilot.live?"Sem sinal":grid.phase==lan::Running?"Pista":grid.phase==lan::Results?"Incompleto":pilot.ready?"Pronto":"Aguarde");
            ImGui::TableNextColumn(); ImGui::Text("%u",row.score);
            ImGui::TableNextColumn(); ImGui::Text("%u",pilot.xp);
        }
        ImGui::EndTable();
    }
    ImGui::TextDisabled("Campeonato da sala   /   desempate por XP   /   * você");
    if (ImGui::CollapsingHeader("Carros e conexão")) for (unsigned index=0;index<lan::Seats;++index) {
        const auto& row=grid.pilots[index];
        const auto& driver=row.car;
        if (driver.id && driver.live) {
            ImGui::Text("%s   /   %s   /   %.0f km/h",driver.name,driver.model,driver.speed);
            ImGui::TextDisabled("X %.2f    Y %.2f    Z %.2f",driver.pos[0],driver.pos[1],driver.pos[2]);
            if (driver.id!=room.self.id && (room.host || !index)) {
                const auto& quality=room.quality[index];
                const auto ping=quality.Ping(GetTickCount64());
                if (ping>=0 && quality.Loss()>=0) ImGui::Text("Ida e volta %d ms    Perda %.1f%%",ping,quality.Loss());
            }
            if (room.self.live && room.self.id!=driver.id) {
                ImGui::SameLine(); ImGui::Text("   %.0f m",lan::Distance(room.self.pos,driver.pos));
            }
        }
    }
    if (grid.phase==lan::Lobby) {
        bool cop=room.self.police!=0;
        if (ImGui::Checkbox("Polícia",&cop)) { room.self.police=cop; room.self.ready=0; }
        ImGui::SameLine();
        if (ImGui::Button(room.self.ready?"Cancelar pronto":"Estou pronto")) room.self.ready^=1;
        if (room.host) {
            int mode=int(grid.mode);
            const auto oldMode=grid.mode;
            const auto course=grid.route;
            if (ImGui::Combo("Prova",&mode,"Corrida\0Caçada\0Rei da estrada\0Duelo (melhor de três)\0")) grid.mode=mode;
            if (grid.mode!=lan::Hunt) RouteEditor(grid.route);
            if (grid.mode!=oldMode || course.count!=grid.route.count || course.gates!=grid.route.gates) {
                grid.Reset(); room.self.ready=0;
            }
            ImGui::TextWrapped("Durante a contagem, mover mais de 10 m ou perder o sinal cancela a largada.");
            if (grid.Ready()) {
                if (ImGui::Button("Largar em 5 segundos")) room.Start(GetTickCount64());
            } else ImGui::TextWrapped("Todos devem estar na pista e prontos. Use as duas equipes na caçada. Nas demais provas, fique a 80 m ou mais do primeiro ponto.");
        } else if (grid.route.count && ImGui::Button("Copiar percurso para Exploração")) {
            season.data.course=grid.route; season.dirty=true; Flush(GetTickCount64(),true); Notify("Percurso recebido");
        }
        if (grid.mode==lan::Hunt) ImGui::TextWrapped("A polícia tem 90 s para ficar a até 18 m de cada corredor por 2 s seguidos.");
        if (grid.mode==lan::Match) ImGui::TextWrapped("Exatamente dois pilotos. Quem vencer duas vezes ganha o duelo. O percurso inverte entre baterias.");
        if (grid.mode==lan::Crown) ImGui::TextWrapped("Some tempo na liderança por 60 s ou até o primeiro cruzar a chegada.");
    } else if (room.host && ImGui::Button(grid.phase==lan::Results?"Próxima rodada":"Interromper prova")) {
        grid.Next(); room.self.ready=0;
    }
}
inline const lan::Point* NextGate() {
    const auto& grid=room.grid;
    const int index=grid.Find(room.self.id);
    if (!room.Active() || index<0 || grid.phase==lan::Results || grid.mode==lan::Hunt || grid.pilots[index].passed>=grid.route.count) return nullptr;
    return &grid.route.gates[grid.pilots[index].passed];
}
inline void Map(const esp::Snapshot& world) {
    if (!run.live) return;
    auto* view=ImGui::GetMainViewport();
    auto* draw=ImGui::GetForegroundDrawList();
    const auto size=view->Size;
    const auto origin=view->Pos;
    const ImVec2 middle{origin.x+size.x*.5f,origin.y+size.y*.5f};
    const float scale=std::min(size.x,size.y)*.42f/std::max(500.f,hud::prefs.range*3);
    auto project=[&](const lan::Point& point){return ImVec2(middle.x+(point[0]-run.previous[0])*scale,middle.y-(point[2]-run.previous[2])*scale);};
    draw->AddRectFilled(origin,{origin.x+size.x,origin.y+size.y},IM_COL32(6,14,26,244));
    for (int index=-20;index<=20;++index) {
        const float step=index*scale*250;
        draw->AddLine({middle.x+step,origin.y},{middle.x+step,origin.y+size.y},IM_COL32(80,140,176,40));
        draw->AddLine({origin.x,middle.y+step},{origin.x+size.x,middle.y+step},IM_COL32(80,140,176,40));
    }
    for (size_t index=1;index<roads.size();++index) if (lan::Distance(roads[index-1],roads[index])<45)
        draw->AddLine(project(roads[index-1]),project(roads[index]),IM_COL32(130,162,195,200),5);
    const size_t stride=1+replay.saved.size()/1200;
    for (size_t index=0;index+1<replay.saved.size();index+=stride)
        draw->AddLine(project(replay.saved[index].position),project(replay.saved[std::min(index+stride,replay.saved.size()-1)].position),IM_COL32(189,135,255,185),2);
    auto dot=[&](const lan::Point& pos,ImU32 color,const char* label){
        auto point=project(pos);
        draw->AddCircleFilled(point,5,color);
        draw->AddText({point.x+7,point.y-8},color,label);
    };
    for (const auto& car:world.entities) if (!car.selected && (car.role==esp::VehicleRole::Racer || car.role==esp::VehicleRole::Police))
        dot(car.position,hud::Tint(car.role==esp::VehicleRole::Police?hud::prefs.police:hud::prefs.racer),"");
    const auto now=GetTickCount64();
    for (unsigned index=0;index<lan::Seats;++index) if (room.Age(index,now)<250) {
        const auto& car=room.grid.pilots[index].car;
        dot(car.pos,hud::Tint(car.police?hud::prefs.police:hud::prefs.accent),car.name);
    }
    if (marked) dot(destination,IM_COL32(255,151,65,255),"DESTINO");
    if (auto gate=NextGate()) dot(*gate,IM_COL32_WHITE,"PRÓXIMO");
    if (season.trial==arcade::Explore) for (unsigned index=0;index<season.tour.count;++index)
        if (!(season.visited&(1u<<index))) dot(season.tour.gates[index],IM_COL32_WHITE,"?");
    dot(run.previous,IM_COL32_WHITE,"VOCÊ");
    draw->AddText({origin.x+25,origin.y+20},IM_COL32_WHITE,"MAPA    /    Grade de 250 m     Cinza  caminho percorrido     Roxo  volta carregada     M  fechar");
}
inline void DriverCard(const lan::Grid& grid,int mine,int peer,float distance) {
    const auto& entry=grid.pilots[mine];
    const auto& other=grid.pilots[peer];
    const auto box=hud::Bounds(hud::Sprint);
    ImGui::SetNextWindowPos(box.pos,ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(hud::prefs.opacity*.01f);
    ImGui::PushFont(hud::bold,15*box.scale);
    if (ImGui::Begin("##lan-sprint",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_AlwaysAutoResize|
        ImGuiWindowFlags_NoInputs|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoFocusOnAppearing)) {
        if (grid.mode==lan::Match) ImGui::Text("%s   %u x %u",grid.Complete()?entry.wins==2?"VITÓRIA":"DERROTA":"DUELO",entry.wins,other.wins);
        ImGui::TextColored(hud::prefs.accent,"%s   %.0f m   %.0f km/h",other.car.name,distance,other.car.speed);
        if (grid.phase==lan::Results && entry.finish>=0 && other.finish>=0 && grid.mode!=lan::Hunt)
            ImGui::Text("Você %.2f s    Rival %.2f s",entry.finish*.001,other.finish*.001);
        else ImGui::TextDisabled("%s",other.car.model);
    }
    ImGui::End(); ImGui::PopFont();
}
inline void DriveRoom(const esp::Entity* player,const esp::Snapshot* world,const ghost::Options& options,lan::Tick now,bool visible) {
    currentView=ghost::View::None;
    auto& self=room.self;
    snprintf(self.name,sizeof(self.name),"%.15s",season.data.name[0]?season.data.name:"Piloto");
    self.live=player!=nullptr; self.xp=season.data.xp;
    self.age=player && now>=player->observedAt?unsigned(std::min<lan::Tick>(1000,now-player->observedAt)):1000;
    if (player) {
        self.pos=player->position;
        snprintf(self.model,sizeof(self.model),"%.31s",player->model.empty()?"Modelo desconhecido":player->model.c_str());
        self.heading=player->forwardValid?player->forward:lan::Point{};
        self.speed=player->speedKmhValid?player->speedKmh:0;
    }
    room.Pump(now);
    const auto& grid=room.grid;
    const int mine=grid.Find(self.id);
    if (mine<0) return;
    const auto& entry=grid.pilots[mine];
    if (grid.phase==lan::Results && rewarded!=grid.round) {
        rewarded=grid.round;
        if ((grid.mode==lan::Match || grid.mode==lan::Circuit) && entry.finish>=0 &&
            std::count_if(grid.pilots.begin(),grid.pilots.end(),[](const auto& row){return row.car.id!=0;})==2) {
            for (const auto& rival:grid.pilots) if (rival.car.id && rival.car.id!=self.id && rival.finish>=0) {
                if (run.book.AddResult(now,Date(),entry.finish,rival.finish,rival.car.name)) run.dirty=true;
            }
        }
        if (entry.rank==1) { season.Award(16,"Conquista   /   Vitória na sala LAN"); Notify("Vitória na sala   +250 XP"); season.data.Earn(250); }
        else Notify("Fim de prova   /   Confira o placar da sala");
        season.dirty=true; Flush(now,true);
    }
    if (!visible || !player || !world) return;
    auto* viewport=ImGui::GetMainViewport();
    const auto size=viewport->Size;
    esp::Matrix matrix{};
    const auto view=ghost::Resolve(*world,*player,options,hud::prefs.mirror,size.y>0?size.x/size.y:0,matrix);
    currentView=view;
    float nearest=1e9f;
    int peer=-1;
    for (int index=0;index<lan::Seats;++index) {
        if (room.Age(index,now)>=250) continue;
        const auto& other=grid.pilots[index].car;
        const float distance=lan::Distance(self.pos,other.pos);
        if (distance<nearest) { nearest=distance; peer=index; }
        if (options.enabled && view!=ghost::View::None) {
            const bool directed=lan::Distance(other.heading,{})>.9f;
            ghost::Motion car;
            car.Place(other.pos,directed?other.heading:lan::Point{0,0,1});
            ghost::Draw(car,matrix,distance,view==ghost::View::Chase,directed,other.name);
        }
    }
    if (grid.phase!=lan::Running) {
        if (peer>=0) DriverCard(grid,mine,peer,nearest);
        return;
    }
    char text[120];
    if (grid.elapsed<0) sprintf_s(text,"LARGADA   %d",(999-grid.elapsed)/1000);
    else if (grid.mode==lan::Hunt) sprintf_s(text,"CAÇADA    %.1f s    %s",(90000-grid.elapsed)*.001,self.police?"Polícia":entry.finish>=0?"Capturado":"Fuja");
    else if (auto gate=NextGate()) sprintf_s(text,"%s    %u / %u    %.0f m    %.1f s",modes[grid.mode],entry.passed+1,grid.route.count,lan::Distance(self.pos,*gate),grid.mode==lan::Crown?entry.lead*.001:grid.elapsed*.001);
    else sprintf_s(text,"Chegada    %.2f s",entry.finish*.001);
    const auto bounds=ImGui::CalcTextSize(text);
    const auto box=hud::Bounds(hud::Sprint);
    ImVec2 left{box.pos.x+(box.size.x-bounds.x)*.5f,box.pos.y+12};
    auto* draw=ImGui::GetBackgroundDrawList();
    draw->AddRectFilled({left.x-16,left.y-8},{left.x+bounds.x+16,left.y+bounds.y+8},hud::Background(),7);
    draw->AddText(left,hud::Tint(hud::prefs.accent),text);
}
}
