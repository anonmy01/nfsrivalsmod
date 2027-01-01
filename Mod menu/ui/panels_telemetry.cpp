#include "panels_telemetry.h"
#include "hud_editor.h"
#ifdef NFSMOD_LAN
#include "update_notice.h"
#endif
#ifdef NFSMOD_HARDWARE_HUD
#include "panels_performance.h"
#endif
#ifdef NFSMOD_ESP_LIVE
#include "panels_esp.h"
#include "../modules/esp_service.h"
#include "../core/esp_offsets.h"
#endif

#include "../core/telemetry_catalog.h"
#include "../core/vehicle_session.h"
#include "../core/vehicle_records.h"
#include "../core/log.h"
#include "../modules/telemetry_service.h"
#include <imgui.h>
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace nfsmod::ui {
namespace {

using namespace nfsmod::telemetry;
std::shared_ptr<const Snapshot> g_lastSnapshot;
std::uint64_t g_copiedAction = 0;
std::uint64_t g_reportedAction = 0;
std::unordered_map<std::string, int> g_writeValues;
char g_actionStatus[256] = "";
enum class Page { Home, Performance, Money, Vehicle, Advanced, Lan, Appearance, Arcade, Radar, Map };
#ifdef NFSMOD_LAN
Page g_page=Page::Lan;
#else
Page g_page=Page::Home;
#endif

const Field* FindField(const Snapshot& snapshot, const char* id, size_t* index = nullptr) {
    if (!snapshot.catalog) return nullptr;
    for (size_t i = 0; i < snapshot.catalog->fields.size(); ++i) {
        if (snapshot.catalog->fields[i].id == id) {
            if (index) *index = i;
            return &snapshot.catalog->fields[i];
        }
    }
    return nullptr;
}

const Reading* FindReading(const Snapshot& snapshot, const char* id, const Field** fieldOut = nullptr) {
    size_t index = 0;
    const Field* field = FindField(snapshot, id, &index);
    if (fieldOut) *fieldOut = field;
    if (!field || index >= snapshot.readings.size()) return nullptr;
    return &snapshot.readings[index];
}

void TextValue(const Snapshot& snapshot, const char* id) {
    const Field* field = nullptr;
    const Reading* reading = FindReading(snapshot, id, &field);
    ImGui::Text("%s: %s", field ? field->label.c_str() : id,
                (field && reading) ? ValueText(*field, *reading).c_str() : "catalogo indisponivel");
    if (reading && !reading->error.empty()) ImGui::TextDisabled("  Motivo: %s", reading->error.c_str());
}

void DrawWrite(const Snapshot& snapshot, const char* id) {
    const Field* field = nullptr;
    const Reading* reading = FindReading(snapshot, id, &field);
    if (!field || !reading) return;
    std::string deny;
    const bool allowed = CanWriteMoney(*field, &deny) && reading->bits && reading->address &&
        snapshot.identity.valid && snapshot.catalog && snapshot.catalog->valid &&
        snapshot.sequence != 0 && reading->error.empty();
    ImGui::PushID(id);
    ImGui::Separator();
    ImGui::Text("Escrita explicita: %s", field->label.c_str());
    if (!allowed) {
        ImGui::TextDisabled("Desabilitada: %s", deny.empty() ?
            (reading->error.empty() ? "amostra/identidade indisponivel" : reading->error.c_str()) : deny.c_str());
        ImGui::PopID();
        return;
    }
    int& desired = g_writeValues[field->id];
    static std::unordered_map<std::string, bool> initialized;
    if (!initialized[field->id]) {
        desired = IntValue(*reading);
        initialized[field->id] = true;
    }
    ImGui::TextDisabled("Atual %d em %s; runtime pode ser reassumido pela engine (sem persistencia).",
        IntValue(*reading), Hex(*reading->address).c_str());
    ImGui::SetNextItemWidth(180.0f);
    ImGui::InputInt("Novo int32", &desired);
    ImGui::SameLine();
    ImGui::BeginDisabled(desired < kMoneyMin || desired > kMoneyMax);
    if (ImGui::Button("Aplicar uma vez")) {
        WriteRequest request;
        request.id = field->id;
        request.catalogRevision = snapshot.catalogRevision;
        request.snapshotSequence = snapshot.sequence;
        request.sampledAtMs = snapshot.sampledAtMs;
        request.expectedAddress = *reading->address;
        request.expectedValue = IntValue(*reading);
        request.desiredValue = desired;
        if (RequestMoneyWrite(request))
            sprintf_s(g_actionStatus, "Escrita %s enfileirada; validando amostra/endereco...", id);
        else
            sprintf_s(g_actionStatus, "Escrita %s recusada: painel fechado ou fila ocupada", id);
    }
    ImGui::EndDisabled();
    ImGui::PopID();
}

void DrawSummary(const Snapshot* snapshot) {
    if (!snapshot) { ImGui::TextDisabled("Aguardando primeira amostra..."); return; }
    ImGui::Text("Leitura sob demanda: %s", snapshot->status.c_str());
    ImGui::Text("Leitor: %s | seq=%llu | intervalo=%u ms | amostra=%.2f ms",
        snapshot->workerRunning ? "ativo" : "parado",
        static_cast<unsigned long long>(snapshot->sequence),
        snapshot->catalog ? snapshot->catalog->intervalMs : 250,
        snapshot->sampleDurationMs);
    ImGui::Separator();
    ImGui::Text("Identidade: %s | %s | SizeOfImage %s",
        snapshot->identity.valid ? "validada" : "bloqueada",
        snapshot->identity.process.empty() ? "processo desconhecido" : snapshot->identity.process.c_str(),
        Hex(snapshot->identity.imageSize).c_str());
    ImGui::TextWrapped("SHA-256: %s", snapshot->identity.sha256.empty() ? "indisponível" : snapshot->identity.sha256.c_str());
    if (!snapshot->identity.error.empty()) ImGui::TextWrapped("Identidade: %s", snapshot->identity.error.c_str());
    ImGui::Separator();
    const bool hasCatalog = snapshot->catalog && snapshot->catalog->valid;
    ImGui::Text("Catálogo: %s | campos=%u | revisão=%llu",
        hasCatalog ? Utf8(snapshot->catalog->path).c_str() : "indisponivel/invalido",
        snapshot->catalog ? static_cast<unsigned>(snapshot->catalog->fields.size()) : 0,
        static_cast<unsigned long long>(snapshot->catalogRevision));
    ImGui::Text("Leituras na amostra: ponteiros=%u valores=%u prefixos compartilhados=%u",
        snapshot->stats.pointerReads, snapshot->stats.valueReads, snapshot->stats.cacheHits);
    if (ImGui::Button("Recarregar INI")) {
        sprintf_s(g_actionStatus, "%s", RequestReload() ? "Recarregamento solicitado" : "Recarregamento recusado (leitor ou fila indisponível)");
    }
    ImGui::SameLine();
    if (ImGui::Button("Copiar amostra")) {
        sprintf_s(g_actionStatus, "%s", RequestCopy(g_lastSnapshot) ? "Preparando cópia..." : "Cópia recusada (leitor ou fila indisponível)");
    }
    ImGui::SameLine();
    if (ImGui::Button("Exportar amostra")) {
        sprintf_s(g_actionStatus, "%s", RequestExport(g_lastSnapshot) ? "Exportação solicitada" : "Exportação recusada (leitor ou fila indisponível)");
    }
}

#ifdef NFSMOD_ESP_LIVE
void DrawSessionMetric(const char* label, const char* value) {
    ImGui::TableNextColumn();
    ImGui::TextDisabled("%s",label);
    ImGui::TextColored(hud::prefs.accent,"%s",value);
}

void DrawVehicleSession() {
    auto& g_vehicleSession=VehicleSession();
    ImGui::SetNextItemOpen(true,ImGuiCond_Once);
    if (!ImGui::CollapsingHeader("Telemetria da sessão")) return;
    if (ImGui::SmallButton("Zerar sessão")) g_vehicleSession.Reset();
    ImGui::SameLine();
    if (!g_vehicleSession.speedValid)
        ImGui::TextWrapped("Aguardando dados do veículo.");
    else if (g_vehicleSession.Running())
        ImGui::TextWrapped("Medição ativa até 200 km/h.");
    else if (g_vehicleSession.Armed())
        ImGui::TextWrapped("Pronto para largar. Acelere!");
    else
        ImGui::TextWrapped("Para iniciar, mantenha até 3 km/h por 0,4 s.");

    char speed[32],maximum[32],distance[32],acceleration[32];
    char zeroToHundred[32],zeroToTwoHundred[32],hundredToTwoHundred[32],peaks[32];
    if (g_vehicleSession.speedValid) sprintf_s(speed,"%.0f km/h",g_vehicleSession.speedKmh);
    else sprintf_s(speed,"N/D");
    if (g_vehicleSession.maximumSpeedValid) sprintf_s(maximum,"%.0f km/h",g_vehicleSession.maximumSpeedKmh);
    else sprintf_s(maximum,"--");
    if (g_vehicleSession.distanceKilometers<1.0)
        sprintf_s(distance,"%.0f m",g_vehicleSession.distanceKilometers*1000.0);
    else sprintf_s(distance,"%.2f km",g_vehicleSession.distanceKilometers);
    if (g_vehicleSession.accelerationValid)
        sprintf_s(acceleration,"%.2f G",g_vehicleSession.accelerationMetersPerSecondSquared/9.80665);
    else sprintf_s(acceleration,"N/D");
    if (g_vehicleSession.bestZeroToHundredValid)
        sprintf_s(zeroToHundred,"%.2f s",g_vehicleSession.bestZeroToHundredSeconds);
    else sprintf_s(zeroToHundred,"--");
    if (g_vehicleSession.bestZeroToTwoHundredValid)
        sprintf_s(zeroToTwoHundred,"%.2f s",g_vehicleSession.bestZeroToTwoHundredSeconds);
    else sprintf_s(zeroToTwoHundred,"--");
    if (g_vehicleSession.bestHundredToTwoHundredValid)
        sprintf_s(hundredToTwoHundred,"%.2f s",g_vehicleSession.bestHundredToTwoHundredSeconds);
    else sprintf_s(hundredToTwoHundred,"--");
    const double peakAcceleration=g_vehicleSession.peakAccelerationValid?
        g_vehicleSession.peakAccelerationMetersPerSecondSquared/9.80665:0;
    const double peakDeceleration=g_vehicleSession.peakDecelerationValid?
        g_vehicleSession.peakDecelerationMetersPerSecondSquared/9.80665:0;
    if (g_vehicleSession.peakAccelerationValid || g_vehicleSession.peakDecelerationValid)
        sprintf_s(peaks,"+%.2f / %.2f G",peakAcceleration,peakDeceleration);
    else sprintf_s(peaks,"--");

    const int columns=ImGui::GetContentRegionAvail().x>=ImGui::CalcTextSize("Picos acel./freio   ").x*4 ? 4 : 2;
    if (ImGui::BeginTable("session_vehicle_metrics",columns,ImGuiTableFlags_SizingStretchSame)) {
        DrawSessionMetric("Velocidade",speed);
        DrawSessionMetric("Máxima",maximum);
        DrawSessionMetric("Distância",distance);
        DrawSessionMetric("Aceleração",acceleration);
        ImGui::TableNextRow();
        DrawSessionMetric("Melhor 0-100",zeroToHundred);
        DrawSessionMetric("Melhor 0-200",zeroToTwoHundred);
        DrawSessionMetric("Melhor 100-200",hundredToTwoHundred);
        DrawSessionMetric("Picos acel./freio",peaks);
        if (g_vehicleSession.bestBrakingMetersValid)
            sprintf_s(peaks,"%.1f m",g_vehicleSession.bestBrakingMeters);
        else sprintf_s(peaks,"--");
        ImGui::TableNextRow();
        DrawSessionMetric("Frenagem 100-0",peaks);
        ImGui::EndTable();
    }
    ImGui::TextWrapped("Estimativas pela velocidade do jogo. Trocar de carro zera a sessão. Frenagem 100-0: parada mais curta, descartadas paradas abaixo de 10 m (colisão).");

    // PATCH 15.30: recordes por modelo, salvos junto dos arquivos do mod e
    // mantidos entre sessões. A chave é o nome do modelo do jogo.
    const char* model=nullptr;
    if (const auto* snapshot=CurrentVehicleSnapshot(); snapshot && snapshot->selectionValidated && snapshot->managerIdentity)
        for (const auto& entity:snapshot->entities)
            if (entity.selected && !entity.model.empty()) { model=entity.model.c_str(); break; }
    if (model) {
        if (const auto* entry=Records().Find(model)) {
            char saved[6][32];
            if (entry->zeroToHundredMs) sprintf_s(saved[0],"%.2f s",entry->zeroToHundredMs/1000.0);
            else sprintf_s(saved[0],"--");
            if (entry->zeroToTwoHundredMs) sprintf_s(saved[1],"%.2f s",entry->zeroToTwoHundredMs/1000.0);
            else sprintf_s(saved[1],"--");
            if (entry->hundredToTwoHundredMs) sprintf_s(saved[2],"%.2f s",entry->hundredToTwoHundredMs/1000.0);
            else sprintf_s(saved[2],"--");
            if (entry->brakingCentimeters) sprintf_s(saved[3],"%.1f m",entry->brakingCentimeters/100.0);
            else sprintf_s(saved[3],"--");
            if (entry->topSpeedDeciKmh) sprintf_s(saved[4],"%.0f km/h",entry->topSpeedDeciKmh/10.0);
            else sprintf_s(saved[4],"--");
            ImGui::Separator();
            ImGui::Text("Recordes salvos — %s",model);
            if (ImGui::BeginTable("saved_vehicle_records",columns,ImGuiTableFlags_SizingStretchSame)) {
                DrawSessionMetric("Melhor 0-100",saved[0]);
                DrawSessionMetric("Melhor 0-200",saved[1]);
                DrawSessionMetric("Melhor 100-200",saved[2]);
                ImGui::TableNextRow();
                DrawSessionMetric("Frenagem 100-0",saved[3]);
                DrawSessionMetric("Velocidade máxima",saved[4]);
                ImGui::EndTable();
            }
            if (ImGui::SmallButton("Apagar recordes deste modelo")) {
                Records().Clear(model);
                if (!SaveRecords()) log::Info("[esp-live] falha ao salvar recordes");
            }
        }
    }
}
#endif

void DrawHome(const Snapshot* snapshot) {
    ImGui::Text("Painel principal");
    ImGui::TextDisabled("Resumo curto. Use a lista lateral para abrir cada área.");
    ImGui::Separator();
    if (!snapshot) {
        ImGui::TextDisabled("Telemetria aguardando a primeira leitura.");
    } else {
        ImGui::Text("Estado: %s",snapshot->identity.valid?"Conectado ao jogo":"Leitura indisponível");
        ImGui::Text("Amostra: %s | duração %.2f ms",snapshot->status.c_str(),snapshot->sampleDurationMs);
        if (snapshot->catalog)
            ImGui::Text("Campos lidos: %u",static_cast<unsigned>(snapshot->catalog->fields.size()));
    }
    ImGui::Spacing();
    ImGui::TextWrapped("Abra Telemetria para consultar o veículo, o desempenho e os dados avançados.");
    if (g_actionStatus[0]) {
        ImGui::Separator();
        ImGui::TextWrapped("Última ação: %s",g_actionStatus);
    }
}

#ifdef NFSMOD_ESP_LIVE
bool g_showMph=false;
// PATCH 15.20: static-study fields (nfs14estudos). Everything here is read-only
// and individually gated; pending values show as indisponivel instead of zero.
void DrawSelectedDetails(const esp::Entity& selected,const esp::Snapshot& live) {
    ImGui::Separator();
    ImGui::TextDisabled("Campos 15.20 (estudo estático; confirmação em pista pendente)");
    if (!selected.model.empty()) {
        ImGui::Text("Modelo: %s",selected.model.c_str());
        if (!selected.nameId.empty()) ImGui::TextDisabled("  NameId: %s",selected.nameId.c_str());
    }
    if (selected.speedKmhValid) {
        ImGui::Text("Velocidade física: %.0f km/h%s",selected.speedKmh,g_showMph?"":" ");
        if (g_showMph) {
            const float mph=selected.speedKmh*esp::off::MphPerMs/3.6f;
            ImGui::SameLine(); ImGui::Text("(%.0f mph)",mph);
        }
        ImGui::SameLine();
        ImGui::Checkbox("mph",&g_showMph);
    }
    if (selected.nitroRealValid) {
        if (selected.nitroCapacity>0)
            ImGui::Text("Nitro real: %.2f / %.1f (%.0f%%)",selected.nitroQuantity,
                selected.nitroCapacity,100.f*selected.nitroQuantity/selected.nitroCapacity);
        else ImGui::Text("Nitro real: %.2f (capacidade N/D)",selected.nitroQuantity);
        ImGui::TextDisabled("  consumo acum. %.2f | recarga acum. %.2f | estado %u | barra UI %.0f%%",
            selected.nitroConsumption,selected.nitroRecharge,selected.nitroState,selected.nitro);
    } else ImGui::TextDisabled("Nitro real: indisponível nesta amostra");
    if (selected.nitroBuildupValid) {
        ImGui::TextDisabled("  ganho por velocidade: limiar %.1f km/h%s",
            selected.nitroHighSpeedThreshold,
            selected.speedKmhValid && selected.speedKmh>=selected.nitroHighSpeedThreshold?" — acima":" — abaixo");
        ImGui::TextDisabled("  drift %.2f | rascunho %.2f | rasante %.2f/%.2f | derrubada %.2f | colisão %.2f s",
            selected.nitroBoostDrift,selected.nitroBoostDraft,selected.nitroBoostNearMiss,
            selected.nitroBoostNearMissOncoming,selected.nitroBoostTakedown,selected.nitroCollisionDisable);
    }
    if (selected.healthCandidateValid)
        ImGui::Text("Vida (instância): %.0f / %.0f",selected.healthCandidate,selected.healthMaximumCandidate);
    else if (selected.healthAltValid)
        ImGui::Text("Vida (fallback S+0x2D0): %.0f / %.0f",selected.healthAltCurrent,selected.healthAltMaximum);
    // PATCH 15.30 fase D: campos vivos de 19/12 (docs/FASE_D_ENTRADA_VIVA).
    ImGui::Separator();
    ImGui::TextDisabled("Campos 15.30 (fase D; entrada viva ainda candidata)");
    if (selected.nosUseValid)
        ImGui::Text("Nitro em uso: %s",selected.nosUse?"SIM":"não");
    else ImGui::TextDisabled("Nitro em uso: indisponível nesta amostra");
    if (selected.nosTorqueFactorValid)
        ImGui::TextDisabled("  fator de resultado: %.3f",selected.nosTorqueFactor);
    if (selected.nosConfigExtraValid)
        ImGui::TextDisabled("  ficha: torque x%.2f | aderência +%.2f | portão Data: %s",
            selected.nosTorqueBoost,selected.nosGripIncrease,
            selected.nosDataGateOk?"ok":"falhou");
    if (selected.speedScalarValid)
        ImGui::Text("Velocidade escalar: %.1f m/s (%.0f km/h)%s",
            selected.speedScalarMps,selected.speedScalarMps*3.6f,
            selected.speedSignedMps<-0.5f?" — ré":"");
    if (selected.engineRotationValid)
        ImGui::TextDisabled("  rotação do motor (cand.): %.0f",std::fabs(selected.engineRotation));
    if (selected.brakeForceValid)
        ImGui::TextDisabled("  força de frenagem: %.1f",selected.brakeForceLong);
    if (selected.liveInputValid)
        ImGui::Text("Entrada viva: direção %+.2f | freio %.2f | acelerador %+.2f",
            selected.steerInput,selected.brakeInput,selected.throttleAxis);
    else ImGui::TextDisabled("Entrada viva: indisponível nesta amostra");
    if (selected.weaponsValid && !selected.weapons.empty()) {
        if (ImGui::TreeNode("Poderes equipados")) {
            for (const auto& weapon:selected.weapons) {
                ImGui::BulletText("%s — nível %u, slot %u, recarga config %.2f s%s",
                    weapon.name.c_str(),weapon.level,weapon.slot,weapon.cooldown,
                    weapon.holdAndRelease?" | segurar e soltar":"");
            }
            ImGui::TreePop();
            ImGui::TextDisabled("Recarga exibida é configuração por upgrade; contador vivo ainda não resolvido.");
        }
    } else ImGui::TextDisabled("Poderes equipados: indisponível nesta amostra");
    if (live.cameraParamsValid) {
        ImGui::TextDisabled("Câmera: FOV %.2f rad (%.1f°) | near %.1f | far %.1f | aspecto %.3f%s",
            live.cameraFovRadians,live.cameraFovRadians*57.29578f,live.cameraNear,live.cameraFar,
            live.cameraAspect,live.cameraRebuilt?" | VP reconstruída":"");
    }
}
#endif

#ifdef NFSMOD_ESP_LIVE
void DriveCharts() {
    if (ImGui::CollapsingHeader("Gráficos ao vivo",ImGuiTreeNodeFlags_DefaultOpen)) {
        const auto& history=VehicleSession().recent;
        if (history.count<2) ImGui::TextDisabled("Aguardando amostras contínuas na pista.");
        else {
            const auto& end=history.Get(history.count-1);
            ImGui::Text("Últimos %.1f s    Média %.1f km/h",(end.at-history.Get(0).at)*.001,history.Mean());
            const float width=std::max(180.f,ImGui::GetWindowWidth()-ImGui::GetStyle().WindowPadding.x*2-12);
            for(int series=0;series<2;++series) {
                float extent=series?4.f:120.f;
                for(int i=0;i<history.count;++i) {
                    const auto& s=history.Get(i);
                    if (!series || s.measured) extent=std::max(extent,series?std::abs(s.acceleration):s.speed);
                }
                auto* d=ImGui::GetWindowDrawList();
                const auto color=series?IM_COL32(255,184,95,255):hud::Accent();
                if (!series) ImGui::Text("Velocidade   %.1f km/h",end.speed);
                else if (end.measured) ImGui::Text("Aceleração   %+.2f m/s²    %+.2f g",end.acceleration,end.acceleration/9.80665f);
                else ImGui::TextDisabled("Aceleração indisponível");
                const auto origin=ImGui::GetCursorScreenPos();
                ImGui::Dummy({width,74});
                d->AddRectFilled(origin,{origin.x+width,origin.y+74},IM_COL32(29,44,58,195),5);
                const float baseline=origin.y+(series?37:69);
                d->AddLine({origin.x,baseline},{origin.x+width,baseline},hud::rule);
                ImVec2 previous{};
                bool valid=false;
                const auto span=end.at-history.Get(0).at;
                for(int i=0;i<history.count;++i) {
                    const auto& s=history.Get(i);
                    const float x=origin.x+width*float(s.at-history.Get(0).at)/float(span);
                    const float y=baseline-(series?32.f*s.acceleration:64.f*s.speed)/extent;
                    if (series && !s.measured) {valid=false;continue;}
                    if (valid) d->AddLine(previous,{x,y},color,2);
                    previous={x,y}; valid=true;
                }
                if (ImGui::IsItemHovered()) {
                    const auto cursor=ImGui::GetMousePos().x-origin.x;
                    const auto t=history.Get(0).at+std::uint64_t(std::clamp(cursor/width,0.f,1.f)*float(span));
                    int i=0; while (i+1<history.count && history.Get(i+1).at<=t) ++i;
                    const auto& s=history.Get(i);
                    if (!series || s.measured) ImGui::SetTooltip("Há %.1f s   %.2f %s",(end.at-s.at)*.001,
                        series?s.acceleration:s.speed,series?"m/s²":"km/h");
                }
            }
        }
    }
    if (ImGui::CollapsingHeader("Comparar recordes por modelo")) {
        static int metric=0;
        ImGui::SetNextItemWidth(-1);
        ImGui::Combo("##recordMetric",&metric,"Velocidade máxima\0Zero a 100\0Zero a 200\0De 100 a 200\0Frenagem 100 a 0\0");
        auto score=[&](const auto& row) {
            const unsigned values[]={row.topSpeedDeciKmh,row.zeroToHundredMs,row.zeroToTwoHundredMs,
                row.hundredToTwoHundredMs,row.brakingCentimeters};
            return values[metric];
        };
        auto rows=Records().entries;
        std::stable_sort(rows.begin(),rows.end(),[&](const auto& a,const auto& b){
            return metric?score(a)<score(b):score(a)>score(b);
        });
        unsigned first=0,rank=0;
        for(const auto& row:rows) if (row.model[0] && score(row)) {
            const auto value=score(row);
            if (!first) first=value;
            const double unit=!metric?.1:metric==4?.01:.001;
            ImGui::TextWrapped("%u. %s   %.3f %s   (%+.3f)",++rank,row.model,value*unit,!metric?"km/h":metric==4?"m":"s",
                (double(value)-first)*unit);
        }
        if (!rank) ImGui::TextDisabled("Nenhuma marca nesta categoria.");
        else ImGui::TextDisabled("Diferença em relação ao primeiro lugar.");
    }
}
#endif
void DrawVehiclePage(const Snapshot* snapshot) {
#ifdef NFSMOD_ESP_LIVE
    DriveCharts();
#endif
    ImGui::Text("Veículo e radar");
    ImGui::TextDisabled("F%d lista de proximidade | F%d diagnóstico | F%d desempenho",hud::prefs.shortcuts[1],hud::prefs.shortcuts[2],hud::prefs.shortcuts[3]);
    ImGui::Separator();
#ifdef NFSMOD_ESP_LIVE
    const auto* live=CurrentVehicleSnapshot();
    if (live) {
        const auto now=GetTickCount64();
        const bool fresh=now>=live->at && now-live->at<250;
        ImGui::Text("Leitura do jogo: %s",fresh?"atual":"aguardando nova amostra");
        ImGui::Text("Veículos validados: %u | descartados: %u",
            static_cast<unsigned>(live->entities.size()),live->rejected);
        if (live->selectionValidated) {
            const auto selected=std::find_if(live->entities.begin(),live->entities.end(),
                [](const auto& item){return item.selected;});
            if (selected!=live->entities.end()) {
                ImGui::Text("Selecionado: %s",selected->model.empty()?"modelo N/D":selected->model.c_str());
                DrawSelectedDetails(*selected,*live);
            } else ImGui::TextDisabled("Seleção validada; entidade selecionada não incluída nesta amostra.");
        } else ImGui::TextDisabled("Veículo selecionado ainda não validado.");
    } else ImGui::TextDisabled("Leitor de veículos aguardando amostra.");
    DrawVehicleSession();
    ImGui::Spacing();
#ifndef NFSMOD_LAN
    nfsmod::ui::DrawEspControls();
#endif
#else
    ImGui::TextDisabled("Leitor de veículos indisponível nesta variante.");
#endif
    if (snapshot) {
        ImGui::Separator();
        ImGui::Text("Catálogo do veículo");
        ImGui::TextDisabled("Valores catalogados são dados estáticos/candidatos; não equivalem automaticamente ao estado atual.");
        TextValue(*snapshot,"vehicle_health");
        TextValue(*snapshot,"vehicle_nitro");
        TextValue(*snapshot,"vehicle_speed");
    }
}

void DrawNavigationItem(const char* label,Page page) {
    const float u=hud::menuScale;
    const auto p=ImGui::GetCursorScreenPos();
    const float w=ImGui::GetContentRegionAvail().x;
    const bool active=page==g_page || (page==Page::Home && (g_page==Page::Money || g_page==Page::Arcade)) ||
        (page==Page::Vehicle && (g_page==Page::Advanced || g_page==Page::Performance));
    if (ImGui::InvisibleButton(label,{w,68*u})) g_page=page;
    auto* d=ImGui::GetWindowDrawList();
    static std::array<float,10> highlights{};
    auto& level=highlights[int(page)];
    level=hud::Ease(level,active?1.f:ImGui::IsItemHovered()?.5f:0.f,ImGui::GetIO().DeltaTime);
    if (level>.01f) {
        const auto a=hud::Tint(hud::prefs.accent,.28f*level);
        const auto b=hud::Tint(hud::prefs.accent,0);
        d->AddRectFilledMultiColor(p,{p.x+w,p.y+68*u},a,b,b,a);
        if (active) d->AddRectFilled(p,{p.x+6*u,p.y+68*u},hud::Accent(),4*u);
    }
    auto pt=[&](float x,float y){return ImVec2(p.x+(40+x)*u,p.y+(34+y)*u);};
    const ImU32 ink=IM_COL32(250,252,255,255);
    auto line=[&](float x,float y,float a,float b){ d->AddLine(pt(x,y),pt(a,b),ink,2*u); };
    auto ring=[&](float radius){d->AddCircle(pt(0,0),radius*u,ink,32,2*u);};
    switch(page) {
    case Page::Home:
        line(-14,-1,0,-14); line(0,-14,14,-1); line(-10,-5,-10,12); line(-10,12,-3,12);
        line(-3,12,-3,3); line(-3,3,3,3); line(3,3,3,12); line(3,12,10,12); line(10,12,10,-5); break;
    case Page::Lan:
        d->AddRect(pt(-5,-14),pt(5,-6),ink,1,2*u); line(0,-6,0,0); line(-10,0,10,0);
        for (float x:{-10.f,0.f,10.f}) {line(x,0,x,6); d->AddRect(pt(x-3,6),pt(x+3,13),ink,1,2*u);} break;
    case Page::Map:
        for(int i=0;i<4;++i) line(-14.f+9*i,i%2?-13.f:-8.f,-14.f+9*i,i%2?8.f:13.f);
        for(float h:{-8.f,13.f}) {line(-14,h,-5,h-5); line(-5,h-5,4,h); line(4,h,13,h-5);} break;
    case Page::Vehicle:
        line(-16,1,-9,1); line(-9,1,-4,-13); line(-4,-13,4,13); line(4,13,9,0); line(9,0,16,0); break;
    case Page::Radar:
        for(float radius:{8.f,14.f}) {
            d->PathArcTo(pt(0,0),radius*u,1.94f,7.48f,32);
            d->PathStroke(ink,2*u);
        }
        d->AddCircleFilled(pt(0,0),2.5f*u,ink); break;
    case Page::Appearance:
        ring(5);
        for(int i=0;i<32;++i) {
            const float r=(i%4==1 || i%4==2)?15.f:11.5f;
            d->PathLineTo(pt(r*std::cos(i*.19635f),r*std::sin(i*.19635f)));
        }
        d->PathStroke(ink,2*u,ImDrawFlags_Closed); break;
    default: break;
    }
    ImGui::PushFont(hud::regular,28*u);
    d->AddText(pt(41,-15),ink,label);
    ImGui::PopFont();
}

void DrawMoney(const Snapshot& snapshot) {
    DrawWrite(snapshot, "money_fixed");
    if (ImGui::CollapsingHeader("Outros saldos e valores de corrida")) {
        DrawWrite(snapshot, "money_variable");
        DrawWrite(snapshot, "money_race");
        DrawWrite(snapshot, "money_race_copy");
    }
    ImGui::Spacing();
    if (!ImGui::CollapsingHeader("Detalhes técnicos dos saldos")) return;
    ImGui::TextWrapped("Os offsets catalogados são uma cadeia por dereferencia. C++ usa o campo final diretamente; a trilha Python inclui o hop 0x0 para P. Os dois percursos não são intercambiáveis.");
    if (ImGui::BeginTable("money_slots", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
        ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("Slot / percurso");
        ImGui::TableSetupColumn("Cadeia catalogada");
        ImGui::TableSetupColumn("Valor");
        ImGui::TableSetupColumn("Endereço final");
        ImGui::TableHeadersRow();
        const char* ids[] = {"money_fixed", "money_variable", "money_race", "money_race_copy", "money_aux_cpp"};
        for (const char* id : ids) {
            const Field* field = nullptr;
            const Reading* reading = FindReading(snapshot, id, &field);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextWrapped("%s", field ? MoneyRole(*field) : id);
            if (field) ImGui::TextDisabled("%s | %s", field->id.c_str(), field->writeMode.empty() ? "somente leitura" : field->writeMode.c_str());
            ImGui::TableSetColumnIndex(1);
            ImGui::TextWrapped("%s", field ? PathText(*field).c_str() : "não catalogado");
            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%s", field && reading ? ValueText(*field, *reading).c_str() : "indisponível");
            if (reading && !reading->error.empty()) ImGui::TextDisabled("%s", reading->error.c_str());
            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%s", reading && reading->address ? Hex(*reading->address).c_str() : "--");
        }
        ImGui::EndTable();
    }
    ImGui::Separator();
    ImGui::Text("Percursos correspondentes (sem alias implícito):");
    ImGui::BulletText("C++ saldo fixo: M+0x1D964E8 -> D+0x70 -> D+0x90 -> D+0x718 = C+0x718");
    ImGui::BulletText("C++ saldo variável/copia: M+0x1D964E8 -> D+0x70 -> D+0x90 -> D+0x720 = C+0x720");
    ImGui::BulletText("Python saldo variável alias: M+0x1D964E8 -> D+0x70 -> D+0x90 -> D+0x0 -> D+0x718 = P+0x718 (sem slot INI separado)");
    ImGui::BulletText("Python corrida/copia: D+0x70 -> D+0x90 -> D+0x0 -> D+0x6D8 / D+0x720");
    ImGui::BulletText("money_aux_cpp C+0x6D8 e somente leitura: semantic=candidate, papel não confirmado.");
    ImGui::TextDisabled("Escrita valida por ID e cadeia, compara endereco + valor amostrado, faixa 0..2000000000, CAS int32; nunca persiste jogo salvo.");
}

void DrawCandidates(const Snapshot& snapshot) {
    if (!snapshot.catalog) return;
    unsigned number = 0;
    for (size_t i = 0; i < snapshot.catalog->fields.size(); ++i) {
        const Field& field = snapshot.catalog->fields[i];
        if (field.group != "candidatos") continue;
        ++number;
        ImGui::PushID(static_cast<int>(i));
        ImGui::Text("#%u | %s | %s", number, field.label.c_str(), field.type == ValueType::Float32 ? "float32" : "int32");
        const Reading empty;
        const Reading& reading = i < snapshot.readings.size() ? snapshot.readings[i] : empty;
        ImGui::SameLine();
        ImGui::Text("= %s", ValueText(field, reading).c_str());
        ImGui::TextDisabled("  %s | ativo=%s | somente leitura", PathText(field).c_str(), field.enabled ? "sim" : "não");
        if (!reading.error.empty()) ImGui::TextDisabled("  Motivo: %s", reading.error.c_str());
        ImGui::PopID();
    }
    if (!number) ImGui::TextDisabled("Nenhum candidato no catálogo.");
}

void DrawPointers(const Snapshot& snapshot) {
    if (!snapshot.catalog) return;
    if (!ImGui::BeginTable("pointer_paths", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
        ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY, ImVec2(0, 380))) return;
    ImGui::TableSetupColumn("ID / campo");
    ImGui::TableSetupColumn("Cadeia");
    ImGui::TableSetupColumn("Endereço / valor");
    ImGui::TableHeadersRow();
    for (size_t i = 0; i < snapshot.catalog->fields.size(); ++i) {
        const Field& field = snapshot.catalog->fields[i];
        ImGui::PushID(field.id.c_str());
        const Reading empty;
        const Reading& reading = i < snapshot.readings.size() ? snapshot.readings[i] : empty;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("%s", field.id.c_str());
        if (ImGui::SmallButton("Saltos")) ImGui::OpenPopup("hops");
        if (ImGui::BeginPopup("hops")) {
            ImGui::TextWrapped("%s", PathText(field).c_str());
            for (size_t hop = 0; hop < reading.hops.size(); ++hop) {
                const Hop& item = reading.hops[hop];
                ImGui::Text("%u: D(%s)=%s %s -> %s %s", static_cast<unsigned>(hop + 1),
                    Hex(item.source).c_str(), item.pointer ? Hex(*item.pointer).c_str() : "--",
                    SignedHex(item.offset).c_str(), item.next ? Hex(*item.next).c_str() : "--",
                    item.error.c_str());
            }
            if (reading.hops.empty()) ImGui::Text("Sem saltos: %s", reading.error.c_str());
            ImGui::EndPopup();
        }
        ImGui::TableSetColumnIndex(1);
        ImGui::TextWrapped("%s", PathText(field).c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::Text("%s | %s", reading.address ? Hex(*reading.address).c_str() : "--",
            ValueText(field, reading).c_str());
        if (!reading.error.empty()) ImGui::TextDisabled("%s", reading.error.c_str());
        ImGui::PopID();
    }
    ImGui::EndTable();
}

void DrawDiagnostics(const Snapshot& snapshot) {
    ImGui::Text("Estado: %s", snapshot.status.c_str());
    ImGui::Text("Amostra %llu | catálogo %llu | tick %llu | duração %.3f ms",
        static_cast<unsigned long long>(snapshot.sequence),
        static_cast<unsigned long long>(snapshot.catalogRevision),
        static_cast<unsigned long long>(snapshot.sampledAtMs), snapshot.sampleDurationMs);
    ImGui::Text("Leitor %s | leituras de ponteiro %u | valores %u | cache compartilhado %u",
        snapshot.workerRunning ? "ativo" : "encerrado", snapshot.stats.pointerReads,
        snapshot.stats.valueReads, snapshot.stats.cacheHits);
    ImGui::Separator();
    if (!snapshot.identity.error.empty()) ImGui::TextWrapped("Identidade: %s", snapshot.identity.error.c_str());
    if (snapshot.catalog) {
        ImGui::Text("Catálogo: %s", Utf8(snapshot.catalog->path).c_str());
        for (const auto& issue : snapshot.catalog->diagnostics) ImGui::BulletText("%s", issue.c_str());
    } else ImGui::TextDisabled("Catálogo não carregado ainda. Abra o overlay para iniciar leitura sob demanda.");
    ImGui::Separator();
    if (snapshot.catalog) {
        for (size_t i = 0; i < snapshot.catalog->fields.size(); ++i) {
            const Field& field = snapshot.catalog->fields[i];
            if (i >= snapshot.readings.size() || snapshot.readings[i].error.empty()) continue;
            ImGui::TextWrapped("%s: %s", field.id.c_str(), snapshot.readings[i].error.c_str());
        }
    }
}

} // namespace

void DrawTelemetryPanel() {
    const auto fresh = nfsmod::telemetry::TrySnapshot();
    if (fresh) g_lastSnapshot = fresh;
    if (g_lastSnapshot && g_lastSnapshot->actionSequence != g_reportedAction &&
        !g_lastSnapshot->actionMessage.empty()) {
        g_reportedAction = g_lastSnapshot->actionSequence;
        sprintf_s(g_actionStatus, "%s", g_lastSnapshot->actionMessage.c_str());
    }
    if (g_lastSnapshot && g_lastSnapshot->clipboardText &&
        g_lastSnapshot->actionSequence > g_copiedAction) {
        ImGui::SetClipboardText(g_lastSnapshot->clipboardText->c_str());
        g_copiedAction = g_lastSnapshot->actionSequence;
        sprintf_s(g_actionStatus, "%s", "Amostra copiada para a área de transferência");
    }
    const float u=hud::menuScale;
    const float height=std::max(100.f,ImGui::GetContentRegionAvail().y-26*u);
    const float rail=220*u;
    const auto pos=ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddLine({pos.x+rail,pos.y},{pos.x+rail,pos.y+height},hud::rule);
    ImGui::PushStyleColor(ImGuiCol_ChildBg,IM_COL32(0,0,0,0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{14*u,6*u});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,height<470*u?3*u:10*u});
    ImGui::BeginChild("telemetry_navigation",{rail,height},ImGuiChildFlags_AlwaysUseWindowPadding);
    DrawNavigationItem("Início",Page::Home);
#ifdef NFSMOD_LAN
    DrawNavigationItem("LAN",Page::Lan);
    DrawNavigationItem("Radar",Page::Radar);
    DrawNavigationItem("Mapa",Page::Map);
#endif
    DrawNavigationItem("Telemetria",Page::Vehicle);
    DrawNavigationItem("Ajustes",Page::Appearance);
#ifdef NFSMOD_LAN
    if (hud::prefs.updates && updates::result.load()==0) updates::Start();
    const int available=updates::result.load();
    if (available>updates::Installed()) ImGui::TextColored(hud::prefs.accent,"Nova versão %d.%d",available/1000,available%1000);
#endif
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::SameLine(0,0);
    ImGui::PushID(int(g_page));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{40*u,2*u});
    ImGui::BeginChild("telemetry_content",{0,height},ImGuiChildFlags_AlwaysUseWindowPadding,ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    static Page previous=g_page;
    static double changed=-1;
    if (previous!=g_page) {previous=g_page;changed=ImGui::GetTime();}
    const float fade=hud::prefs.reducedMotion?1.f:std::clamp(float((ImGui::GetTime()-changed)/.16),0.f,1.f);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha,.65f+.35f*fade);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY()+6*(1-fade));
    if (g_page!=Page::Lan) {
        const char* title=g_page==Page::Home?"Início":g_page==Page::Radar?"Radar":g_page==Page::Map?"Mapa":
            g_page==Page::Appearance?"Ajustes":g_page==Page::Arcade?"Arcade":g_page==Page::Money?"Dinheiro":
            g_page==Page::Advanced?"Avançado":g_page==Page::Performance?"Desempenho":"Telemetria";
        ImGui::PushFont(hud::regular,54*u);
        ImGui::TextUnformatted(title);
        ImGui::PopFont();
        if (g_page==Page::Home || g_page==Page::Arcade || g_page==Page::Money) {
            if (ImGui::Button("Resumo")) g_page=Page::Home;
#ifdef NFSMOD_LAN
            ImGui::SameLine(); if (ImGui::Button("Arcade")) g_page=Page::Arcade;
#endif
            ImGui::SameLine(); if (ImGui::Button("Dinheiro")) g_page=Page::Money;
        } else if (g_page==Page::Vehicle || g_page==Page::Performance || g_page==Page::Advanced) {
            if (ImGui::Button("Veículo")) g_page=Page::Vehicle;
#ifdef NFSMOD_HARDWARE_HUD
            ImGui::SameLine(); if (ImGui::Button("Desempenho")) g_page=Page::Performance;
#endif
            ImGui::SameLine(); if (ImGui::Button("Avançado")) g_page=Page::Advanced;
        }
    }
    switch(g_page) {
#ifdef NFSMOD_LAN
    case Page::Radar: DrawEspControls(); break;
    case Page::Map: DrawMapControls(); break;
#endif
    case Page::Appearance:
        if (ImGui::BeginTabBar("interface_tabs",ImGuiTabBarFlags_FittingPolicyScroll)) {
            if (ImGui::BeginTabItem("Aparência")) {hud::Appearance(); ImGui::EndTabItem();}
            if (ImGui::BeginTabItem("Perfis")) {hud::Profiles(); ImGui::EndTabItem();}
            if (ImGui::BeginTabItem("Atalhos")) {hud::Shortcuts(); ImGui::EndTabItem();}
#ifdef NFSMOD_LAN
            if (ImGui::BeginTabItem("Atualizações")) {updates::Panel(); ImGui::EndTabItem();}
#endif
            ImGui::EndTabBar();
        }
        break;
    case Page::Home:
        DrawHome(g_lastSnapshot.get());
        break;
    case Page::Performance:
#ifdef NFSMOD_HARDWARE_HUD
        ImGui::Text("Desempenho do PC e do jogo");
        ImGui::TextDisabled("Valores separados por hardware; sensores sem suporte aparecem como N/D.");
        ImGui::Separator();
        hud::Report();
        DrawPerformancePanel();
#else
        ImGui::TextDisabled("Painel de desempenho indisponível nesta variante.");
#endif
        break;
    case Page::Money:
        ImGui::Text("Carteira e dinheiro");
        ImGui::TextDisabled("Escrita apenas por ação explícita; não persiste no jogo salvo.");
        ImGui::Separator();
        if (g_actionStatus[0]) ImGui::TextWrapped("Última ação: %s",g_actionStatus);
        if (g_lastSnapshot) DrawMoney(*g_lastSnapshot);
        else ImGui::TextDisabled("Aguardando leitura.");
        break;
    case Page::Vehicle:
        DrawVehiclePage(g_lastSnapshot.get());
        break;
#ifdef NFSMOD_LAN
    case Page::Lan:
        DrawLanControls();
        break;
    case Page::Arcade:
        DrawArcade();
        break;
#endif
    case Page::Advanced:
        ImGui::Text("Dados técnicos");
        ImGui::TextDisabled("Candidatos e endereços são material de investigação, não valores confirmados.");
        ImGui::Separator();
        if (ImGui::BeginTabBar("advanced_tabs")) {
            if (ImGui::BeginTabItem("Resumo técnico")) {
                DrawSummary(g_lastSnapshot.get());
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Candidatos")) {
                if (g_lastSnapshot) DrawCandidates(*g_lastSnapshot);
                else ImGui::TextDisabled("Aguardando leitura.");
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Ponteiros")) {
                if (g_lastSnapshot) DrawPointers(*g_lastSnapshot);
                else ImGui::TextDisabled("Aguardando leitura.");
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Diagnóstico")) {
                if (g_lastSnapshot) DrawDiagnostics(*g_lastSnapshot);
                else ImGui::TextDisabled("Aguardando leitura.");
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
        break;
    }
    ImGui::PopStyleVar();
    ImGui::EndChild();
    ImGui::PopID();
}

} // namespace nfsmod::ui
