// ============================================================================
// nfsmod — PROXY dxgi.dll (FASE 5: somente log + encaminhamento puro)
//
// - Ao carregar (DLL_PROCESS_ATTACH): registra no log "DLL carregada" com o
//   caminho do processo (executável) e o PID.
// - Carrega a dxgi REAL por CAMINHO ABSOLUTO (C:\Windows\System32\dxgi.dll) e
//   preenche a tabela g_nfsmod_procs, referenciada pelos stubs .asm gerados a
//   partir de docs\dxgi_exports.txt (dumpbin da dxgi real — nada chutado).
//   Não se usa encaminhamento estático "Nome=dxgi.Nome" porque o loader
//   resolveria "dxgi" pela ordem de busca e acharia ESTA própria DLL na pasta
//   do aplicativo (recursão), a menos que dxgi fosse KnownDLL (não validado).
// - NÃO cria hooks de DirectX, NÃO inicializa ImGui, NÃO lê nem escreve
//   memória do jogo, NÃO executa comandos do sistema (system/ShellExecute/
//   CreateProcess).
// - Se a dxgi real não carregar ou faltar qualquer exportação: registra o
//   erro no log e FALHA o carregamento (return FALSE) — sem estado pela metade.
// ============================================================================
#include <windows.h>

#include "core/log.h"
#include "overlay.h"
#include "proxy_names.h"   // build/gen (gerado; GEN_DIR ja esta nos includes)
#ifdef NFSMOD_DIAG
#include "diag.h"
#endif

// Tabela de alvos — referenciada pelos stubs em build/gen/proxy_stubs.asm.
extern "C" void* g_nfsmod_procs[nfsmod::proxy::kProxyNameCount] = {};

namespace {

HMODULE g_real_dxgi = nullptr;

void LogProcessInfo() {
    wchar_t exe[MAX_PATH]{};
    const DWORD n = GetModuleFileNameW(nullptr, exe, MAX_PATH);

    char exeUtf8[MAX_PATH * 2]{};
    if (n > 0) {
        WideCharToMultiByte(CP_UTF8, 0, exe, -1, exeUtf8, sizeof(exeUtf8), nullptr, nullptr);
    }

    nfsmod::log::Info("DLL carregada - processo: %s (pid %lu)",
              (n > 0 ? exeUtf8 : "<desconhecido>"),
              static_cast<unsigned long>(GetCurrentProcessId()));
}

} // namespace

extern "C" BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    (void)reserved;

    switch (reason) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(instance);
        nfsmod::log::Init();
        LogProcessInfo();

        g_real_dxgi = LoadLibraryW(L"C:\\Windows\\System32\\dxgi.dll");
        if (g_real_dxgi == nullptr) {
            nfsmod::log::Error("Falha ao carregar C:\\Windows\\System32\\dxgi.dll (GetLastError=%lu) - carregamento da proxy abortado",
                       static_cast<unsigned long>(GetLastError()));
            return FALSE;
        }

        for (size_t i = 0; i < nfsmod::proxy::kProxyNameCount; ++i) {
            const FARPROC proc = GetProcAddress(g_real_dxgi, nfsmod::proxy::kProxyNames[i]);
            if (proc == nullptr) {
                nfsmod::log::Error("Exportacao ausente na dxgi real: %s - carregamento da proxy abortado",
                           nfsmod::proxy::kProxyNames[i]);
                return FALSE;
            }
            g_nfsmod_procs[i] = reinterpret_cast<void*>(proc);
        }

        nfsmod::log::Info("Proxy dxgi ativa: %zu exportacoes encaminhadas para C:\\Windows\\System32\\dxgi.dll",
                  nfsmod::proxy::kProxyNameCount);

        // Fase 6: overlay ImGui (B1/B2). Falhas internas viram log e o jogo
        // segue normal, sem overlay.
        nfsmod::overlay::Start();
#ifdef NFSMOD_DIAG
        nfsmod::diag::Start();
#endif
        break;

    case DLL_PROCESS_DETACH:
        nfsmod::overlay::Shutdown();
        if (g_real_dxgi != nullptr) {
            nfsmod::log::Info("DLL descarregada");
            FreeLibrary(g_real_dxgi);
            g_real_dxgi = nullptr;
        }
        break;

    default:
        break;
    }
    return TRUE;
}
