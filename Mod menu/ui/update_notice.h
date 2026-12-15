#pragma once
#include <windows.h>
#include <winhttp.h>
#include <atomic>
#include <cstdio>
#include <string_view>

namespace nfsmod::ui::updates {
inline std::atomic<int> result{0};
inline int Version(std::string_view text) {
    constexpr std::string_view prefix="; RivalsMod ";
    if (text.substr(0,prefix.size())!=prefix) return -1;
    text.remove_prefix(prefix.size());
    const auto end=text.find_first_of("\r\n");
    if (end==text.npos) return -1;
    int major=0,minor=0;
    const auto dot=text.find('.');
    if (!dot || dot>3 || dot+1>=end || end>dot+4) return -1;
    for (size_t index=0;index<end;++index) {
        if (index==dot) continue;
        if (text[index]<'0' || text[index]>'9') return -1;
        auto& number=index<dot?major:minor;
        number=number*10+text[index]-'0';
    }
    return major?major*1000+minor:-1;
}
inline int Installed() {
#ifdef NFSMOD_VERSAO_STR
    unsigned major=0,minor=0;
    if (sscanf_s(NFSMOD_VERSAO_STR,"b2v%u.%u",&major,&minor)==2) return int(major*1000+minor);
#endif
    return 14060;
}
struct Internet {
    HINTERNET handle;
    ~Internet() { if (handle) WinHttpCloseHandle(handle); }
};
inline int Fetch() {
    Internet session{WinHttpOpen(L"RivalsMod",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,nullptr,nullptr,0)};
    if (!session.handle || !WinHttpSetTimeouts(session.handle,3000,3000,4000,4000)) return -1;
    Internet server{WinHttpConnect(session.handle,L"raw.githubusercontent.com",INTERNET_DEFAULT_HTTPS_PORT,0)};
    if (!server.handle) return -1;
    Internet request{WinHttpOpenRequest(server.handle,L"GET",L"/anonmy01/nfsrivalsmod/main/Mod%20menu/offsets/telemetry_catalog.ini",
        nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH)};
    DWORD code=0,size=sizeof(code);
    if (!request.handle || !WinHttpSendRequest(request.handle,nullptr,0,nullptr,0,0,0) ||
        !WinHttpReceiveResponse(request.handle,nullptr) || !WinHttpQueryHeaders(request.handle,
        WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&size,nullptr) || code!=200) return -1;
    char data[128];
    DWORD used=0,bytes=0;
    while (used<sizeof(data) && WinHttpReadData(request.handle,data+used,DWORD(sizeof(data))-used,&bytes) && bytes) {
        used+=bytes;
        const std::string_view text(data,used);
        if (text.find('\n')!=text.npos) return Version(text);
    }
    return -1;
}
inline DWORD WINAPI Check(void* module) {
    result.store(Fetch());
    FreeLibraryAndExitThread(static_cast<HMODULE>(module),0);
}
inline void Start() {
    if (result.exchange(-2)==-2) return;
    HMODULE module=nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,reinterpret_cast<LPCWSTR>(&result),&module)) {
        const auto thread=CreateThread(nullptr,0,Check,module,0,nullptr);
        if (thread) { CloseHandle(thread); return; }
        FreeLibrary(module);
    }
    result.store(-1);
}
inline void Panel() {
    hud::Heading("Atualizações",22);
    const int current=Installed();
    ImGui::Text("Versão instalada   %d.%d",current/1000,current%1000);
    ImGui::Checkbox("Consultar ao abrir o menu uma vez por sessão",&hud::prefs.updates);
    ImGui::TextWrapped("A consulta lê a versão do catálogo público de anonmy01/nfsrivalsmod no GitHub. A instalação é manual.");
    const int version=result.load();
    if (version==-2) ImGui::TextDisabled("Consultando o GitHub...");
    else {
        if (ImGui::Button("Verificar agora")) Start();
        if (version==-1) ImGui::TextWrapped("Consulta indisponível. Tente novamente mais tarde.");
        else if (version>current) ImGui::TextColored(hud::prefs.accent,"Nova versão disponível   %d.%d",version/1000,version%1000);
        else if (version>0) ImGui::TextUnformatted("Nenhuma versão mais recente encontrada.");
    }
    if (ImGui::Button("Copiar link do mod")) ImGui::SetClipboardText("https://github.com/anonmy01/nfsrivalsmod");
}
}
