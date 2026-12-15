#pragma once
// ============================================================================
// nfsmod - DIAG: monitor de SetCursorPos/ClipCursor (somente log).
// Compila apenas no alvo dxgi_diag (build\DIAG). Nao altera parametros nem
// retorno das funcoes originais; registra quem recentraliza o cursor.
// ============================================================================
namespace nfsmod::diag {

// Instala os hooks de monitoramento (thread propria, iniciada pelo proxy).
void Start();

} // namespace nfsmod::diag
