#pragma once
// ============================================================================
// nfsmod - overlay ImGui (Fase 6)
// B1: janela de teste (nenhuma leitura do jogo). B2: + painel de dinheiro
//     (somente leitura, define NFSMOD_B2).
// Regras:
// - Nenhum hook de teclado global (Insert via GetAsyncKeyState dentro do Present).
// - vtable do Present obtida com device/swapchain DUMMY em janela oculta propria.
// - Qualquer falha de D3D/MinHook/ImGui => log e o jogo segue SEM overlay.
// - Nunca travar o jogo por causa do mod.
// ============================================================================

namespace nfsmod::overlay {

// Chamado no DLL_PROCESS_ATTACH (apos o encaminhamento da proxy estar pronto).
// Cria uma thread que monta o dummy D3D11 e instala o hook do Present.
void Start();

// Chamado no DLL_PROCESS_DETACH: desliga hooks e restaura o wndproc (minimo
// seguro; ImGui/D3D sao liberados pelo fim do processo).
void Shutdown();

// Estado atual da janela do overlay (leitura passiva; usado pelo alvo DIAG).
bool IsPanelVisible();

} // namespace nfsmod::overlay
