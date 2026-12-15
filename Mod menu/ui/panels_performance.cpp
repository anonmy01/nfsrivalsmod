#include "panels_performance.h"
#include "hud_settings.h"
#include "../modules/performance_service.h"
#ifdef NFSMOD_ESP_LIVE
#include "../modules/esp_service.h"
#include "../core/vehicle_display_cache.h"
#include "panels_esp.h"
#endif
#include <windows.h>
#include <imgui.h>
#include <cstdio>

namespace nfsmod::ui {
namespace {
std::shared_ptr<const performance::Snapshot> g_last;
void Refresh() { if (auto s = performance::TrySnapshot()) g_last = std::move(s); }
}
void DrawPerformancePanel() {
    Refresh();
    if (!g_last) { ImGui::TextDisabled("Aguardando worker hardware (~1 s); N/D ate primeira amostra."); return; }
    const auto now = GetTickCount64();
    auto metric=[&](const char* label,const char* key) {
        ImGui::TableNextRow(); ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(label);
        ImGui::TableSetColumnIndex(1);
        const performance::Metric* found=nullptr;
        for (const auto& m:g_last->metrics) if (m.label==key) { found=&m; break; }
        if (!found || !performance::IsFresh(*found,now)) ImGui::TextDisabled("N/D");
        else if (found->unit=="bytes") ImGui::Text("%.0f MiB",found->value/1048576.0);
        else if (found->unit=="C") ImGui::Text("%.0f C",found->value);
        else ImGui::Text("%.1f %%",found->value);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s",found && !found->reason.empty()?found->reason.c_str():"Sensor ou leitura indisponivel aparece como N/D.");
    };
    if (ImGui::BeginTable("hardware_summary",2,ImGuiTableFlags_RowBg|ImGuiTableFlags_PadOuterX)) {
        ImGui::TableSetupColumn("Medida",ImGuiTableColumnFlags_WidthStretch,2.f);
        ImGui::TableSetupColumn("Valor",ImGuiTableColumnFlags_WidthStretch,1.f);
        ImGui::TableHeadersRow();
        metric("CPU - uso do computador","CPU sistema");
        metric("CPU - temperatura","Temperatura CPU Package");
        metric("GPU - uso total","GPU dispositivo inteiro (NVML)");
        metric("GPU - uso pelo jogo (3D)","GPU jogo: maior engine 3D (no 0)");
        metric("GPU - temperatura","Temperatura GPU Core");
        metric("Jogo - memoria RAM","RAM jogo working set");
        metric("Jogo - memoria de video","GPU memoria processo local");
        ImGui::EndTable();
    }
    ImGui::Spacing();
    if (ImGui::CollapsingHeader("Detalhes dos sensores e fontes")) {
        ImGui::TextWrapped("Adaptador: %s",g_last->adapter.c_str());
        for (const auto& m:g_last->metrics) {
            ImGui::Separator();
            ImGui::TextWrapped("%s: %s",m.label.c_str(),performance::ValueText(m,now).c_str());
            ImGui::TextWrapped("Fonte: %s",m.source.c_str());
        }
    }
}
void DrawPerformanceHud() {
    Refresh();
    const auto now = GetTickCount64();
    const bool fresh = g_last && now >= g_last->at && now - g_last->at <= 3500;
    float x=0,y=0,fontSize=0,line=0;
    const ImU32 green = hud::Tint(hud::prefs.accent);
    const ImU32 blue = IM_COL32(105, 180, 255, 255);
    const ImU32 red = IM_COL32(255, 75, 75, 255);
    const ImU32 lightRed = IM_COL32(255, 155, 155, 255);
    const ImU32 white = IM_COL32(255, 255, 255, 255);
    auto* draw = ImGui::GetForegroundDrawList();
    auto value = [&](const char* key) -> std::string {
        if (!fresh) return "N/D";
        for (const auto& m : g_last->metrics) {
            if (m.label != key) continue;
            if (!performance::IsFresh(m, now)) return "N/D";
            char text[64];
            if (m.unit == "bytes") sprintf_s(text, "%.0f MiB", m.value / 1048576.0);
            else if (m.unit == "C") sprintf_s(text, "%.0f C", m.value);
            else sprintf_s(text, "%.1f %%", m.value);
            return text;
        }
        return "N/D";
    };
    auto card = [&](hud::Panel id,const char* title) {
        const auto box=hud::Bounds(id);
        x=box.pos.x+9*box.scale;
        y=box.pos.y+6*box.scale;
        fontSize=18*box.scale;
        line=26*box.scale;
        const auto color=green;
        draw->AddRectFilled(box.pos,{box.pos.x+box.size.x,box.pos.y+box.size.y},hud::Background(),6);
        draw->AddText(ImGui::GetFont(), fontSize, ImVec2(x, y), color, title);
        y += line;
    };
    auto row = [&](const char* label, const char* key, ImU32 nameColor, ImU32 valueColor) {
        const auto text = value(key);
        draw->AddText(ImGui::GetFont(), fontSize, ImVec2(x, y), nameColor, label);
        draw->AddText(ImGui::GetFont(), fontSize, ImVec2(x + fontSize * 12, y), valueColor, text.c_str());
        y += line;
    };
    card(hud::Cpu,"CPU");
    row("Uso total", "CPU sistema", green, white);
    row("Temperatura", "Temperatura CPU Package", green, red);
    card(hud::Gpu,"GPU");
    row("Uso total", "GPU dispositivo inteiro (NVML)", green, white);
    row("Uso jogo (3D)", "GPU jogo: maior engine 3D (no 0)", green, white);
    row("Temperatura", "Temperatura GPU Core", green, red);
    card(hud::Memory,"MEMÓRIA DO JOGO");
    row("RAM", "RAM jogo working set", blue, lightRed);
    row("VRAM (local)", "GPU memoria processo local", blue, lightRed);
#ifdef NFSMOD_ESP_LIVE
    static esp::VehicleDisplayCache positionCache;
    const auto snapshot=esp::TrySnapshot();
    const auto positionNow=GetTickCount64();
    const auto* positionSnapshot=&positionCache.Update(snapshot,positionNow);
    const esp::Entity* selected=nullptr;
    if (positionSnapshot && positionNow>=positionSnapshot->at && positionNow-positionSnapshot->at<250 &&
        positionSnapshot->selectionValidated) {
        for (const auto& entity:positionSnapshot->entities)
            if (entity.selected) { selected=&entity; break; }
    }
    card(hud::Position,"POSIÇÃO");
    const char* axes[]={"X","Y","Z"};
    for (int axis=0;axis<3;++axis) {
        char text[64];
        if (selected) sprintf_s(text,"%.3f",selected->position[axis]);
        else sprintf_s(text,"N/D");
        draw->AddText(ImGui::GetFont(),fontSize,ImVec2(x,y),blue,axes[axis]);
        draw->AddText(ImGui::GetFont(),fontSize,ImVec2(x+fontSize*1.5f,y),white,text);
        y+=line;
    }
#endif
}
}
