#pragma once
#include "hud_settings.h"

namespace nfsmod::ui::hud {
struct Theme {
    int colors=0;
    void Color(ImGuiCol index,ImU32 value) { ImGui::PushStyleColor(index,value); ++colors; }
    Theme() {
        ImGui::PushFont(regular,16);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,15);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,10);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,6);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{20,16});
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{12,6});
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{12,10});
        ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding,6);
        ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize,14);
        ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize,9);
        Color(ImGuiCol_WindowBg,IM_COL32(12,18,28,prefs.menuOpacity*255/100));
        Color(ImGuiCol_ChildBg,IM_COL32(28,38,54,154));
        Color(ImGuiCol_Text,IM_COL32(237,243,252,255));
        Color(ImGuiCol_TextDisabled,IM_COL32(159,178,199,255));
        Color(ImGuiCol_Border,IM_COL32(125,153,184,50));
        Color(ImGuiCol_Separator,IM_COL32(125,153,184,55));
        Color(ImGuiCol_Header,Tint(prefs.accent,.16f));
        Color(ImGuiCol_HeaderHovered,Tint(prefs.accent,.24f));
        Color(ImGuiCol_HeaderActive,Tint(prefs.accent,.32f));
        Color(ImGuiCol_Tab,Tint(prefs.accent,.09f));
        Color(ImGuiCol_TabSelected,Tint(prefs.accent,.24f));
        Color(ImGuiCol_TabHovered,Tint(prefs.accent,.37f));
        Color(ImGuiCol_TabSelectedOverline,Tint(prefs.accent));
        Color(ImGuiCol_PlotHistogram,Tint(prefs.accent));
        Color(ImGuiCol_Button,IM_COL32(45,60,80,230));
        Color(ImGuiCol_ButtonHovered,Tint(prefs.accent,.35f));
        Color(ImGuiCol_ButtonActive,Tint(prefs.accent,.48f));
        Color(ImGuiCol_CheckMark,Tint(prefs.accent));
        Color(ImGuiCol_FrameBg,IM_COL32(50,65,84,220));
        Color(ImGuiCol_FrameBgHovered,IM_COL32(60,80,104,245));
        Color(ImGuiCol_FrameBgActive,IM_COL32(65,86,112,245));
        Color(ImGuiCol_SliderGrab,Tint(prefs.accent));
        Color(ImGuiCol_SliderGrabActive,Tint(prefs.accent,.85f));
        Color(ImGuiCol_ResizeGrip,Tint(prefs.accent,.6f));
    }
    ~Theme() { ImGui::PopStyleColor(colors); ImGui::PopStyleVar(9); ImGui::PopFont(); }
};
inline void Heading(const char* text,float size=20) {
    ImGui::PushFont(bold,size);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}
