// ============================================================================
// nfsmod - DIAG: monitor de SetCursorPos / ClipCursor (implementacao)
// - Cada interceptacao chama a funcao ORIGINAL sem alterar parametros/retorno.
// - Log com limite de spam: primeiras 50 chamadas de cada funcao; depois,
//   apenas 1 a cada 1000.
// - Log inclui: nome+argumentos, endereco de retorno em "modulo+offset" e o
//   estado do painel do overlay (ABERTO/FECHADO).
// ============================================================================
#include "diag.h"

#include <windows.h>
#include <MinHook.h>
#include <intrin.h>

#include "core/log.h"
#include "overlay.h"

namespace nfsmod::diag {
namespace {

using SetCursorPosFn = BOOL(WINAPI*)(int, int);
using ClipCursorFn   = BOOL(WINAPI*)(const RECT*);

volatile LONG64 g_scCount = 0;   // LONG64: tipo exigido pelo InterlockedIncrement64
volatile LONG64 g_ccCount = 0;
SetCursorPosFn g_origSetCursorPos = nullptr;
ClipCursorFn   g_origClipCursor   = nullptr;

// Converte o endereco de retorno em "modulo+offset" (GetModuleHandleEx + GetModuleFileName).
void RetAsModuloOffset(void* retAddr, char* out, size_t outLen) {
    HMODULE hmod = nullptr;
    char modName[64] = "?";
    unsigned long long off = 0;
    if (retAddr != nullptr &&
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(retAddr), &hmod) &&
        hmod != nullptr) {
        wchar_t path[MAX_PATH]{};
        if (GetModuleFileNameW(hmod, path, MAX_PATH)) {
            const wchar_t* base = path;
            for (const wchar_t* p = path; *p != L'\0'; ++p) {
                if (*p == L'\\' || *p == L'/') base = p + 1;
            }
            WideCharToMultiByte(CP_UTF8, 0, base, -1, modName, sizeof(modName), nullptr, nullptr);
        }
        off = reinterpret_cast<unsigned long long>(retAddr) -
              reinterpret_cast<unsigned long long>(hmod);
    }
    sprintf_s(out, outLen, "%s+0x%llX", modName, off);
}

BOOL WINAPI HookedSetCursorPos(int x, int y) {
    void* ret = _ReturnAddress();
    const unsigned long long n = static_cast<unsigned long long>(InterlockedIncrement64(&g_scCount));
    if (n <= 50 || (n % 1000) == 0) {
        char retTxt[96];
        RetAsModuloOffset(ret, retTxt, sizeof(retTxt));
        log::Info("[diag] SetCursorPos #%llu x=%d y=%d ret=%s painel=%s",
                  static_cast<unsigned long long>(n), x, y, retTxt,
                  (nfsmod::overlay::IsPanelVisible() ? "ABERTO" : "FECHADO"));
    }
    return g_origSetCursorPos(x, y);
}

BOOL WINAPI HookedClipCursor(const RECT* rect) {
    void* ret = _ReturnAddress();
    const unsigned long long n = static_cast<unsigned long long>(InterlockedIncrement64(&g_ccCount));
    if (n <= 50 || (n % 1000) == 0) {
        char retTxt[96];
        RetAsModuloOffset(ret, retTxt, sizeof(retTxt));
        if (rect != nullptr) {
            log::Info("[diag] ClipCursor #%llu rect=(L=%ld T=%ld R=%ld B=%ld) ret=%s painel=%s",
                      static_cast<unsigned long long>(n),
                      static_cast<long>(rect->left), static_cast<long>(rect->top),
                      static_cast<long>(rect->right), static_cast<long>(rect->bottom),
                      retTxt, (nfsmod::overlay::IsPanelVisible() ? "ABERTO" : "FECHADO"));
        } else {
            log::Info("[diag] ClipCursor #%llu rect=NULL ret=%s painel=%s",
                      static_cast<unsigned long long>(n), retTxt,
                      (nfsmod::overlay::IsPanelVisible() ? "ABERTO" : "FECHADO"));
        }
    }
    return g_origClipCursor(rect);
}

DWORD WINAPI DiagInitThread(LPVOID) {
    Sleep(2000); // deixa o overlay instalar o Present primeiro (MinHook ja inicializado)

    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32 == nullptr) {
        log::Error("[diag] user32.dll nao carregado no processo");
        return 0;
    }
    void* pSet  = reinterpret_cast<void*>(GetProcAddress(user32, "SetCursorPos"));
    void* pClip = reinterpret_cast<void*>(GetProcAddress(user32, "ClipCursor"));
    if (pSet == nullptr || pClip == nullptr) {
        log::Error("[diag] GetProcAddress falhou (SetCursorPos/ClipCursor)");
        return 0;
    }

    MH_STATUS st = MH_CreateHook(pSet, reinterpret_cast<void*>(&HookedSetCursorPos),
                                 reinterpret_cast<void**>(&g_origSetCursorPos));
    if (st == MH_ERROR_NOT_INITIALIZED) {
        MH_Initialize();
        st = MH_CreateHook(pSet, reinterpret_cast<void*>(&HookedSetCursorPos),
                           reinterpret_cast<void**>(&g_origSetCursorPos));
    }
    if (st != MH_OK) {
        log::Error("[diag] MH_CreateHook(SetCursorPos) falhou (status=%d)", static_cast<int>(st));
        return 0;
    }
    st = MH_CreateHook(pClip, reinterpret_cast<void*>(&HookedClipCursor),
                       reinterpret_cast<void**>(&g_origClipCursor));
    if (st != MH_OK) {
        log::Error("[diag] MH_CreateHook(ClipCursor) falhou (status=%d)", static_cast<int>(st));
        return 0;
    }
    if (MH_EnableHook(pSet) != MH_OK || MH_EnableHook(pClip) != MH_OK) {
        log::Error("[diag] MH_EnableHook falhou (SetCursorPos/ClipCursor)");
        return 0;
    }
    log::Info("[diag] hooks de SetCursorPos/ClipCursor instalados (monitor de recentralizacao)");
    return 0;
}

} // namespace

void Start() {
    HANDLE t = CreateThread(nullptr, 0, &DiagInitThread, nullptr, 0, nullptr);
    if (t == nullptr) {
        log::Error("[diag] CreateThread falhou - sem monitor de cursor");
        return;
    }
    CloseHandle(t);
}

} // namespace nfsmod::diag
