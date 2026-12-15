#pragma once
// ============================================================================
// nfsmod — painel ImGui do módulo DINHEIRO (rótulos "Garagem" e "Corrida")
//
// Este arquivo depende do ImGui (dependência clonada na FASE 5) e será
// chamado pelo loop de render do overlay (hook DX11 — FASE 6).
// As leituras são limitadas a ~10 amostras/s (kReadIntervalMs = 100 ms).
// ============================================================================
namespace nfsmod::ui {

// Desenha a seção "Dinheiro". Chame a cada frame do overlay.
// Falha de cadeia => exibe "indisponível" (nunca zero nem lixo) e registra
// o motivo no log uma única vez por mensagem nova.
void DrawDinheiroPanel();

} // namespace nfsmod::ui
