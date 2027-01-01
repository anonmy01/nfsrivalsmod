#include "panels_esp.h"
#include "hud_settings.h"
#include "../modules/esp_service.h"
#include "../core/esp_math.h"
#include "../core/esp_offsets.h"
#include "../core/vehicle_list.h"
#include "../core/radar.h"
#include "../core/vehicle_display_cache.h"
#include "../core/vehicle_session.h"
#include "../core/vehicle_records.h"
#include "../core/log.h"
#ifdef NFSMOD_LAN
#include "../modules/lan_race.h"
#include "hud_editor.h"
#include "lan_ghost.h"
#include "arcade_panel.h"
#include "grid_panel.h"
#include "map_panel.h"
#endif
#include <windows.h>
#include <imgui.h>
#include <memory>
#include <array>
#include <cstdio>
#include <algorithm>
#include <vector>
#include <cfloat>
#include <cmath>
#include <string>

namespace nfsmod::ui {
namespace {
#ifdef NFSMOD_LAN
ghost::Options ghostOptions;
constexpr ImU32 peerTint = IM_COL32(42,238,222,255);
constexpr ImU32 goalTint = IM_COL32(255,136,65,255);
#endif
bool enabled=false,previousF6=false,previousF7=false;
bool gameFocused=false;
bool& listVisible=hud::prefs.list;
int& listLimit=hud::prefs.rows;
std::shared_ptr<const esp::Snapshot> latest;
esp::VehicleDisplayCache displayCache;
const esp::Snapshot* display=nullptr;
bool &radarVisible=hud::prefs.radar,&healthVisible=hud::prefs.health;
float& radarRangeMeters=hud::prefs.range;
const esp::Entity* SelectedVehicle(bool fresh) {
    if (!fresh || !gameFocused || !display || !display->selectionValidated) return nullptr;
    const auto now=GetTickCount64();
    for (const auto& entity:display->entities)
        if (entity.selected && entity.observedAt && now>=entity.observedAt &&
            now-entity.observedAt<250) return &entity;
    return nullptr;
}
const char* RoleName(esp::VehicleRole role) {
    switch (role) {
    case esp::VehicleRole::Police: return "Polícia";
    case esp::VehicleRole::Racer: return "Corredor";
    default: return "Veículo";
    }
}
ImVec4 RoleColor(esp::VehicleRole role) {
    switch (role) {
    case esp::VehicleRole::Police: return hud::prefs.police;
    case esp::VehicleRole::Racer: return hud::prefs.racer;
    default: return ImVec4(.78f,.80f,.84f,1.f);
    }
}
std::string DisplayModel(const esp::Entity& entity) {
    std::string model=entity.model.empty()?"Modelo não identificado":entity.model;
    if (model.rfind("Car_",0)==0) model.erase(0,4);
    std::replace(model.begin(),model.end(),'_',' ');
    return model;
}
bool IsHudVehicle(const esp::Entity& entity) {
    // Traffic remains part of the validated snapshot, but is intentionally not
    // presented as a nearby target in the list or radar.
    return entity.role!=esp::VehicleRole::Traffic;
}
std::vector<esp::VehicleListRow> HudRows(const esp::Snapshot& snapshot) {
    auto rows=esp::NearbyVehicles(snapshot,esp::off::PositionMetersPerUnit);
    rows.erase(std::remove_if(rows.begin(),rows.end(),[](const auto& row) {
        return !IsHudVehicle(*row.entity);
    }),rows.end());
    return rows;
}
void DrawVehicleList(bool fresh) {
    if (!listVisible || !SelectedVehicle(fresh)) return;
    const auto rows=HudRows(*display);
    if (rows.empty()) return;

    const int count=(std::min)(listLimit,static_cast<int>(rows.size()));
    if (count<1) return;
    const auto box=hud::Bounds(hud::Vehicles,count);
    const float fontSize=16*box.scale,line=24*box.scale;
    const float right=box.pos.x+box.size.x-10*box.scale;
    const float speedEnd=right-(healthVisible?3.5f*fontSize:0.f);
    const float distanceEnd=speedEnd-5.5f*fontSize;
    const float modelEnd=distanceEnd-4.5f*fontSize;
    const float left=modelEnd-11.5f*fontSize;
    const float modelStart=left+5.f*fontSize;
    float top=box.pos.y+6*box.scale;
    auto* draw=ImGui::GetBackgroundDrawList();
    auto* font=ImGui::GetFont();
    const ImU32 white=IM_COL32(255,255,255,255);
    const ImU32 muted=IM_COL32(194,204,218,255);
    auto textWidth=[&](const char* text) { return font->CalcTextSizeA(fontSize,FLT_MAX,0.f,text).x; };
    auto aligned=[&](float end,ImU32 color,const char* text) {
        draw->AddText(font,fontSize,ImVec2(end-textWidth(text),top),color,text);
    };
    draw->AddRectFilled(box.pos,{box.pos.x+box.size.x,box.pos.y+box.size.y},hud::Background(),6.f);
    draw->AddText(font,fontSize,ImVec2(left,top),hud::Tint(hud::prefs.accent),"VEÍCULOS PRÓXIMOS");
    char label[48];
    sprintf_s(label,"%d de %zu",count,rows.size());
    aligned(speedEnd,muted,label);
    if (healthVisible) aligned(right,muted,"HP");
    for (int index=0;index<count;++index) {
        top+=line;
        const auto& row=rows[index];
        const auto& entity=*row.entity;
        const auto tint=ImGui::ColorConvertFloat4ToU32(RoleColor(entity.role));
        draw->AddText(font,fontSize,ImVec2(left,top),tint,RoleName(entity.role));
        std::string model=entity.model.empty()?"#"+std::to_string(entity.slot):DisplayModel(entity);
        if (textWidth(model.c_str())>modelEnd-modelStart) {
            const char* end=nullptr;
            font->CalcTextSizeA(fontSize,modelEnd-modelStart-textWidth("..."),0.f,model.c_str(),nullptr,&end);
            model.resize(end-model.c_str());
            model+="...";
        }
        draw->AddText(font,fontSize,ImVec2(modelStart,top),white,model.c_str());
        if (row.distanceMeters<1000.) sprintf_s(label,"%.0f m",row.distanceMeters);
        else sprintf_s(label,"%.1f km",row.distanceMeters/1000.);
        aligned(distanceEnd,white,label);
        if (entity.speedKmhValid) sprintf_s(label,"%.0f km/h",entity.speedKmh);
        aligned(speedEnd,muted,entity.speedKmhValid?label:"--");
        if (!healthVisible) continue;
        if (!entity.healthCandidateValid) {
            aligned(right,muted,"--");
            continue;
        }
        const float fraction=entity.healthCandidate/entity.healthMaximumCandidate;
        const float barWidth=fontSize*2.6f;
        const float middle=top+fontSize*.5f;
        const ImVec2 start(right-barWidth,middle-2.5f);
        draw->AddRectFilled(start,ImVec2(right,middle+2.5f),IM_COL32(255,255,255,55),2.f);
        if (fraction>0.f) draw->AddRectFilled(start,ImVec2(start.x+barWidth*fraction,middle+2.5f),
            fraction<.3f?IM_COL32(255,110,110,255):IM_COL32(110,235,154,255),2.f);
    }
}
void DrawVehicleDetails() {
    const auto* snapshot=CurrentVehicleSnapshot();
    const auto now=GetTickCount64();
    if (!gameFocused || !snapshot || !snapshot->managerIdentity || now<snapshot->at || now-snapshot->at>=250) {
        ImGui::TextDisabled("Aguardando leitura atual do jogo.");
        return;
    }
    const auto rows=HudRows(*snapshot);
    if (rows.empty()) {
        ImGui::TextDisabled("Nenhum veículo próximo identificado.");
        return;
    }
    const float tableHeight=ImGui::GetTextLineHeightWithSpacing()*10.f;
    const auto tableFlags=ImGuiTableFlags_RowBg|ImGuiTableFlags_BordersInnerV|
        ImGuiTableFlags_BordersOuter|ImGuiTableFlags_ScrollY|ImGuiTableFlags_SizingStretchProp;
    if (ImGui::BeginTable("nearby_vehicle_table",5,tableFlags,ImVec2(0,tableHeight))) {
        ImGui::TableSetupColumn("#",ImGuiTableColumnFlags_WidthFixed,34.f);
        ImGui::TableSetupColumn("TIPO / MODELO",ImGuiTableColumnFlags_WidthStretch,2.6f);
        ImGui::TableSetupColumn("DISTÂNCIA",ImGuiTableColumnFlags_WidthStretch,1.0f);
        ImGui::TableSetupColumn("VELOCIDADE",ImGuiTableColumnFlags_WidthStretch,1.15f);
        ImGui::TableSetupColumn("HP",ImGuiTableColumnFlags_WidthStretch,1.15f);
        ImGui::TableHeadersRow();
        for (const auto& row:rows) {
            const auto& entity=*row.entity;
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%u",entity.slot);
            ImGui::TableSetColumnIndex(1);
            ImGui::TextColored(RoleColor(entity.role),"%s",RoleName(entity.role));
            ImGui::SameLine();
            ImGui::TextUnformatted(DisplayModel(entity).c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%.1f m",row.distanceMeters);
            ImGui::TableSetColumnIndex(3);
            if (entity.speedKmhValid) ImGui::Text("%.0f km/h",entity.speedKmh);
            else ImGui::TextDisabled("N/D");
            ImGui::TableSetColumnIndex(4);
            if (healthVisible && entity.healthCandidateValid) {
                const float fraction=entity.healthCandidate/entity.healthMaximumCandidate;
                ImGui::Text("%.0f/%.0f HP",entity.healthCandidate,entity.healthMaximumCandidate);
                ImGui::ProgressBar(fraction,ImVec2(-FLT_MIN,4.f),"");
            } else {
                ImGui::TextDisabled("N/D");
            }
        }
        ImGui::EndTable();
    }
}
void DrawRadarAndSelected(bool fresh,std::uint64_t now=GetTickCount64()) {
    static radar::Compass compass;
    static radar::Motion motion;
    static std::array<radar::Trail,esp::off::MaxSlots> history{};
#ifdef NFSMOD_LAN
    static std::array<radar::Trail,lan::Seats> pilotTrails{};
    static std::array<arcade::Turn,esp::off::MaxSlots> turns{};
    static arcade::Turn ownTurn;
#endif
    const auto* selected=SelectedVehicle(fresh);
    if (!radarVisible || !selected) { compass={}; motion={}; return; }
    const auto& prefs=hud::prefs;
    const auto target=compass.Resolve(*display,*selected,prefs.orientation,prefs.mirror);
    if (motion.Update(*display,*selected,target,prefs.range,prefs.zoom,prefs.smooth,now)) {
        history.fill({});
#ifdef NFSMOD_LAN
        turns.fill({}); ownTurn={}; pilotTrails.fill({});
#endif
    }
#ifdef NFSMOD_LAN
    const float ownRate=club::guidance?ownTurn.Observe(*selected):0;
#endif
    const auto& frame=motion.view;
    const auto box=hud::Bounds(hud::Radar);
    const float scale=box.scale;
    auto* draw=ImGui::GetForegroundDrawList();
    auto at=[&](float horizontal,float vertical) { return ImVec2(box.pos.x+horizontal*scale,box.pos.y+vertical*scale); };
    auto shift=[&](ImVec2 point,float horizontal,float vertical) {
        return ImVec2(point.x+horizontal*scale,point.y+vertical*scale);
    };
    auto offset=[&](ImVec2 point,radar::Vector direction,float length) {
        return shift(point,length*direction.right,-length*direction.ahead);
    };
    const auto center=at(110,119);
    const ImU32 white=IM_COL32(248,251,255,255),muted=IM_COL32(188,204,221,255),ink=IM_COL32(4,10,18,255);
    const ImU32 accent=hud::Tint(prefs.accent);
    const auto end=ImVec2(box.pos.x+box.size.x,box.pos.y+box.size.y);
    draw->PushClipRect(box.pos,end,true);
    draw->AddRectFilled(box.pos,end,hud::Background(),10*scale);
    draw->AddRect(box.pos,end,hud::Tint(prefs.accent,.27f),10*scale);
    ImGui::PushFont(hud::bold,14*scale);
    auto rightText=[&](float vertical,ImU32 tint,const char* text) {
        auto point=at(209,vertical);
        point.x-=ImGui::CalcTextSize(text).x;
        draw->AddText(point,tint,text);
    };
    const char* title=frame.mode==1?"CARRO":frame.mode==2?"CÂMERA":"FIXO XZ";
    draw->AddText(at(11,7),accent,title);
    char label[64];
    sprintf_s(label,"%s%.0f m",prefs.zoom?"AUTO  ":"",motion.range);
    rightText(7,white,label);
    constexpr float radius=88;
    draw->AddCircleFilled(center,radius*scale,IM_COL32(3,12,25,75),80);
    static const auto ticks=[] {
        std::array<radar::Vector,36> axes{};
        for (int tick=0;tick<36;++tick) {
            const float angle=tick*3.14159265f/18;
            axes[tick]={std::sin(angle),std::cos(angle)};
        }
        return axes;
    }();
    for (int tick=0;tick<36;++tick) {
        const auto axis=ticks[tick];
        draw->AddLine(offset(center,axis,90),offset(center,axis,tick%9?93.f:96.f),tick%9?IM_COL32(157,186,215,125):accent,scale*1.6f);
    }
    draw->AddCircle(center,radius*scale,IM_COL32(162,194,225,150),80,scale);
    draw->AddCircle(center,radius*.5f*scale,IM_COL32(161,183,206,90),56,scale);
    const ImU32 grid=IM_COL32(162,188,215,65);
    draw->AddLine(at(22,119),at(198,119),grid);
    draw->AddLine(at(110,31),at(110,207),grid);
    radar::Vector nose{};
    const bool directed=selected->forwardValid && radar::Direction(selected->forward,nose);
    if (directed) {
        nose=frame.Rotate(nose);
        const radar::Vector side{nose.ahead,-nose.right};
        const auto farPoint=offset(center,nose,76);
        draw->AddTriangleFilled(center,offset(farPoint,side,-39),offset(farPoint,side,39),hud::Tint(prefs.accent,.105f));
    }
    using Role=esp::VehicleRole;
    auto symbol=[&](ImVec2 point,Role role,ImU32 color,float size) {
        if (role==Role::Police) {
            const ImVec2 shield[]={shift(point,-size,-size*.75f),shift(point,0,-size),shift(point,size,-size*.75f),
                shift(point,size,size*.3f),shift(point,0,size*1.15f),shift(point,-size,size*.3f)};
            draw->AddConvexPolyFilled(shield,6,color);
            draw->AddLine(shift(point,-size*.58f,-size*.23f),shift(point,size*.58f,-size*.23f),ink,1.6f*scale);
        } else if (role==Role::Racer) {
            draw->AddQuadFilled(shift(point,0,-size*1.2f),shift(point,size*1.15f,0),shift(point,0,size*1.2f),shift(point,-size*1.15f,0),color);
        } else draw->AddCircleFilled(point,size*.75f*scale,color,16);
    };
    auto arrow=[&](ImVec2 point,const radar::Contact& contact,ImU32 color) {
        if (!contact.outside) return;
        const auto axis=contact.bearing;
        const radar::Vector across{axis.ahead,-axis.right};
        const auto base=offset(point,axis,8);
        draw->AddTriangleFilled(offset(point,axis,14),offset(base,across,4),offset(base,across,-4),color);
    };
    const char* warning=nullptr;
    bool collision=false;
#ifdef NFSMOD_LAN
    if (club::guidance) {
        auto segment=[&](const auto& first,const auto& second,ImU32 color,float width) {
            radar::Contact start,end;
            if (std::abs(first[0]-selected->position[0])>motion.range || std::abs(first[2]-selected->position[2])>motion.range) return;
            if (radar::Project(frame,selected->position,first,motion.range,prefs.expandNear,false,start) &&
                radar::Project(frame,selected->position,second,motion.range,prefs.expandNear,false,end))
                draw->AddLine(offset(center,start.bearing,start.radius*80),offset(center,end.bearing,end.radius*80),color,width*scale);
        };
        for (const auto& edge:club::atlas.edges) segment(edge.first.Center(),edge.second.Center(),IM_COL32(131,166,202,118),3);
        for (size_t index=1;index<club::path.size();++index) segment(club::path[index-1],club::path[index],goalTint,4);
    }
#endif
    float nearestRear=101;
    auto track=[&](radar::Trail& trail,std::uintptr_t identity,const radar::World& position,std::uint64_t stamp,
                   const radar::Contact& contact,ImU32 color,const char* name) {
        if ((!prefs.trails && !prefs.rear) || contact.outside || !stamp || now<stamp || now-stamp>=250) return;
        trail.Observe(identity,position,contact.meters,stamp);
        if (prefs.rear && contact.meters<nearestRear && trail.Closing(*selected,now)) {
            nearestRear=contact.meters;
            warning=name;
        }
        if (!prefs.trails) return;
        auto last=offset(center,contact.bearing,contact.radius*80);
        for (int index=0;index<trail.count;++index) {
            const auto& sample=trail.samples[index];
            radar::Contact past;
            if (now-sample.at>650 || !radar::Project(frame,selected->position,sample.position,motion.range,prefs.expandNear,false,past)) break;
            const auto point=offset(center,past.bearing,past.radius*80);
            draw->AddLine(last,point,(color&~IM_COL32_A_MASK)|IM_COL32(0,0,0,200-28*index),scale*2.5f);
            last=point;
        }
    };
    struct Marker { const esp::Entity* vehicle; radar::Contact contact; };
    static std::vector<Marker> markers;
    markers.clear();
    for (const auto& other:display->entities) {
        if (other.selected || !IsHudVehicle(other)) continue;
        if ((other.role==Role::Police && !prefs.radarPolice) ||
            (other.role==Role::Racer && !prefs.radarRacers) ||
            (other.role==Role::Unknown && !prefs.radarOthers)) continue;
        radar::Contact contact;
        if (radar::Project(frame,selected->position,other.position,motion.range,prefs.expandNear,prefs.edge,contact)) {
            if (other.slot<esp::off::MaxSlots) track(history[other.slot],other.identity,other.position,other.observedAt,
                contact,hud::Tint(RoleColor(other.role)),RoleName(other.role));
            markers.push_back({&other,contact});
        }
    }
    std::sort(markers.begin(),markers.end(),[](const Marker& first,const Marker& second) {
        if (first.contact.meters==second.contact.meters) return first.vehicle->slot<second.vehicle->slot;
        return first.contact.meters<second.contact.meters;
    });
    struct Group { int count=0; const Marker* nearest=nullptr; } police,racers,others;
    auto group=[&](Role role)->Group& {return role==Role::Police?police:role==Role::Racer?racers:others;};
    for (const auto& marker:markers) {
        auto& category=group(marker.vehicle->role);
        if (!category.nearest) category.nearest=&marker;
        ++category.count;
    }
    static std::vector<ImVec2> occupied;
    occupied.clear();
    auto place=[&](const radar::Contact& contact) {
        auto bearing=contact.bearing;
        if (!bearing.right && !bearing.ahead) bearing={0,-1};
        const float distance=contact.outside?91.f:std::max(20.f,contact.radius*80);
        const auto anchor=offset(center,bearing,distance);
        for (int attempt=0;attempt<=6;++attempt) {
            const bool radial=!contact.outside && attempt>0 && attempt<=2;
            const float adjusted=distance+(radial?(attempt==1?17.f:-17.f):0.f);
            if (adjusted<20 || (!contact.outside && adjusted>80)) continue;
            const int step=contact.outside?attempt:std::max(0,attempt-2);
            const float angle=(step%2?1:-1)*((step+1)/2)*17.f/distance;
            const float cosine=std::cos(angle),sine=std::sin(angle);
            const radar::Vector rotated{bearing.right*cosine-bearing.ahead*sine,bearing.ahead*cosine+bearing.right*sine};
            const auto point=offset(center,rotated,adjusted);
            if (std::any_of(occupied.begin(),occupied.end(),[&](ImVec2 other) {
                const float horizontal=point.x-other.x,vertical=point.y-other.y;
                return horizontal*horizontal+vertical*vertical<225*scale*scale;
            })) continue;
            if (attempt) draw->AddLine(anchor,point,IM_COL32(210,227,246,140),scale);
            occupied.push_back(point);
            return point;
        }
        return anchor;
    };
    static std::vector<ImVec2> points;
    points.clear();
    for (const auto& marker:markers) points.push_back(place(marker.contact));
    for (auto index=markers.size();index>0;--index) {
        const auto& marker=markers[index-1];
        const auto& vehicle=*marker.vehicle;
        const auto role=vehicle.role;
        const auto color=hud::Tint(RoleColor(role));
        const bool nearest=role!=Role::Unknown && group(role).nearest==&marker;
        const auto point=points[index-1];
#ifdef NFSMOD_LAN
        if (club::guidance && !marker.contact.outside) {
            const float height=vehicle.position[1]-selected->position[1];
            if (std::abs(height)>5) {
                char altitude[24]; sprintf_s(altitude,"%+.0fm",height);
                draw->AddText(shift(point,6,-13),white,altitude);
            }
            if (arcade::Predictable(vehicle) && arcade::Predictable(*selected) && now>=vehicle.observedAt && now-vehicle.observedAt<250 &&
                now>=selected->observedAt && now-selected->observedAt<250) {
                arcade::Forecast future{};
                const float rate=vehicle.slot<turns.size()?turns[vehicle.slot].Observe(vehicle):0;
                const bool risk=arcade::Collision(*selected,vehicle,future,ownRate,rate);
                auto start=point;
                for (const auto& position:future) {
                    radar::Contact next;
                    if (!radar::Project(frame,selected->position,position,motion.range,prefs.expandNear,true,next)) break;
                    const auto end=offset(center,next.bearing,next.radius*80);
                    draw->AddLine(start,end,risk?IM_COL32(255,80,52,255):hud::Tint(RoleColor(role),.38f),scale*1.7f);
                    start=end;
                    if (next.outside) break;
                }
                if (risk) { collision=true; draw->AddCircle(point,10*scale,IM_COL32(255,91,62,255),20,2*scale); }
            }
        }
#endif
        radar::Vector direction;
        if (!marker.contact.outside && vehicle.forwardValid && radar::Direction(vehicle.forward,direction)) {
            const auto tip=offset(point,frame.Rotate(direction),12);
            draw->AddLine(point,tip,ink,4.5f*scale);
            draw->AddLine(point,tip,color,2.4f*scale);
        }
        draw->AddCircleFilled(point,7*scale,ink,20);
        if (nearest) draw->AddCircle(point,7.6f*scale,white,24,1.25f*scale);
        symbol(point,role,color,5.3f);
        arrow(point,marker.contact,color);
    }
#ifdef NFSMOD_LAN
    {
        auto marker=[&](const lan::Point& position,ImU32 tint,const char* text,bool pilot,unsigned slot=0) {
            radar::Contact contact;
            if (!radar::Project(frame,selected->position,position,motion.range,prefs.expandNear,true,contact)) return;
            if (pilot) {
                const auto& car=club::room.grid.pilots[slot].car;
                track(pilotTrails[slot],car.id,position,now-club::room.Age(slot,now),contact,tint,car.name);
            }
            const auto point=place(contact);
            arrow(point,contact,tint);
            draw->AddCircleFilled(point,6*scale,ink);
            draw->AddCircle(point,5*scale,tint,16,2*scale);
            if (pilot) draw->AddCircleFilled(point,2*scale,tint);
            const auto start=shift(point,point.x>center.x?-35.f:8.f,-8);
            draw->AddRectFilled(start,shift(start,ImGui::CalcTextSize(text).x/scale+3,16),ink,3*scale);
            draw->AddText(shift(start,1,0),tint,text);
        };
        for (unsigned slot=0;slot<lan::Seats;++slot) {
            if (club::room.Age(slot,now)>=250) { pilotTrails[slot]={}; continue; }
            const auto& row=club::room.grid.pilots[slot];
            char nick[18]; sprintf_s(nick,"%.6s",row.car.name);
            marker(club::profiles.smooth?club::room.Visual(slot,now):row.car.pos,row.car.police?hud::Tint(prefs.police):peerTint,nick,true,slot);
        }
        if (const auto* gate=club::NextGate()) marker(*gate,goalTint,"CP",false);
        if (club::showServices) for (unsigned type:{1u,2u}) {
            const auto* poi=club::atlas.Closest(selected->position,type);
            if (poi && lan::Distance(selected->position,poi->position)<=motion.range &&
                (!club::marked || lan::Distance(club::destination,poi->position)>15))
                marker(poi->position,type==1?accent:IM_COL32(240,196,70,255),type==1?"ESC":"OFI",false);
        }
        if (club::marked) marker(club::destination,goalTint,"PIN",false);
        if (club::season.trial==arcade::Explore) for (unsigned index=0;index<club::season.tour.count;++index)
            if (!(club::season.visited&(1u<<index))) marker(club::season.tour.gates[index],goalTint,"?",false);
        if (club::replay.playing && club::replay.section<club::replay.sections)
            marker(club::replay.saved[club::replay.Gate(club::replay.section+1)].position,IM_COL32(207,150,255,255),"CP",false);
        if (club::replay.playing || club::replay.waiting)
            marker(club::replay.waiting?club::replay.saved.front().position:club::replay.current.position,IM_COL32(207,150,255,255),"EU",false);
    }
#endif
    draw->AddCircleFilled(center,11*scale,ink,24);
    if (directed) {
        const auto tail=offset(center,nose,-7);
        const radar::Vector side{nose.ahead,-nose.right};
        draw->AddTriangleFilled(offset(center,nose,11),offset(tail,side,7),offset(tail,side,-7),white);
        draw->AddTriangleFilled(offset(center,nose,-3),offset(tail,side,7),offset(tail,side,-7),ink);
    } else draw->AddCircle(center,6*scale,white,20,2*scale);
    if (others.count) {
        sprintf_s(label,"+%d ?",others.count);
        draw->AddText(at(76,7),muted,label);
    }
    auto summary=[&](float vertical,Role role,bool active) {
        const auto& category=group(role);
        const auto color=active?hud::Tint(RoleColor(role)):muted;
        symbol(at(17,vertical+8),role,color,5);
        sprintf_s(label,"%s  %d",RoleName(role),category.count);
        const float modelStart=at(30,vertical).x+ImGui::CalcTextSize(label).x+8*scale;
        draw->AddText(at(30,vertical),color,label);
        if (!active) sprintf_s(label,"Oculto");
        else if (!category.nearest) sprintf_s(label,"--");
        else {
            const auto& nearest=*category.nearest;
            if (nearest.contact.meters<1000) sprintf_s(label,"%.0f m",nearest.contact.meters);
            else sprintf_s(label,"%.1f km",nearest.contact.meters/1000.f);
            const auto& vehicle=*nearest.vehicle;
            std::string model=vehicle.model.empty()?"#"+std::to_string(vehicle.slot):DisplayModel(vehicle);
            const float space=at(203,vertical).x-ImGui::CalcTextSize(label).x-modelStart;
            if (space>ImGui::CalcTextSize("...").x) {
                if (ImGui::CalcTextSize(model.c_str()).x>space) {
                    const char* cutoff=nullptr;
                    ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize(),space-ImGui::CalcTextSize("...").x,0,model.c_str(),nullptr,&cutoff);
                    model.resize(cutoff-model.c_str());
                    model+="...";
                }
                draw->AddText({modelStart,at(30,vertical).y},muted,model.c_str());
            }
        }
        rightText(vertical,white,label);
    };
    summary(220,Role::Police,prefs.radarPolice);
    summary(242,Role::Racer,prefs.radarRacers);
    draw->AddLine(at(11,266),at(209,266),grid);
    if (collision) {
        draw->AddRectFilled(at(6,270),at(214,298),IM_COL32(172,54,30,235),5*scale);
        draw->AddText(at(12,276),white,"RISCO DE COLISÃO");
    } else if (warning) {
        draw->AddRectFilled(at(6,270),at(214,298),IM_COL32(143,45,23,225),5*scale);
        sprintf_s(label,"!  ATRÁS    %s",warning);
        draw->AddText(at(12,276),white,label);
        sprintf_s(label,"%.0f m",nearestRear);
        rightText(276,white,label);
#ifdef NFSMOD_LAN
    } else if (club::marked && club::guidance && club::run.live) {
        draw->AddText(at(11,274),accent,roads::Direction(club::run.previous,club::mapHeading,club::destination,club::path,prefs.mirror));
        sprintf_s(label,"%.0f m",lan::Distance(club::run.previous,club::destination));
        rightText(274,white,label);
#endif
    } else {
        if (selected->speedKmhValid) sprintf_s(label,"%.0f km/h",selected->speedKmh);
        else sprintf_s(label,"-- km/h");
        draw->AddText(at(11,274),muted,label);
        if (healthVisible && selected->healthCandidateValid) {
            sprintf_s(label,"%.0f/%.0f HP",selected->healthCandidate,selected->healthMaximumCandidate);
            rightText(274,muted,label);
        }
    }
    draw->PopClipRect();
    ImGui::PopFont();
}
}
#ifdef NFSMOD_LAN
bool LanActive() { return club::room.Active(); }
void DrawArcade() { club::Panel(); }
void DrawMapControls() {
    ImGui::Text("%zu trechos    ·    %zu locais",club::atlas.edges.size(),club::atlas.places.size());
    if (hud::Primary("Abrir mapa   [M]",-1)) { club::mapOpen=true; hud::closeMenu=true; }
    ImGui::Checkbox("Traçado, desnível e risco de colisão",&club::guidance);
    if (ImGui::TreeNode("GPS e exploração")) { club::GpsControls(); ImGui::TreePop(); }
    if (club::run.live && ImGui::Button("Marcar posição atual")) club::Navigate(club::run.previous);
    if (club::marked && ImGui::Button("Remover destino")) club::ClearRoute();
    ImGui::Separator();
    club::RouteEditor(club::season.data.course);
}
void DrawLanControls() { club::RoomMenu(ghostOptions); }
#endif
void DrawEspControls() {
    ImGui::SetNextItemOpen(true,ImGuiCond_Once);
    if (!ImGui::CollapsingHeader("Veículos e radar")) return;
    ImGui::Checkbox("Lista de proximidade",&listVisible);
    if (listVisible) ImGui::SliderInt("Linhas no HUD",&listLimit,1,10,"%d",ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::TreeNode("Lista completa por distância")) {
        DrawVehicleDetails();
        ImGui::TreePop();
    }
    ImGui::Checkbox("Mostrar HP e barra",&healthVisible);
    ImGui::Separator();
    ImGui::Checkbox("Mostrar radar",&radarVisible);
#ifdef NFSMOD_LAN
    ImGui::Checkbox("Traçado, desnível e risco de colisão",&club::guidance);
    ImGui::Checkbox("Mapa ampliado ao fechar o menu (tecla M)",&club::mapOpen);
    if (club::run.live && ImGui::Button("Marcar posição atual")) club::Navigate(club::run.previous);
    if (club::marked && ImGui::Button("Remover destino")) club::ClearRoute();
#endif
    if (radarVisible) {
        auto& prefs=hud::prefs;
        ImGui::Combo("Orientação",&prefs.orientation,"Mapa fixo (XZ)\0Frente do carro\0Câmera\0");
        ImGui::SliderFloat("Alcance base",&radarRangeMeters,100.f,3000.f,"%.0f m",ImGuiSliderFlags_AlwaysClamp);
        ImGui::Checkbox("Zoom por velocidade",&prefs.zoom);
        ImGui::Checkbox("Rotação suave",&prefs.smooth);
        ImGui::Checkbox("Rastros curtos",&prefs.trails);
        ImGui::Checkbox("Avisar quando se aproximarem por trás",&prefs.rear);
        ImGui::Checkbox("Polícia",&prefs.radarPolice); ImGui::SameLine();
        ImGui::Checkbox("Corredores",&prefs.radarRacers); ImGui::SameLine();
        ImGui::Checkbox("Outros",&prefs.radarOthers);
        ImGui::Checkbox("Ampliar distâncias próximas",&prefs.expandNear);
        ImGui::Checkbox("Indicar veículos fora do alcance na borda",&prefs.edge);
        ImGui::Checkbox("Inverter esquerda e direita",&prefs.mirror);
        ImGui::TextWrapped("O traço indica a frente de cada carro. O contorno branco destaca o mais próximo de cada grupo. A distância considera o plano horizontal.");
        ImGui::TextWrapped("Sem câmera, o radar acompanha o carro. Sem direção válida, usa o mapa fixo. Outros inclui veículos sem categoria confirmada. O tráfego fica oculto.");
    }
    ImGui::Separator();
}
esp::VehicleSessionTelemetry& VehicleSession() {
    static esp::VehicleSessionTelemetry session;
    return session;
}
// PATCH 15.30: persistent best results per vehicle model, stored beside the
// career file. Loaded once on first use; Observe feeds the live session and
// SaveRecords writes the whole table back with the same .bak recovery as the
// other stores.
esp::VehicleRecords& Records() {
    static esp::VehicleRecords records;
    static const bool loaded=[] {
        hud::Store::Restore(hud::store.path+L".recordes",records);
        return true;
    }();
    (void)loaded;
    return records;
}
bool SaveRecords() {
    return hud::Store::WriteBytes(hud::store.path+L".recordes",&Records(),sizeof(Records()));
}
const esp::Snapshot* CurrentVehicleSnapshot() {
    return latest.get();
}
void UpdateEspToggle(bool focused, bool positionDemand, bool visible, bool allowToggle) {
#ifdef NFSMOD_LAN
    static bool previousMap=false;
    const bool keyMap=(GetAsyncKeyState('M')&0x8000)!=0;
    if (!focused || !visible) club::mapOpen=false;
    if (allowToggle && keyMap && !previousMap && (!ImGui::GetCurrentContext() || !ImGui::GetIO().WantTextInput)) club::mapOpen=!club::mapOpen;
    previousMap=keyMap;
#endif
    gameFocused=focused;
    const bool listDown=(GetAsyncKeyState(VK_F1+hud::prefs.shortcuts[1]-1)&0x8000)!=0;
    if (allowToggle && listDown && !previousF6) {
        listVisible=!listVisible;
        latest.reset();
        log::Info("[esp-live] F6 lista %s",listVisible?"ON":"OFF");
    }
    previousF6=listDown;
    const bool down=(GetAsyncKeyState(VK_F1+hud::prefs.shortcuts[2]-1)&0x8000)!=0;
    if (allowToggle && down && !previousF7) {
        enabled=!enabled;
        latest.reset();
        log::Info("[esp-live] F7 %s",enabled?"ON":"OFF");
    }
    previousF7=down;
    bool demand=visible && (enabled || listVisible || radarVisible || positionDemand);
#ifdef NFSMOD_TELEMETRY
    demand=true;
#endif
#ifdef NFSMOD_LAN
    demand=demand || LanActive() || club::mapOpen;
#endif
    esp::Heartbeat(focused && demand);
    if (focused && demand) {
        if (auto snapshot=esp::TrySnapshot()) latest=std::move(snapshot);
    } else latest.reset();
    if (latest) {
        VehicleSession().Update(*latest,GetTickCount64());
        // PATCH 15.30: persist all-time bests for the selected model. The
        // session already restricts itself to the validated selection; the
        // write is throttled like the career save.
        const esp::Entity* selectedVehicle=nullptr;
        if (latest->selectionValidated && latest->managerIdentity)
            for (const auto& entity:latest->entities)
                if (entity.selected && !entity.model.empty()) { selectedVehicle=&entity; break; }
        static bool recordsDirty=false;
        static std::uint64_t recordsSaveAt=0;
        if (selectedVehicle && Records().Observe(selectedVehicle->model.c_str(),VehicleSession()))
            recordsDirty=true;
        if (recordsDirty) {
            const auto now=GetTickCount64();
            if (now>=recordsSaveAt) {
                recordsDirty=!SaveRecords();
                recordsSaveAt=now+15000;
            }
        }
    } else VehicleSession().MarkUnavailable();
#ifdef NFSMOD_LAN
    static std::uint64_t measured=0;
    if (latest && latest->at!=measured) { measured=latest->at; hud::metrics[hud::Sensors].Add(latest->readMilliseconds); }
    hud::Measure(hud::Arcade,[]{ club::Update(latest.get(),GetTickCount64()); });
#endif
}
#ifdef NFSMOD_LAN
bool MapVisible() { return club::mapOpen; }
#endif
bool EspHudActive() {
#ifdef NFSMOD_LAN
    if (LanActive() || club::mapOpen || club::season.trial!=arcade::Free || club::instruments || club::run.challenge!=arcade::Challenge::Off || club::replay.recording || club::replay.waiting || club::replay.playing || GetTickCount64()<club::until) return true;
#endif
    return enabled || listVisible || radarVisible;
}
void DrawEspHud(bool visible) {
    if (!EspHudActive()) return;
    const auto now=GetTickCount64();
    display=&displayCache.Update(latest,now);
    const bool fresh=latest && now>=latest->at && now-latest->at<250;
    const bool displayFresh=latest && latest->managerIdentity && latest->at<=now &&
        now-latest->at<250 && display->at && now>=display->at && now-display->at<250;
#ifdef NFSMOD_LAN
    const bool driving=visible && !club::mapOpen;
    if (LanActive()) hud::Measure(hud::Network,[&]{ club::DriveRoom(gameFocused?latest.get():nullptr,ghostOptions,now,driving); });
    if (driving) hud::Measure(hud::Drawing,[&]{ club::Hud(SelectedVehicle(displayFresh),latest.get(),ghostOptions,now); });
#endif
    if (!visible) return;
#ifdef NFSMOD_LAN
    if (club::mapOpen) {
        hud::Measure(hud::Map,[&]{ club::Map(displayFresh?display:nullptr); });
        return;
    }
#endif
    if (listVisible) hud::Measure(hud::List,[&]{ DrawVehicleList(displayFresh); });
    hud::Measure(hud::Compass,[&]{ DrawRadarAndSelected(displayFresh); });
    if (!enabled) return;
    const auto* viewport=ImGui::GetMainViewport();
    const auto diagnostics=esp::GetDiagnostics();
    unsigned drawn=0;
    if (fresh && gameFocused && latest->cameraValid) {
        auto* draw=ImGui::GetForegroundDrawList();
        for (const auto& entity:latest->entities) {
            esp::ScreenPoint point;
            if (!esp::WorldToScreen(latest->viewProjection,entity.position,
                viewport->Pos.x,viewport->Pos.y,viewport->Size.x,viewport->Size.y,point)) continue;
            const ImU32 color=entity.selected?IM_COL32(255,220,80,255):IM_COL32(80,220,255,255);
            const ImVec2 center(point.x,point.y);
            draw->AddCircle(center,7.f,color,12,2.f);
            char label[80];
            sprintf_s(label,"Veículo %u%s",entity.slot,entity.selected?" [selecionado]":"");
            draw->AddText(ImVec2(point.x+10,point.y-8),IM_COL32(0,0,0,255),label);
            draw->AddText(ImVec2(point.x+9,point.y-9),color,label);
            ++drawn;
        }
    }
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x+12.f,
        viewport->WorkPos.y+viewport->WorkSize.y*.44f),ImGuiCond_Always,ImVec2(0,0));
    ImGui::SetNextWindowBgAlpha(0.88f);
    if (ImGui::Begin("ESP diagnóstico",nullptr,
        ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoSavedSettings|
        ImGuiWindowFlags_NoInputs|ImGuiWindowFlags_NoFocusOnAppearing|ImGuiWindowFlags_NoNav)) {
        ImGui::SetWindowFontScale(1.25f);
        ImGui::TextColored(ImVec4(1,.75f,.3f,1),"F%d LIGADO | CONTORNOS EXPERIMENTAIS",hud::prefs.shortcuts[2]);
        ImGui::Text("Leitor: %s | amostras: %llu",esp::PhaseText(diagnostics.phase),
            static_cast<unsigned long long>(diagnostics.published));
        if (!gameFocused) ImGui::TextUnformatted("Leitura pausada: jogo sem foco");
        if (!latest) ImGui::TextUnformatted("Veículos: N/D — nenhuma amostra recebida");
        else {
            const auto age=now<latest->at?0:now-latest->at;
            ImGui::Text("Leitura: %.1f ms | idade: %llu ms",latest->readMilliseconds,
                static_cast<unsigned long long>(age));
            if (!fresh) ImGui::TextColored(ImVec4(1,.4f,.4f,1),"Leitura atrasada; aguardando nova amostra");
            ImGui::TextWrapped("Câmera: %s",latest->cameraStatus.c_str());
            ImGui::TextWrapped("Entidades: %s",latest->entityStatus.c_str());
            ImGui::Text("Slots: %u/%u ocupados",latest->occupied,latest->capacity);
            ImGui::Text("Objetos rejeitados: %u",latest->rejected);
            ImGui::Text("Veículos: %u | pontos na tela: %u",
                static_cast<unsigned>(latest->entities.size()),drawn);
        }
        ImGui::Separator();
        ImGui::TextDisabled("F%d lista | Orientação em Veículo e radar",hud::prefs.shortcuts[1]);
        ImGui::TextDisabled("Distância em metros calibrados | velocidade em km/h | HP por veículo");
        ImGui::TextDisabled("F%d lista | F%d contornos | F%d FPS/hardware | INSERT menu",hud::prefs.shortcuts[1],hud::prefs.shortcuts[2],hud::prefs.shortcuts[3]);
    }
    ImGui::End();
}
}
