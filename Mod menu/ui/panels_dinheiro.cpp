// ============================================================================
// nfsmod — painel ImGui do módulo DINHEIRO — implementação
//
// Leitura corrigida em 09/12/2026: saldo da garagem em 0x718, cópia do HUD
// em 0x720, corrida em 0x6D8. O antigo 0x6D8 da garagem lia 0 e foi
// descartado (ver offsets/offsets_dinheiro.md).
// ============================================================================
#include "panels_dinheiro.h"

#include <imgui.h>

#include "../core/log.h"
#include "../modules/money_reader.h"
#include "../modules/money_writer.h"

#include <chrono>
#include <cstdio>
#include <string>

namespace nfsmod::ui {
namespace {

// Limite de leituras: ~10 amostras/s por cadeia (exigência do projeto).
constexpr double kReadIntervalMs = 100.0;

struct Slot {
    bool        valid  = false;
    std::int32_t value  = 0;
    std::uint64_t finalAddress = 0;   // endereço resolvido (diagnóstico)
    std::string  lastError;           // último motivo de indisponibilidade
};

Slot   g_garagem;
Slot   g_corrida;
Slot   g_copia;
double g_lastReadMs = -1.0e9;

double NowMs() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

void RefreshReading(const nfsmod::MoneyReading& r, Slot& s, const char* nome) {

    if (r.available) {
        s.valid = true;
        s.value = r.value;
        s.finalAddress = r.finalAddress;
        if (!s.lastError.empty()) {
            log::Info("[%s] cadeia voltou a ficar disponível (endereço final %s)",
                      nome, std::to_string(r.finalAddress).c_str());
            s.lastError.clear();
        }
        return;
    }

    s.valid = false;
    // Log somente quando a mensagem muda (evita spam de 10 linhas/s).
    if (!r.error.empty() && r.error != s.lastError) {
        s.lastError = r.error;
        log::Warn("%s", r.error.c_str());
    }
}

void Refresh(nfsmod::MoneyReading (*fn)(), Slot& s, const char* nome) {
    RefreshReading(fn(), s, nome);
}

std::string Format(const Slot& s) {
    return s.valid ? std::to_string(s.value) : std::string("indisponivel");
}

} // namespace

void DrawDinheiroPanel() {
    const double now = NowMs();
    if (now - g_lastReadMs >= kReadIntervalMs) {
        g_lastReadMs = now;
#ifdef NFSMOD_MONEY_SNAPSHOT
        const nfsmod::MoneySnapshot snapshot = nfsmod::ReadMoneySnapshot();
        RefreshReading(snapshot.garagem, g_garagem, "garagem");
        RefreshReading(snapshot.corrida, g_corrida, "corrida");
        RefreshReading(snapshot.copia, g_copia, "copia");
#else
        Refresh(&nfsmod::ReadGaragemMoney, g_garagem, "garagem");
        Refresh(&nfsmod::ReadCorridaMoney, g_corrida, "corrida");
        Refresh(&nfsmod::ReadSaldoCopiaMoney, g_copia, "copia");
#endif
    }

    // Aberto na primeira vez: o painel nao pode parecer "ausente" so porque o
    // cabecalho esta colapsado (feedback do teste da b2v4).
    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (!ImGui::CollapsingHeader("Dinheiro"))
        return;

    ImGui::Text("Garagem (0x718): %s", Format(g_garagem).c_str());
    ImGui::Text("Corrida (0x6D8): %s", Format(g_corrida).c_str());
    ImGui::Text("Copia HUD (0x720): %s", Format(g_copia).c_str());
    ImGui::TextDisabled("  enderecos: garagem=0x%llX corrida=0x%llX copia=0x%llX",
                        (unsigned long long)g_garagem.finalAddress,
                        (unsigned long long)g_corrida.finalAddress,
                        (unsigned long long)g_copia.finalAddress);
    ImGui::TextDisabled("  saldo da garagem e o campo acumulado; garagem antiga (0x6D8 sem +0x00) lia 0");

#ifdef NFSMOD_B2_SLIDER
    // Diagnóstico (somente leitura): localizar um valor nas janelas das cadeias.
    static int valorBusca = 85000000;
    ImGui::Separator();
    ImGui::Text("Diagnostico (somente leitura)");
    ImGui::InputInt("Valor atual da garagem", &valorBusca);
    static char resBusca[768] = "";
    if (ImGui::Button("Buscar valor nas cadeias")) {
        const int n = nfsmod::ScanMoneyValue(
            static_cast<std::int32_t>(valorBusca), resBusca, sizeof(resBusca));
        char linha[96];
        sprintf_s(linha, sizeof(linha), "[b2scan] valor=%d achados=%d", valorBusca, n);
        log::Info("%s", linha);
        if (n == 0) {
            sprintf_s(resBusca, sizeof(resBusca),
                      "nenhum achado nas janelas das cadeias (valor %d) - informe o valor EXATO da tela",
                      valorBusca);
        }
    }
    if (resBusca[0]) ImGui::TextWrapped("%s", resBusca);

    // Controle de dinheiro (FASE 7, portão aberto SOMENTE para dinheiro; teste).
    // A escrita acontece APENAS ao clicar em "Aplicar" - nunca no arraste.
    ImGui::Separator();
    ImGui::Text("Controle (teste de escrita - Runtime)");
    ImGui::TextDisabled("Escrita direta pode ser reassumida pela engine em <300ms ou em eventos.");

    static int garagemAlvo = 85000000;
    ImGui::SliderInt("Garagem", &garagemAlvo, 0, 2000000000);
    static char garStatus[128] = "";
    if (ImGui::Button("Aplicar garagem")) {
        const bool ok = nfsmod::WriteGaragemMoney(static_cast<std::int32_t>(garagemAlvo));
        sprintf_s(garStatus, sizeof(garStatus), "garagem -> %d: %s",
                  garagemAlvo, (ok ? "escrito e verificado" : "FALHOU (ver log [b2w])"));
    }
    if (garStatus[0]) ImGui::Text("%s", garStatus);

    static int copiaAlvo = 100000;
    ImGui::SliderInt("Copia", &copiaAlvo, 0, 2000000000);
    static char copStatus[128] = "";
    if (ImGui::Button("Aplicar copia")) {
        const bool ok = nfsmod::WriteSaldoCopiaMoney(static_cast<std::int32_t>(copiaAlvo));
        sprintf_s(copStatus, sizeof(copStatus), "copia -> %d: %s",
                  copiaAlvo, (ok ? "escrito e verificado" : "FALHOU (ver log [b2w])"));
    }
    if (copStatus[0]) ImGui::Text("%s", copStatus);

    static int corridaAlvo = 1000;
    ImGui::SliderInt("Corrida", &corridaAlvo, 0, 2000000000);
    static char corStatus[128] = "";
    if (ImGui::Button("Aplicar corrida")) {
        const bool ok = nfsmod::WriteCorridaMoney(static_cast<std::int32_t>(corridaAlvo));
        sprintf_s(corStatus, sizeof(corStatus), "corrida -> %d: %s",
                  corridaAlvo, (ok ? "escrito e verificado" : "FALHOU (ver log [b2w])"));
    }
    if (corStatus[0]) ImGui::Text("%s", corStatus);
#endif
}

} // namespace nfsmod::ui
