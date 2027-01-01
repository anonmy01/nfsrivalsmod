#pragma once
#include "arcade_panel.h"
#include "lan_lobby.h"

namespace nfsmod::ui::club {
inline unsigned rewarded=0;
inline int roomError=0;
inline const char* modes[]={"Corrida","Caçada","Rei da estrada","Duelo"};
inline ghost::View currentView=ghost::View::None;
inline void LeagueMenu() {
    if (!ImGui::CollapsingHeader("Campeonato e rivalidades")) return;
    ImGui::Text("Temporada %u   /   Provas que você organizou",league.season);
    auto order=league.standings;
    std::sort(order.begin(),order.end(),[](const auto& left,const auto& right){
        return left.points!=right.points?left.points>right.points:left.wins>right.wins;
    });
    for (const auto& row:order) if (row.rounds)
        ImGui::Text("%s   %u pts   %u vitórias em %u provas",row.name,row.points,row.wins,row.rounds);
    const char* name=LanName();
    ImGui::TextDisabled("Confrontos diretos de %s em todas as salas, sem empates",name);
    const int mine=league.Find(name);
    if (mine>=0) for (unsigned index=0;index<league.standings.size();++index) {
        const auto wins=league.victories[mine][index],losses=league.victories[index][mine];
        if (wins || losses) ImGui::Text("%s   %u x %u   %s",name,wins,losses,league.standings[index].name);
    }
    if (leagueDirty) ImGui::TextWrapped("Aguardando gravação do campeonato no disco.");
    if (!room.Active() || (room.host && room.grid.phase==lan::Lobby)) {
        if (ImGui::SmallButton("Nova temporada")) ImGui::OpenPopup("Reiniciar placar");
        if (ImGui::BeginPopup("Reiniciar placar")) {
            ImGui::TextUnformatted("Zerar os pontos e manter as rivalidades?");
            if (ImGui::Button("Confirmar")) {
                league.NextSeason(); leagueDirty=true; Flush(GetTickCount64(),true);
                if (room.Active()) league.Restore(room.grid);
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine(); if (ImGui::Button("Cancelar")) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    }
}
inline void NetworkError(int code) {
    if (!code) return;
    const char* hint=code==10048?"Porta ocupada. Feche a outra sala ou use entrada por IP como convidado.":
        code==10013?"Acesso negado. Confira as permissões de rede privada.":
        code==10051 || code==10065?"Rede inacessível. Confira o IPv4 e o adaptador.":
        code==10054?"O destino recusou a comunicação. Verifique se a sala está aberta.":
        "Confira o adaptador, o IPv4 e a versão dos dois PCs.";
    ImGui::TextWrapped("Rede %d   %s",code,hint);
}
inline void LanSettings() {
    if (!ImGui::CollapsingHeader("Perfis, histórico e diagnóstico")) return;
    if (!room.Active()) {
        int slotIndex=int(profiles.selected);
        if (ImGui::Combo("Perfil LAN",&slotIndex,"1\0" "2\0" "3\0")) {
            profiles.selected=unsigned(slotIndex); profilesDirty=true;
        }
        if (ImGui::InputTextWithHint("Nome na rede","Usar apelido da carreira",profiles.aliases[profiles.selected],16)) profilesDirty=true;
        ImGui::TextDisabled("Apelidos independentes. Mesma carreira e XP.");
    }
    bool solid=profiles.solid!=0,smooth=profiles.smooth!=0;
    if (ImGui::Checkbox("Pintura opaca",&solid)) { profiles.solid=solid; profilesDirty=true; }
    if (ImGui::Checkbox("Suavizar movimento remoto",&smooth)) { profiles.smooth=smooth; profilesDirty=true; }
    const float fps=ImGui::GetIO().Framerate;
    if (fps>0) ImGui::Text("Desempenho   %.0f FPS   %.1f ms por quadro",fps,1000.f/fps);
    ImGui::TextWrapped("UDP 39715 para sala e 39716 para busca. Por IP o convidado usa porta dinâmica. Use a mesma versão em rede privada.");
    if (room.Active()) {
        ImGui::Text("UDP   %u enviados   %u recebidos   %u erros",room.sentPackets,room.receivedPackets,room.errors);
        ImGui::Text("Retomadas   %u",room.reconnects);
        NetworkError(room.lastError);
    }
    if (hud::Store::restoreFailed) ImGui::TextWrapped("Backup lido, mas a cópia em disco falhou. Confira a pasta RivalsMod.");
    if (profilesDirty) ImGui::TextDisabled("Perfil aguardando gravação");
    for (const auto& r:profiles.history) if (r.date)
        ImGui::TextWrapped("%08u  %s  %u pilotos   P%u   Venceu %s",r.date,modes[r.mode],r.participants,r.rank,r.winner[0]?r.winner:"-");
}
inline void RoomMenu(ghost::Options& options) {
    auto& grid=room.grid;
    static std::string addresses=lan::LocalAddresses();
    static char manual[16]{},title[16]{},search[16]{};
    const bool joined=room.Active() && (room.host || room.seen);
    const float u=hud::menuScale;
    LobbyTitle(joined);
    auto settings=[&](){
        LanSettings();
        if (!room.Active() || room.host) {
            ImGui::TextWrapped("Seu IPv4   %s",addresses.empty()?"indisponível":addresses.c_str());
            ImGui::SameLine();
            if (ImGui::SmallButton("Atualizar")) addresses=lan::LocalAddresses();
        }
        ImGui::Checkbox("Carro 3D na pista",&options.enabled);
        ImGui::SameLine(); ImGui::TextDisabled("Projeção sem colisão");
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
        LeagueMenu();
        Races();
    };
    if (joined) {
        LobbyDrivers();
        RoadSwitch();
        if (grid.phase==lan::Lobby) {
            if (LobbyAction(room.self.ready?"Cancelar pronto":"Estou pronto",true)) room.self.ready^=1;
        }
        ImGui::Dummy({0,62*u});
    }
    auto direct=[]() {
        ImGui::SetNextItemWidth(155);
        ImGui::InputTextWithHint("##ip","IPv4 do anfitrião",manual,sizeof(manual),ImGuiInputTextFlags_CharsDecimal);
        ImGui::SameLine();
        if (ImGui::Button("Entrar por IP")) {
            if (!lan::PrivateAddress(manual)) roomError=-1;
            else {
                roomError=room.Open(false,GetTickCount()^GetCurrentProcessId(),0);
                if (!roomError && room.Direct(manual)) { profiles.Remember(manual); profilesDirty=true; rewarded=0; hud::prefs.radar=true; }
            }
        }
        if (roomError==-1) ImGui::TextWrapped("Digite o IPv4 local mostrado no PC anfitrião.");
        else NetworkError(roomError);
        for (const auto& ip:profiles.recent) if (ip[0]) {
            if (ImGui::SmallButton(ip)) strcpy_s(manual,ip);
        }
    };
    if (!room.Active()) {
        ImGui::PushFont(hud::regular,24*u);
        ImGui::TextWrapped("Use a mesma versão nos dois PCs e conecte-se a uma rede privada.");
        ImGui::PopFont();
        ImGui::Dummy({0,8*u});
        ImGui::SetNextItemWidth(160);
        if (ImGui::InputText("Apelido da carreira",season.data.name,sizeof(season.data.name))) season.dirty=true;
        if (ImGui::IsItemDeactivatedAfterEdit()) Flush(GetTickCount64(),true);
        ImGui::InputTextWithHint("Sala","Nome opcional",title,sizeof(title));
        auto open=[](bool host) {
            LARGE_INTEGER counter{};
            QueryPerformanceCounter(&counter);
            roomError=room.Open(host,counter.LowPart^GetCurrentProcessId());
            if (!roomError && host) strcpy_s(room.title,title);
            rewarded=0;
            if (!roomError) hud::prefs.radar=true;
        };
        ImGui::Dummy({0,10*u});
        if (LobbyAction("Criar sala",false)) open(true);
        ImGui::PushFont(hud::bold,23*u);
        if (ImGui::Button("Procurar partida",{-1,57*u})) open(false);
        ImGui::PopFont();
        if (!room.Active()) direct();
        RoadSwitch();
        settings();
        return;
    }
    if (ImGui::Button("Sair da sala")) { room.Close(); roomError=0; currentView=ghost::View::None; return; }
    if (!joined) settings();
    if (!room.host && !room.address) {
        if (room.offer) {
            ImGui::InputTextWithHint("##busca","Filtrar por nome",search,sizeof(search));
            for (const auto& row:room.listings) if (row.ip && (!search[0] || strstr(row.info.name,search))) {
                ImGui::PushID(int(row.ip));
                ImGui::Text("%s   %s   %u/%u",row.info.name,modes[row.info.mode],row.info.count,row.info.capacity);
                if (ImGui::Button("Entrar na partida")) { room.found=row.info; room.Join(row.ip,row.info.room); }
                ImGui::PopID();
            }
        } else ImGui::TextWrapped("Buscando partidas na rede local. Confira o acesso à rede privada nas portas UDP 39715 e 39716.");
        direct();
        return;
    }
    if (!room.host && !room.seen) {
        ImGui::TextWrapped(grid.phase==lan::Running?"Reconectando à prova. Mantenha a sala aberta.":"Esperando o anfitrião. A sala pode estar fechada, cheia ou em corrida.");
        if (room.lostAt) {
            ImGui::Text("Sem resposta há %.1f s",(GetTickCount64()-room.lostAt)*.001);
            if (room.replacement.room) {
                ImGui::TextWrapped("Outra sala neste IP: %s. Entrar encerra a tentativa anterior.",room.replacement.name);
                if (ImGui::Button("Entrar na nova sala") && room.AcceptReplacement(GetTickCount64())) {
                    rewarded=0; roomError=0; return;
                }
            }
        }
        if (room.CanTakeOver(GetTickCount64())) {
            ImGui::TextWrapped("Escolham um novo anfitrião. A prova será cancelada. O percurso e o modo serão mantidos. Os demais devem entrar novamente.");
            if (ImGui::Button("Assumir como anfitrião")) roomError=room.TakeOver(GetTickCount64());
        }
        direct();
        return;
    }
    ImGui::SameLine();
    ImGui::Text("%s   /   %s",modes[grid.mode],grid.phase==lan::Lobby?"Livre":grid.phase==lan::Running?"Em prova":"Resultado");
    if (room.host || room.found.name[0]) ImGui::TextDisabled("Sala   %s",room.host?room.DisplayName():room.found.name);
    if (grid.locked) ImGui::TextDisabled("Sala fechada para novas entradas");
    if (room.host && grid.phase==lan::Lobby && ImGui::CollapsingHeader("Administrar sala")) {
        bool locked=grid.locked!=0;
        if (ImGui::Checkbox("Bloquear novas entradas",&locked)) grid.locked=locked;
        int cap=int(grid.capacity);
        if (grid.mode!=lan::Match && ImGui::SliderInt("Vagas",&cap,2,lan::Seats))
            grid.capacity=std::max(grid.Count(),unsigned(cap));
    }
    if (ImGui::CollapsingHeader("Estatísticas compartilhadas")) {
        ImGui::TextDisabled("Mural de velocidade   /   pilotos presentes");
        std::array<unsigned,lan::Seats> board{0,1,2,3,4,5};
        std::sort(board.begin(),board.end(),[&](unsigned a,unsigned b){
            return grid.stats[a].peak!=grid.stats[b].peak?grid.stats[a].peak>grid.stats[b].peak:a<b;
        });
        for (unsigned i:board) if (grid.pilots[i].car.id) {
            const auto& data=grid.stats[i];
            ImGui::TextWrapped("%u km/h   %s   %u vitórias / %u provas",data.peak,grid.pilots[i].car.name,data.victories,data.races);
        }
    }
    const char* source=currentView==ghost::View::Native?"Matriz do jogo":currentView==ghost::View::Pose?"Pose + FOV do jogo":currentView==ghost::View::Chase?"Estimada pelo carro (~)":"Sem câmera / só radar";
    ImGui::TextDisabled("Câmera   %s",source);
    if (grid.paused) ImGui::Text("Reconexão   /   pausa restante %.1f s",grid.paused*.001);
    std::array<unsigned,lan::Seats> order{0,1,2,3,4,5};
    std::sort(order.begin(),order.end(),[&](unsigned first,unsigned second){
        const auto& left=grid.pilots[first]; const auto& right=grid.pilots[second];
        return left.score!=right.score?left.score>right.score:left.car.xp>right.car.xp;
    });
    if (ImGui::CollapsingHeader("Classificação e XP") && ImGui::BeginTable("campeonato",5,ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchProp)) {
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
            ImGui::TextDisabled("Inclinação %+.1f°   %s%s%s",driver.roll*57.29578f,driver.effects&1?"Drift  ":"",driver.effects&2?"Voo  ":"",driver.effects&4?"Frenagem":"");
            if (driver.id!=room.self.id && (room.host || !index)) {
                const auto& quality=room.quality[index];
                const auto ping=quality.Ping(GetTickCount64());
                const auto& samples=room.motion[index];
                if (samples.interval>0)
                    ImGui::TextDisabled("Intervalo %.0f ms   Variação %.1f ms   Suavização %u ms",
                        samples.interval,samples.jitter,unsigned(samples.duration));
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
        if (room.host) {
            int mode=int(grid.mode);
            const auto oldMode=grid.mode;
            const auto course=grid.route;
            if (ImGui::Combo("Prova",&mode,"Corrida\0Caçada\0Rei da estrada\0Duelo (melhor de três)\0")) grid.mode=mode;
            if (grid.mode==lan::Match && grid.Count()>2) {
                grid.mode=oldMode;
                Notify("Duelo aceita dois pilotos. Reduza a sala antes de trocar.");
            }
            if (grid.mode!=lan::Hunt) RouteEditor(grid.route);
            if (grid.mode!=oldMode || course.count!=grid.route.count || course.gates!=grid.route.gates) {
                grid.Reset(); room.self.ready=0;
            }
            ImGui::TextWrapped("Fique parado na contagem. Quedas de rede pausam o cronômetro por até 15 s por prova.");
            if (!lan::League::Unique(grid)) ImGui::TextWrapped("Para salvar o placar, usem apelidos diferentes. Saia da sala para alterar o apelido.");
            else if (grid.Ready()) {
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
    settings();
}
inline const lan::Point* NextGate() {
    const auto& grid=room.grid;
    const int index=grid.Find(room.self.id);
    if (!room.Active() || index<0 || grid.phase==lan::Results || grid.mode==lan::Hunt || grid.pilots[index].passed>=grid.route.count) return nullptr;
    return &grid.route.gates[grid.pilots[index].passed];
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
inline void DriveRoom(const esp::Snapshot* world,const ghost::Options& options,lan::Tick now,bool visible) {
    currentView=ghost::View::None;
    const esp::Entity* player=nullptr;
    if (world && world->managerIdentity && world->selectionValidated && world->at<=now && now-world->at<250)
        for (const auto& entity:world->entities) if (entity.selected && entity.observedAt && entity.observedAt<=now && now-entity.observedAt<250) {
            if (player) { player=nullptr; break; }
            player=&entity;
        }
    auto& self=room.self;
    snprintf(self.name,sizeof(self.name),"%.15s",LanName());
    self.live=player!=nullptr; self.xp=season.data.xp;
    self.age=player && now>=player->observedAt?unsigned(std::min<lan::Tick>(1000,now-player->observedAt)):1000;
    static lan::Tick last=0;
    static std::uintptr_t vehicle=0;
    self.effects=0;
    if (player) {
        self.pos=player->position;
        snprintf(self.model,sizeof(self.model),"%.31s",player->model.empty()?"Modelo desconhecido":player->model.c_str());
        self.heading=player->forwardValid?player->forward:lan::Point{};
        self.speed=player->speedKmhValid?player->speedKmh:0;
        self.roll=player->roll;
        const auto& motion=run.driving;
        const bool fresh=run.live && run.identity==player->identity && run.at==player->observedAt && motion.valid;
        if (fresh) self.effects=unsigned(motion.drift) | (unsigned(motion.flight>=160)<<1) | (unsigned(motion.measured && motion.braking>=2.f)<<2);
        const auto delta=player->observedAt-last;
        if (vehicle==player->identity && delta<250) {
            const float speed=fresh && motion.oriented?motion.longitudinal:self.speed/3.6f;
            self.wheel=std::fmod(self.wheel+speed*float(delta)/340.f,6.2831853f);
            if (self.wheel<0) self.wheel+=6.2831853f;
        } else self.wheel=0;
        last=player->observedAt; vehicle=player->identity;
    } else {
        last=0; vehicle=0;
    }
    room.Pump(now,lan::RoomPort,shareRoads && loaded && !mapDamaged?&atlas:nullptr);
    if (room.host) league.Restore(room.grid);
    const auto& grid=room.grid;
    const int mine=grid.Find(self.id);
    if (mine<0) return;
    const auto& entry=grid.pilots[mine];
    if (grid.phase==lan::Results && rewarded!=grid.round) {
        rewarded=grid.round;
        profiles.Record(grid,unsigned(mine),Date()); profilesDirty=true;
        const bool recorded=league.Record(grid,room.host);
        if (recorded) leagueDirty=true;
        if ((grid.mode==lan::Match || grid.mode==lan::Circuit) && entry.finish>=0 &&
            std::count_if(grid.pilots.begin(),grid.pilots.end(),[](const auto& row){return row.car.id!=0;})==2) {
            for (const auto& rival:grid.pilots) if (rival.car.id && rival.car.id!=self.id && rival.finish>=0) {
                if (run.book.AddResult(now,Date(),entry.finish,rival.finish,rival.car.name)) run.dirty=true;
            }
        }
        if (entry.rank==1) { season.Award(16,"Conquista   /   Vitória na sala LAN"); Notify("Vitória na sala   +250 XP"); season.data.Earn(250); }
        else Notify("Fim de prova   /   Confira o placar da sala");
        season.dirty=true; Flush(now,true);
        if (!recorded) Notify("Liga não salva. Confira os apelidos e o limite de 32 pilotos.");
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
            const auto& blend=room.motion[index];
            const bool directed=lan::Distance(other.heading,{})>.9f;
            const bool estimated=!directed && blend.id==other.id && blend.headingValid;
            ghost::Motion car;
            const auto pos=profiles.smooth?room.Visual(index,now):other.pos;
            car.Place(pos,directed?other.heading:estimated?blend.heading:lan::Point{0,0,1});
            car.roll=other.roll; car.wheel=other.wheel;
            car.drifting=(other.effects&1)!=0; car.airborne=(other.effects&2)!=0; car.braking=(other.effects&4)!=0;
            ghost::Draw(car,matrix,distance,view==ghost::View::Chase || estimated,directed || estimated,other.name,false,profiles.solid!=0,other.police!=0,other.model);
        }
    }
    if (grid.phase!=lan::Running) {
        if (peer>=0) DriverCard(grid,mine,peer,nearest);
        return;
    }
    char text[120];
    if (!room.host && !room.seen) sprintf_s(text,"RECONECTANDO   /   Aguarde na pista");
    else if (grid.paused) sprintf_s(text,"REDE   /   Pare o carro    %.1f s de pausa",grid.paused*.001);
    else if (grid.elapsed<0) sprintf_s(text,"LARGADA   %d",(999-grid.elapsed)/1000);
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
