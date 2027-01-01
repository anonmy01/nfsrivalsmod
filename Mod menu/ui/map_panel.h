#pragma once
#include "grid_panel.h"

namespace nfsmod::ui::club {
struct MapView {
    lan::Point center{};
    float zoom=1;
    bool follow=true,rotate=false;
};
inline MapView mapView;
inline void Map(const esp::Snapshot* world) {
    auto* viewport=ImGui::GetMainViewport();
    auto& camera=mapView;
    const auto size=viewport->Size;
    const float sidebar=std::min(292.f,size.x*.4f);
    const ImU32 amber=IM_COL32(255,177,82,255),mint=hud::Tint(hud::prefs.accent);
    const ImU32 colors[]={IM_COL32(184,158,255,255),IM_COL32(93,186,255,255),IM_COL32(255,199,89,255),mint};
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(size);
    ImGui::PushFont(hud::regular,size.y<600?14.f:16.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,4.f);
    ImGui::PushStyleColor(ImGuiCol_Button,IM_COL32(31,72,96,255));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,IM_COL32(36,105,128,255));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,IM_COL32(9,22,36,255));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,0);
    ImGui::PushStyleColor(ImGuiCol_WindowBg,IM_COL32(7,16,28,250));
    ImGui::Begin("##mapa",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleColor(); ImGui::PopStyleVar(2);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(16,16));
    ImGui::PushStyleColor(ImGuiCol_ChildBg,IM_COL32(15,32,49,255));
    ImGui::BeginChild("##painel",{sidebar,size.y},ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleColor(); ImGui::PopStyleVar();
    ImGui::PushFont(hud::bold,19.f);
    ImGui::TextColored(hud::prefs.accent,"MAPA   /   EXPLORAÇÃO");
    ImGui::PopFont();
    ImGui::TextDisabled("%zu trechos   ·   %zu locais",atlas.edges.size(),atlas.places.size());
    if (mapFailed || mapDamaged || !loaded) ImGui::TextWrapped("Mapa sem gravação. Confira interface.dat.mapa e o backup.");
    if (atlas.edges.size()>=atlas.MaxEdges) ImGui::TextWrapped("Limite de trechos atingido.");
    if (!run.live) ImGui::TextWrapped("Aguardando posição na pista.");
    ImGui::Spacing();
    if (ImGui::Button("Centralizar")) camera.follow=true;
    ImGui::SameLine();
    if (ImGui::Button(" - ")) camera.zoom=std::max(.125f,camera.zoom/1.4f);
    ImGui::SameLine();
    if (ImGui::Button(" + ")) camera.zoom=std::min(16.f,camera.zoom*1.4f);
    ImGui::SameLine(); ImGui::Text("%.2fx",camera.zoom);
    ImGui::Checkbox("Girar com o carro",&camera.rotate);
    ImGui::TextWrapped("Clique para marcar. Arraste para mover e use a roda para ampliar.");
    ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
    if (ImGui::TreeNode("GPS e exploração")) { GpsControls(); ImGui::TreePop(); }
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(amber),"DESTINO");
    if (run.live && ImGui::Button("Minha posição")) Navigate(run.previous);
    if (marked) {
        if (run.live) ImGui::SameLine();
        if (ImGui::Button("Limpar")) ClearRoute();
    }
    if (marked) {
        if (itinerary.count) ImGui::Text("Parada %u de %u",stopIndex+1,itinerary.count);
        if (run.live && path.empty()) ImGui::TextWrapped("Sem ligação conhecida. PIN a %.0f m em linha reta.",lan::Distance(run.previous,destination));
        if (!path.empty()) {
            float length=lan::Distance(run.previous,path.front())+lan::Distance(path.back(),destination);
            for (size_t index=1;index<path.size();++index) length+=lan::Distance(path[index-1],path[index]);
            ImGui::Text("Rota estimada   %.0f m",length);
        }
        static char label[48]{};
        static int type=0;
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##local","Nome do local",label,sizeof(label));
        ImGui::SetNextItemWidth(-1);
        ImGui::Combo("##categoria",&type,placeTypes,4);
        if (atlas.places.size()>=atlas.MaxPlaces) ImGui::TextDisabled("Limite de locais atingido");
        else if (ImGui::Button("Salvar local",{-1,0})) {
            roads::Favorite place{destination,unsigned(type)};
            snprintf(place.name,sizeof(place.name),"%s",label[0]?label:placeTypes[type]);
            if (place.Valid()) {
                atlas.places.push_back(place); atlas.dirty=true; Flush(GetTickCount64(),true); label[0]=0;
            }
        }
    }
    if (ImGui::TreeNode("Percurso do Arcade")) {
        auto& course=season.data.course;
        ImGui::TextWrapped("%u / 9 paradas, com pelo menos 60 m entre cada uma.",course.count);
        bool changed=false;
        if (marked) {
            auto next=course;
            const bool allowed=next.Add(destination);
            ImGui::BeginDisabled(!allowed);
            if (ImGui::Button("Adicionar destino")) { course=next; changed=true; }
            ImGui::EndDisabled();
        }
        if (course.count) {
            if (ImGui::Button("Navegar")) FollowCourse(course);
            ImGui::SameLine();
            if (ImGui::Button("Desfazer")) { --course.count; changed=true; }
        }
        if (changed) { season.dirty=true; Flush(GetTickCount64(),true); }
        ImGui::TreePop();
    }
    ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
    ImGui::TextColored(hud::prefs.accent,"MEUS LOCAIS");
    if (atlas.places.empty()) ImGui::TextWrapped("Marque oficinas, esconderijos e pontos de encontro na pista.");
    ImGui::BeginChild("##favoritos",{0,std::max(65.f,ImGui::GetContentRegionAvail().y-46)});
    for (int index=0;index<int(atlas.places.size());++index) {
        const auto& place=atlas.places[index];
        ImGui::PushID(index);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(colors[place.type]),"%s",placeTypes[place.type]);
        ImGui::SameLine();
        const bool remove=ImGui::SmallButton("Excluir");
        const auto nameOrigin=ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##ir",false,0,{0,ImGui::GetTextLineHeight()})) {
            Navigate(place.position); camera.center=place.position; camera.follow=false;
        }
        ImGui::GetWindowDrawList()->AddText(nameOrigin,IM_COL32_WHITE,place.name);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Ir para %s",place.name);
        ImGui::Separator(); ImGui::PopID();
        if (remove) {
            atlas.places.erase(atlas.places.begin()+index); atlas.dirty=true; Flush(GetTickCount64(),true); break;
        }
    }
    ImGui::EndChild();
    if (ImGui::Button("Fechar mapa   [M]",{-1,32})) mapOpen=false;
    ImGui::EndChild();
    ImGui::SetCursorPos({sidebar,0});
    const auto origin=ImGui::GetCursorScreenPos();
    const ImVec2 end{origin.x+size.x-sidebar,origin.y+size.y},middle{(origin.x+end.x)*.5f,(origin.y+end.y)*.5f};
    ImGui::InvisibleButton("##navegar",{size.x-sidebar,size.y});
    const auto& input=ImGui::GetIO();
    if (camera.follow && run.live) camera.center=run.previous;
    const float magnitude=std::hypot(mapHeading[0],mapHeading[2]);
    const bool rotate=camera.rotate && run.live && magnitude>.1f;
    const float east=rotate?mapHeading[0]/magnitude:0,north=rotate?mapHeading[2]/magnitude:1;
    float scale=size.y/1600*camera.zoom;
    auto worldPoint=[&](ImVec2 pixel) {
        const float right=(pixel.x-middle.x)/scale,up=(middle.y-pixel.y)/scale;
        return lan::Point{camera.center[0]+right*north+up*east,camera.center[1],camera.center[2]-right*east+up*north};
    };
    if (ImGui::IsItemHovered() && input.MouseWheel) {
        const auto anchor=worldPoint(input.MousePos);
        camera.zoom=std::clamp(camera.zoom*std::pow(1.25f,input.MouseWheel),.125f,16.f);
        scale=size.y/1600*camera.zoom;
        const auto after=worldPoint(input.MousePos);
        for (int axis:{0,2}) camera.center[axis]+=anchor[axis]-after[axis];
        camera.follow=false;
    }
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0)) {
        camera.center=worldPoint({middle.x-input.MouseDelta.x,middle.y-input.MouseDelta.y});
        camera.follow=false;
    }
    if (ImGui::IsItemDeactivated() && ImGui::IsItemHovered() && input.MouseDragMaxDistanceSqr[0]<input.MouseDragThreshold*input.MouseDragThreshold) {
        auto point=worldPoint(input.MousePos);
        const auto nearest=atlas.Nearest(point,true,std::clamp(12/scale,6.f,45.f));
        if (nearest>=0) point=atlas.nodes[nearest].center;
        if (roads::Valid(point)) Navigate(point);
    }
    auto project=[&](const lan::Point& point) {
        const float deltaX=point[0]-camera.center[0],deltaZ=point[2]-camera.center[2];
        return ImVec2(middle.x+(deltaX*north-deltaZ*east)*scale,middle.y-(deltaX*east+deltaZ*north)*scale);
    };
    auto* draw=ImGui::GetWindowDrawList();
    draw->PushClipRect(origin,end,true);
    auto visible=[&](ImVec2 point,float margin) {
        return point.x>=origin.x-margin && point.x<=end.x+margin && point.y>=origin.y-margin && point.y<=end.y+margin;
    };
    const float grid=scale<.2f?1000.f:scale<1?250.f:50.f;
    const float extent=std::hypot(size.x,size.y)/scale;
    for (int axis:{0,2}) {
        auto start=camera.center,finish=camera.center;
        start[2-axis]-=extent; finish[2-axis]+=extent;
        const int count=int(extent/grid)+1;
        for (int index=-count;index<=count;++index) {
            start[axis]=finish[axis]=(std::round(camera.center[axis]/grid)+index)*grid;
            draw->AddLine(project(start),project(finish),IM_COL32(88,138,174,36));
        }
    }
    for (const auto& edge:atlas.edges) {
        const auto point=project(edge.first.Center());
        if (visible(point,12*scale)) draw->AddLine(point,project(edge.second.Center()),IM_COL32(106,137,163,220),4);
    }
    const size_t stride=1+replay.saved.size()/1200;
    for (size_t index=0;index+1<replay.saved.size();index+=stride)
        draw->AddLine(project(replay.saved[index].position),project(replay.saved[std::min(index+stride,replay.saved.size()-1)].position),IM_COL32(189,135,255,185),2);
    for (size_t index=1;index<path.size();++index) {
        const auto point=project(path[index-1]);
        if (visible(point,12*scale)) draw->AddLine(point,project(path[index]),amber,5);
    }
    auto dot=[&](const lan::Point& position,ImU32 color,const char* label) {
        const auto point=project(position);
        if (!visible(point,6)) return;
        draw->AddCircleFilled(point,8,IM_COL32(7,16,28,255));
        draw->AddCircleFilled(point,5,color);
        if (!label[0]) return;
        const float width=ImGui::CalcTextSize(label).x;
        const float left=point.x+width+18<end.x?point.x+10:point.x-width-14;
        draw->AddRectFilled({left-3,point.y-12},{left+width+4,point.y+12},IM_COL32(7,16,28,224),4);
        draw->AddText({left,point.y-ImGui::GetFontSize()*.5f},color,label);
    };
    if (world) for (const auto& car:world->entities) if (!car.selected && (car.role==esp::VehicleRole::Racer || car.role==esp::VehicleRole::Police))
        dot(car.position,hud::Tint(car.role==esp::VehicleRole::Police?hud::prefs.police:hud::prefs.racer),"");
    const auto now=GetTickCount64();
    for (unsigned index=0;index<lan::Seats;++index) if (room.Age(index,now)<250) {
        const auto& car=room.grid.pilots[index].car;
        dot(car.pos,hud::Tint(car.police?hud::prefs.police:hud::prefs.accent),car.name);
    }
    for (const auto& place:atlas.places) dot(place.position,colors[place.type],place.name);
    for (unsigned index=stopIndex+1;index<itinerary.count;++index) {
        char stop[16]; snprintf(stop,sizeof(stop),"%u",index+1);
        dot(itinerary.gates[index],amber,stop);
    }
    if (marked) {
        const auto point=project(destination);
        draw->AddCircle(point,12,amber,24,2);
        dot(destination,amber,"DESTINO");
    }
    if (auto gate=NextGate()) dot(*gate,IM_COL32_WHITE,"PRÓXIMO");
    if (season.trial==arcade::Explore) for (unsigned index=0;index<season.tour.count;++index)
        if (!(season.visited&(1u<<index))) dot(season.tour.gates[index],IM_COL32_WHITE,"?");
    if (run.live) dot(run.previous,IM_COL32_WHITE,"VOCÊ");
    char legend[128];
    snprintf(legend,sizeof(legend),"%s    /    Grade %.0f m    /    %s",rotate?"CARRO":"NORTE XZ",grid,room.Active() && shareRoads?"LAN ativa":"Local");
    draw->AddText({origin.x+22,origin.y+20},mint,legend);
    draw->AddText({origin.x+22,end.y-38},IM_COL32(190,209,225,255),"Cinza   Estradas      Laranja   Rota      Roxo   Volta");
    draw->PopClipRect();
    ImGui::End();
    ImGui::PopStyleColor(3); ImGui::PopStyleVar(); ImGui::PopFont();
}
}
