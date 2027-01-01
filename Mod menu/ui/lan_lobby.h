#pragma once
#include "arcade_panel.h"

namespace nfsmod::ui::club {
// Coordinates in the lobby use the 803 px reference panel as their design size.
struct LobbyRow {
    ImDrawList* d=ImGui::GetWindowDrawList();
    ImVec2 p=ImGui::GetCursorScreenPos();
    float u=hud::menuScale,w=ImGui::GetContentRegionAvail().x/u;
    ImVec2 at(float x,float y) const { return {p.x+x*u,p.y+y*u}; }
    void line(float x,float y,float a,float b,ImU32 ink=IM_COL32_WHITE,float t=2) const {
        d->AddLine(at(x,y),at(a,b),ink,t*u);
    }
    void rule(float y) const { d->AddLine(at(0,y),at(w,y),hud::rule); }
    void text(float x,float y,float size,const char* value,ImU32 ink=IM_COL32_WHITE) const {
        d->AddText(hud::regular?hud::regular:ImGui::GetFont(),size*u,at(x,y),ink,value);
    }
    void advance(float h) const {
        ImGui::Dummy({0,std::max(0.f,h*u-ImGui::GetStyle().ItemSpacing.y)});
    }
    void person(float x,float y,float scale=1) const {
        d->AddCircle(at(x,y-7*scale),6*scale*u,IM_COL32_WHITE,20,1.9f*u);
        d->PathArcTo(at(x,y+10*scale),11*u*scale,3.142f,6.283f,22);
        d->PathStroke(IM_COL32_WHITE,1.9f*u);
        line(x-11*scale,y+10*scale,x+11*scale,y+10*scale);
    }
};
inline void LobbyTitle(bool joined) {
    LobbyRow r;
    r.text(0,-13,74,"Sala LAN");
    const bool searching=room.Active() && !joined;
    const char* status=joined?(room.host && room.grid.Count()<2?"Sala aberta":"Conectado"):
        !searching?"Fora da sala":room.lostAt?"Reconectando":room.address?"Conectando":"Buscando salas";
    r.d->AddCircleFilled(r.at(12,102),11*r.u,joined?IM_COL32(40,250,66,255):
        searching?IM_COL32(255,196,75,255):IM_COL32(139,158,175,255));
    r.text(41,78,39,status);
    r.rule(150);
    r.advance(joined?150.f:180.f);
}
inline void LobbyDrivers() {
    const auto& grid=room.grid;
    LobbyRow title;
    char value[48];
    const unsigned count=grid.Count();
    sprintf_s(value,"%u/%u pilotos",count,grid.mode==lan::Match?2:grid.capacity);
    title.person(12,43,.72f); title.person(29,43,.72f);
    title.text(60,22,34,value);
    title.rule(85); title.advance(85);
    const float h=count<=3?74.f:54.f;
    for (unsigned i=0;i<lan::Seats;++i) {
        const auto& driver=grid.pilots[i].car;
        if (!driver.id) continue;
        LobbyRow r;
        const float y=h*.5f;
        if (!i) {
            for(float sign:{-1.f,1.f}) {
                r.line(20,y-10,20+7*sign,y+1,hud::Accent());
                r.line(20+7*sign,y+1,20+15*sign,y-6,hud::Accent());
                r.line(20+15*sign,y-6,20+11*sign,y+10,hud::Accent());
            }
            r.line(9,y+10,31,y+10,hud::Accent());
        } else r.person(20,y);
        const float mid=r.w*.57f;
        r.d->PushClipRect(r.at(55,0),r.at(mid-57,h),true);
        r.text(58,y-20,32,driver.name);
        r.d->PopClipRect();
        // Vector silhouette stays crisp at each supported menu scale.
        auto pt=[&](float x,float z){return r.at(mid+x,y+z);};
        const auto paint=driver.police?IM_COL32(143,204,255,255):IM_COL32(224,234,242,235);
        auto stroke=[&](float x,float z,float a,float b){r.d->AddLine(pt(x,z),pt(a,b),paint,1.3f*r.u);};
        r.d->PathLineTo(pt(-49,6));
        r.d->PathBezierCubicCurveTo(pt(-47,-2),pt(-36,-3),pt(-22,-5));
        r.d->PathBezierCubicCurveTo(pt(-3,-16),pt(11,-15),pt(27,-7));
        r.d->PathLineTo(pt(48,-6)); r.d->PathLineTo(pt(44,5)); r.d->PathLineTo(pt(37,7));
        r.d->PathStroke(paint,1.4f*r.u);
        for(float x:{-30.f,29.f}) r.d->AddCircle(pt(x,5),7.4f*r.u,paint,22,1.4f*r.u);
        stroke(-49,6,-38,8); stroke(-22,9,21,9); stroke(-17,-4,16,-5); stroke(16,-5,9,-12);
        if (driver.police) stroke(-3,-16,8,-16);
        if (driver.ready) r.d->AddCircleFilled(r.at(mid+64,y),4*r.u,hud::Accent());
        const bool mine=driver.id==room.self.id;
        int ping=(room.host || !i)?room.quality[i].Ping(GetTickCount64()):-1;
        if (mine) strcpy_s(value,"Você");
        else if (ping>=0) sprintf_s(value,"%d ms",ping);
        else strcpy_s(value,driver.live?"—":"Sem sinal");
        ImGui::PushFont(hud::regular,26*r.u);
        r.text(r.w-6-ImGui::CalcTextSize(value).x/r.u,y-16,26,value);
        ImGui::PopFont();
        if (ImGui::IsMouseHoveringRect(r.at(0,0),r.at(r.w,h)))
            ImGui::SetTooltip("%s   /   %s\n%s",driver.name,driver.model,driver.ready?"Pronto":"Aguardando");
        r.rule(h); r.advance(h);
    }
    if (count<3 && title.u>.62f) title.advance((3-count)*74.f);
}
inline void RoadSwitch() {
    LobbyRow r;
    if (ImGui::InvisibleButton("##shareRoads",{r.w*r.u,86*r.u})) shareRoads=!shareRoads;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Compartilha os trechos da sala sem enviar favoritos");
    r.rule(0); r.rule(86);
    r.line(5,56,13,30); r.line(37,56,29,30);
    for(float y:{31.f,41.f,51.f}) r.line(21,y,21,y+5);
    r.text(59,23,32,"Compartilhar estradas");
    r.d->AddRectFilled(r.at(r.w-69,26),r.at(r.w-1,60),shareRoads?hud::Accent():IM_COL32(69,86,103,255),17*r.u);
    static float knob=shareRoads?1.f:0.f;
    knob=hud::Ease(knob,shareRoads?1.f:0.f,ImGui::GetIO().DeltaTime);
    r.d->AddCircleFilled(r.at(r.w-52+34*knob,43),14*r.u,IM_COL32_WHITE,28);
    r.advance(42);
}
inline bool LobbyAction(const char* label,bool check) {
    LobbyRow r;
    const bool hit=ImGui::InvisibleButton(label,{r.w*r.u,66*r.u});
    const auto& c=hud::prefs.accent;
    const auto ink=(.3f*c.x+.6f*c.y+.1f*c.z)>.5f?IM_COL32(3,17,23,255):IM_COL32_WHITE;
    const auto fill=hud::Accent(ImGui::IsItemActive()?.78f:ImGui::IsItemHovered()?1.15f:1.f);
    r.d->AddRectFilled(r.p,r.at(r.w,66),fill,14*r.u);
    ImGui::PushFont(hud::bold,38*r.u);
    const auto size=ImGui::CalcTextSize(label);
    const float x=(r.w-size.x/r.u)*.5f+(check?26:0);
    r.d->AddText(r.at(x,12),ink,label);
    if (check) {r.line(x-52,33,x-42,43,ink,4); r.line(x-42,43,x-22,22,ink,4);}
    ImGui::PopFont();
    return hit;
}
}
