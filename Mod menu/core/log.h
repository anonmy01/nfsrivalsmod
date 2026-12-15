#pragma once
// ============================================================================
// nfsmod — logger simples e seguro do overlay
// - Nunca lança exceção; nunca trava o jogo.
// - Tenta gravar ao lado da DLL; se a pasta não for gravável (ex.: Program
//   Files), cai para %LOCALAPPDATA%\NFSRivalsMod\nfsmod_log.txt
// ============================================================================
#include <string>

namespace nfsmod::log {

// Inicializa o log e retorna o caminho efetivo (string vazia = sem arquivo).
std::wstring Init();

void Info(const char* fmt, ...);
void Warn(const char* fmt, ...);
void Error(const char* fmt, ...);

} // namespace nfsmod::log
