#include "panels_esp.h"
#include "../core/log.h"
#include <windows.h>
#include <imgui.h>

namespace nfsmod::ui {
namespace {
bool enabled = false;
bool previousF7 = false;
}
void UpdateEspToggle(bool, bool, bool, bool allowToggle) {
    const bool down = (GetAsyncKeyState(VK_F7) & 0x8000) != 0;
    if (allowToggle && down && !previousF7) {
        enabled = !enabled;
        log::Info("[esp-test] F7 %s; provider unresolved, no world markers", enabled ? "ON" : "OFF");
    }
    previousF7 = down;
}
bool EspHudActive() { return enabled; }
void DrawEspHud(bool visible) {
    if (!visible || !enabled) return;
    const auto* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 16,
        viewport->WorkPos.y + 16), ImGuiCond_Always, ImVec2(1, 0));
    ImGui::SetNextWindowBgAlpha(0.88f);
    ImGui::SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(viewport->WorkSize.x - 24, viewport->WorkSize.y - 24));
    if (ImGui::Begin("ESP experimental [F7]", nullptr,
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove)) {
        ImGui::SetWindowFontScale(1.25f);
        ImGui::TextColored(ImVec4(1, 0.65f, 0.25f, 1), "F7 LIGADO | MARCADORES BLOQUEADOS");
        ImGui::Separator();
        ImGui::TextUnformatted("Corredores / policia: lista e posicoes pendentes");
        ImGui::TextUnformatted("Vida: componente conhecido; veiculo nao vinculado");
        ImGui::TextUnformatted("Postos: icone conhecido; coordenadas pendentes");
        ImGui::TextUnformatted("Camera: ViewProjection corrente nao resolvida");
        ImGui::Separator();
        ImGui::TextDisabled("Nenhum alvo validado; nao equivale a zero entidades.");
        ImGui::TextDisabled("F7 oculta este painel. F8 controla FPS/hardware.");
    }
    ImGui::End();
}
}