inline bool Primary(const char* text,float width=0) {
    ImGui::PushStyleColor(ImGuiCol_Button,prefs.accent);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,Tint(prefs.accent,.86f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,Tint(prefs.accent,.74f));
    const auto color=prefs.accent;
    ImGui::PushStyleColor(ImGuiCol_Text,color.x*.3f+color.y*.6f+color.z*.1f>.55f?IM_COL32(7,20,30,255):IM_COL32_WHITE);
    ImGui::PushFont(bold,16);
    bool clicked=ImGui::Button(text,{width,34});
    ImGui::PopFont();
    ImGui::PopStyleColor(4);
    return clicked;
}
inline void Profiles() {
    Heading("Perfis de interface",22);
    ImGui::TextWrapped("Cada perfil guarda o layout, as cores e o radar. Carregar aplica os ajustes e mantém a preferência de atualização.");
    static int slot=0;
    static const char* status=nullptr;
    ImGui::SetNextItemWidth(200);
    if (ImGui::Combo("Perfil",&slot,"Piloto 1\0Piloto 2\0Piloto 3\0")) status=nullptr;
    if (Primary("Carregar",120)) status=store.Profile(slot+1,false)?"Perfil carregado.":"Perfil vazio ou inválido.";
    ImGui::SameLine();
    if (ImGui::Button("Salvar perfil")) ImGui::OpenPopup("Confirmar perfil");
    if (ImGui::BeginPopup("Confirmar perfil")) {
        ImGui::TextUnformatted("Substituir este perfil pelos ajustes atuais?");
        if (ImGui::Button("Salvar")) {
            status=store.Profile(slot+1,true)?"Perfil salvo.":"Falha ao salvar perfil.";
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancelar")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (status) ImGui::TextWrapped("%s",status);
}
inline void Shortcuts() {
    Heading("Teclas de função",18);
    ImGui::TextWrapped("Insert abre o menu. Escolher uma tecla em uso troca os dois atalhos.");
    const char* labels[]={"Ocultar interface","Veículos próximos","Diagnóstico","Desempenho"};
    for (int slot=0;slot<4;++slot) {
        auto& key=prefs.shortcuts[slot];
        char text[8];
        sprintf_s(text,"F%d",key);
        ImGui::SetNextItemWidth(100);
        if (ImGui::BeginCombo(labels[slot],text)) {
            for (int number=1;number<=12;++number) {
                sprintf_s(text,"F%d",number);
                if (ImGui::Selectable(text,key==number)) {
                    auto found=std::find(prefs.shortcuts.begin(),prefs.shortcuts.end(),number);
                    if (found!=prefs.shortcuts.end()) *found=key;
                    key=number;
                }
            }
            ImGui::EndCombo();
        }
    }
    if (ImGui::Button("Restaurar atalhos")) prefs.shortcuts=Preferences{}.shortcuts;
    ImGui::Checkbox("Notificações breves na pista",&prefs.notices);
}
inline void Appearance() {
#ifdef NFSMOD_LAN
    if (ImGui::Checkbox("Janela móvel nesta sessão",&floatingMenu)) resetMenu=true;
    if (!floatingMenu) {
        ImGui::TextUnformatted("Tamanho do menu nesta sessão");
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderFloat("##zoomMenu",&menuZoom,.82f,1.25f,"%.2fx",ImGuiSliderFlags_AlwaysClamp);
    }
    ImGui::Checkbox("Reduzir animações",&prefs.reducedMotion);
#endif
    ImGui::Spacing();
    ImGui::AlignTextToFramePadding();
    Heading("Painéis do HUD",18);
    ImGui::SameLine();
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(),ImGui::GetWindowWidth()-182));
    if (Primary("Editar posições",150)) editing=true;
    ImGui::Checkbox("Desempenho",&prefs.performance);
    if (ImGui::GetWindowWidth()>510) ImGui::SameLine(218);
    ImGui::Checkbox("Veículos",&prefs.list);
    if (ImGui::GetWindowWidth()>510) ImGui::SameLine(390);
    ImGui::Checkbox("Radar",&prefs.radar);
    ImGui::Separator();
    Heading("Temas e cores",18);
    if (ImGui::Button("Oceano")) {
        const Preferences initial;
        prefs.accent=initial.accent; prefs.police=initial.police; prefs.racer=initial.racer;
    }
    ImGui::SameLine();
    if (ImGui::Button("Neon")) { prefs.accent={.8f,.58f,1,1}; prefs.police={.16f,.92f,1,1}; prefs.racer={1,.46f,.76f,1}; }
    ImGui::SameLine();
    if (ImGui::Button("Pôr do sol")) { prefs.accent={1,.64f,.33f,1}; prefs.police={.56f,.78f,1,1}; prefs.racer={1,.47f,.25f,1}; }
    if (ImGui::Button("Gelo")) { prefs.accent={.44f,.82f,1,1}; prefs.police={.66f,.62f,1,1}; prefs.racer={1,.76f,.26f,1}; }
    ImGui::SameLine();
    if (ImGui::Button("Lima")) { prefs.accent={.74f,1,.35f,1}; prefs.police={.29f,.75f,1,1}; prefs.racer={1,.55f,.34f,1}; }
    ImGui::SameLine();
    if (ImGui::Button("Rubi")) { prefs.accent={1,.33f,.43f,1}; prefs.police={.3f,.85f,1,1}; prefs.racer={1,.71f,.28f,1}; }
    auto picker=[](const char* label,ImVec4& color) {
        ImGui::ColorEdit3(label,&color.x,ImGuiColorEditFlags_NoInputs|ImGuiColorEditFlags_NoOptions);
    };
    picker("Destaque",prefs.accent);
    if (ImGui::GetWindowWidth()>510) ImGui::SameLine(218);
    picker("Polícia",prefs.police);
    if (ImGui::GetWindowWidth()>510) ImGui::SameLine(390);
    picker("Corredores",prefs.racer);
    ImGui::Spacing();
    Heading("Opacidade do fundo",18);
    auto slider=[](const char* label,int& value,int minimum) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        ImGui::SameLine(100);
        ImGui::PushID(label);
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderInt("##opacity",&value,minimum,100,"%d%%",ImGuiSliderFlags_AlwaysClamp);
        ImGui::PopID();
    };
    slider("HUD",prefs.opacity,10);
    slider("Menu",prefs.menuOpacity,65);
    auto* draw=ImGui::GetWindowDrawList();
    const auto start=ImGui::GetCursorScreenPos();
    const float width=ImGui::GetContentRegionAvail().x;
    draw->AddRectFilled(start,{start.x+width,start.y+62},Background(),8);
    draw->AddRectFilled(start,{start.x+4,start.y+62},Tint(prefs.accent),2);
    draw->AddText({start.x+14,start.y+8},Tint(prefs.accent),"PRÉVIA     /     RIVALS");
    draw->AddText({start.x+14,start.y+33},Tint(prefs.police),"Polícia    82 m");
    draw->AddText({start.x+148,start.y+33},Tint(prefs.racer),"Corredor    44 m");
    ImGui::Dummy({width,62});
    ImGui::Spacing();
    if (ImGui::Button("Restaurar aparência")) {
        Preferences initial;
        prefs.accent=initial.accent; prefs.police=initial.police; prefs.racer=initial.racer;
        prefs.opacity=initial.opacity; prefs.menuOpacity=initial.menuOpacity;
    }
    ImGui::SameLine();
    if (ImGui::Button("Redefinir layout")) {
        const Preferences initial;
        prefs.panels=initial.panels;
        prefs.menuX=prefs.menuY=.5f;
        prefs.menuWidth=initial.menuWidth; prefs.menuHeight=initial.menuHeight;
        resetMenu=true;
    }
}
inline void Editor() {
    const auto* view=ImGui::GetMainViewport();
    static int active=-1;
    static bool resizing=false;
    static Box original{};
    static ImVec2 anchor;
    static float startScale=1;
    static int selected=Vehicles;
    auto* draw=ImGui::GetBackgroundDrawList();
    draw->AddRectFilled(view->WorkPos,{view->WorkPos.x+view->WorkSize.x,view->WorkPos.y+view->WorkSize.y},IM_COL32(4,10,19,110));
    ImGui::SetNextWindowPos({view->WorkPos.x+view->WorkSize.x*.5f,view->WorkPos.y+view->WorkSize.y*.55f},ImGuiCond_Always,{.5f,.5f});
    ImGui::SetNextWindowBgAlpha(.98f);
    ImGui::Begin("##layout",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove);
    Heading("Editar posições");
    ImGui::TextDisabled("Arraste o painel ou puxe o canto inferior direito.");
    ImGui::SetNextItemWidth(150);
    ImGui::Combo("##panel",&selected,names,Count);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150);
    auto& current=prefs.panels[selected];
    int percent=int(current.scale*100+.5f);
    if (ImGui::SliderInt("##scale",&percent,70,165,"%d%%",ImGuiSliderFlags_AlwaysClamp)) current.scale=percent*.01f;
    for (int axis=0;axis<2;++axis) {
        ImGui::PushID(axis);
        const auto box=Bounds(Panel(selected));
        const float vertical=(box.pos.y-Origin().y)/std::max(1.f,Room(box.size).y);
        int value=int((axis?vertical:current.horizontal)*100+.5f);
        ImGui::SetNextItemWidth(232);
        if (ImGui::SliderInt(axis?"Vertical":"Horizontal",&value,0,100,"%d%%",ImGuiSliderFlags_AlwaysClamp))
            (axis?current.vertical:current.horizontal)=value*.01f;
        ImGui::PopID();
    }
    if (ImGui::Button("Restaurar posições",{160,34})) prefs.panels=Preferences{}.panels;
    ImGui::SameLine();
    if (Primary("Concluir",140) || ImGui::IsKeyPressed(ImGuiKey_Escape)) editing=false;
    const bool blocked=ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows|ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) || ImGui::IsAnyItemActive() || ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup);
    ImGui::End();
    const auto mouse=ImGui::GetMousePos();
    if (!ImGui::IsMouseDown(0) || !ImGui::IsMousePosValid()) active=-1;
    auto panelAt=[&](int order){return Panel(order==Count-1?selected:order+(order>=selected));};
    if (!blocked && ImGui::IsMouseClicked(0)) {
        for (int order=Count-1;order>=0;--order) {
            const auto id=panelAt(order);
            const auto box=Bounds(id);
            const float right=box.pos.x+box.size.x,bottom=box.pos.y+box.size.y;
            if (mouse.x<box.pos.x || mouse.x>right || mouse.y<box.pos.y || mouse.y>bottom) continue;
            active=selected=id; original=box; anchor=mouse; startScale=prefs.panels[id].scale;
            resizing=mouse.x>=right-24 && mouse.y>=bottom-24;
            break;
        }
    }
    if (active>=0) {
        auto& panel=prefs.panels[active];
        const float dx=mouse.x-anchor.x,dy=mouse.y-anchor.y;
        if (resizing) {
            const auto size=original.size;
            panel.scale=std::clamp(startScale*(1+(dx*size.x+dy*size.y)/(size.x*size.x+size.y*size.y)),.7f,1.65f);
        }
        const auto space=Room(Bounds(Panel(active)).size),origin=Origin();
        panel.horizontal=std::clamp((original.pos.x-origin.x+(resizing?0:dx))/std::max(1.f,space.x),0.f,1.f);
        panel.vertical=std::clamp((original.pos.y-origin.y+(resizing?0:dy))/std::max(1.f,space.y),0.f,1.f);
    }
    for (int order=0;order<Count;++order) {
        const auto id=panelAt(order);
        const auto box=Bounds(id);
        const auto pos=box.pos;
        const ImVec2 end(pos.x+box.size.x,pos.y+box.size.y);
        const bool hover=!blocked && mouse.x>=pos.x && mouse.x<=end.x && mouse.y>=pos.y && mouse.y<=end.y;
        const auto color=Tint(prefs.accent,hover || selected==id?1.f:.5f);
        if (hover || active==id) ImGui::SetMouseCursor((active>=0?resizing:mouse.x>end.x-24 && mouse.y>end.y-24)?ImGuiMouseCursor_ResizeNWSE:ImGuiMouseCursor_ResizeAll);
        draw->AddRectFilled(pos,end,IM_COL32(13,22,35,232),8);
        draw->AddRect(pos,end,color,8,0,selected==id?2.f:1.f);
        draw->AddTriangleFilled({end.x-19,end.y-4},{end.x-4,end.y-4},{end.x-4,end.y-19},color);
        draw->PushClipRect(pos,end,true);
        draw->AddText(bold,17,{pos.x+13,pos.y+box.size.y*.5f-9},IM_COL32_WHITE,names[id]);
        draw->PopClipRect();
    }
}
}
