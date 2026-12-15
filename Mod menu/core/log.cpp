// ============================================================================
// nfsmod — logger simples e seguro (implementação)
// ============================================================================
#include "log.h"

#include <windows.h>
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <mutex>

namespace nfsmod::log {
namespace {

std::mutex g_mutex;
std::wstring g_path;
bool g_ok = false;

void WriteLine(const char* level, const char* text) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_ok) return;

    FILE* f = nullptr;
    if (_wfopen_s(&f, g_path.c_str(), L"a") != 0 || !f) return;

    SYSTEMTIME st{};
    GetLocalTime(&st);
    std::fprintf(f, "[%04u-%02u-%02u %02u:%02u:%02u.%03u] [%s] %s\n",
                 st.wYear, st.wMonth, st.wDay,
                 st.wHour, st.wMinute, st.wSecond, st.wMilliseconds,
                 level, text);
    std::fclose(f);
}

} // namespace

std::wstring Init() {
    std::lock_guard<std::mutex> lock(g_mutex);

    // 1) Tentativa: pasta da própria DLL.
    HMODULE self = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&Init), &self) && self) {
        wchar_t dllPath[MAX_PATH]{};
        if (GetModuleFileNameW(self, dllPath, MAX_PATH)) {
            std::wstring dir(dllPath);
            const size_t slash = dir.find_last_of(L"\\/");
            if (slash != std::wstring::npos) dir.resize(slash);

            std::wstring candidate = dir + L"\\nfsmod_log.txt";
            FILE* f = nullptr;
            if (_wfopen_s(&f, candidate.c_str(), L"a") == 0 && f) {
                std::fclose(f);
                g_path = candidate;
                g_ok = true;
                return g_path;
            }
        }
    }

    // 2) Fallback: %LOCALAPPDATA%\NFSRivalsMod\nfsmod_log.txt
    wchar_t* lad = nullptr;
    if (_wdupenv_s(&lad, nullptr, L"LOCALAPPDATA") == 0 && lad) {
        std::wstring dir(lad);
        std::free(lad);
        dir += L"\\NFSRivalsMod";
        CreateDirectoryW(dir.c_str(), nullptr);
        std::wstring candidate = dir + L"\\nfsmod_log.txt";
        FILE* f = nullptr;
        if (_wfopen_s(&f, candidate.c_str(), L"a") == 0 && f) {
            std::fclose(f);
            g_path = candidate;
            g_ok = true;
            return g_path;
        }
    }

    g_ok = false;
    g_path.clear();
    return g_path;
}

void Info(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, ap);
    va_end(ap);
    WriteLine("INFO", buf);
}

void Warn(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, ap);
    va_end(ap);
    WriteLine("WARN", buf);
}

void Error(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, ap);
    va_end(ap);
    WriteLine("ERRO", buf);
}

} // namespace nfsmod::log
