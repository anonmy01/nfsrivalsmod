// ============================================================================
// nfsmod - overlay ImGui (implementacao) - Fase 6 B1/B2
// ============================================================================
#include "overlay.h"

#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>

#include <MinHook.h>
#include <atomic>
#include <cfloat>
#include <intrin.h>

#include <imgui.h>
#include <backends/imgui_impl_dx11.h>
#include <backends/imgui_impl_win32.h>

#include "core/log.h"
#include "ui/hud_editor.h"
#ifdef NFSMOD_ESP_TEST
#ifdef NFSMOD_ESP_LIVE
#include "modules/esp_service.h"
#endif
#include "ui/panels_esp.h"
#endif
#ifdef NFSMOD_FPS_HUD
#include "core/present_meter.h"
#endif
#ifdef NFSMOD_TELEMETRY
#include "modules/telemetry_service.h"
#ifdef NFSMOD_HARDWARE_HUD
#include "modules/performance_service.h"
#include "ui/panels_performance.h"
#endif
#include "ui/panels_telemetry.h"
#endif

#ifdef NFSMOD_B2
#include <ui/panels_dinheiro.h>
#endif

// Declaracao copiada de backends\imgui_impl_win32.h (esta dentro de "#if 0" no
// header; o proprio ImGui pede para copiar esta linha para o .cpp do aplicativo).
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace nfsmod::overlay {
namespace {

using PresentFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);

// ---- estado (acessado dentro do Present; simples e por processo) ----------
volatile long g_hookActive   = 0;  // 1 depois de MH_EnableHook ok
bool          g_disabled     = false; // SEH ou falha grave: overlay desligado
bool          g_imguiReady   = false;
std::atomic<bool> g_show{false};
std::atomic<bool> g_mapInput{false};
bool CursorActive() { return g_show.load() || g_mapInput.load(); }
bool          g_prevInsert   = false;
bool          g_prevF1       = false;
bool          g_uiHidden     = false;
HWND          g_gameHwnd     = nullptr;
WNDPROC       g_origWndProc  = nullptr;
PresentFn     g_origPresent  = nullptr;
HANDLE        g_thread       = nullptr;
bool          g_threadStarted = false;

LRESULT CALLBACK GameWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// ---- janela dummy para obter a vtable do Present --------------------------
HWND CreateDummyWindow() {
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = DefWindowProcW;
    wc.hInstance     = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"NFSRivalsModDummyWnd";
    RegisterClassExW(&wc); // falha inofensiva se ja registrada
    return CreateWindowExW(0, wc.lpszClassName, L"nfsmod dummy",
                           WS_OVERLAPPED, 0, 0, 64, 64,
                           nullptr, nullptr, wc.hInstance, nullptr);
}

bool GetPresentAddress(void** outPresent) {
    *outPresent = nullptr;

    HWND hwnd = CreateDummyWindow();
    if (hwnd == nullptr) {
        log::Error("[overlay] falha ao criar janela dummy");
        return false;
    }

    DXGI_SWAP_CHAIN_DESC scd{};
    scd.BufferDesc.Width  = 100;
    scd.BufferDesc.Height = 100;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.SampleDesc.Count  = 1;
    scd.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.BufferCount       = 2;
    scd.OutputWindow      = hwnd;
    scd.Windowed          = TRUE;
    scd.SwapEffect        = DXGI_SWAP_EFFECT_DISCARD;

    IDXGISwapChain*      swap   = nullptr;
    ID3D11Device*        device = nullptr;
    ID3D11DeviceContext* ctx    = nullptr;
    D3D_FEATURE_LEVEL    flOut{};

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &scd, &swap, &device, &flOut, &ctx);
    if (FAILED(hr)) {
        // fallback: WARP (software). O indice do Present na vtable e o mesmo.
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
            nullptr, 0, D3D11_SDK_VERSION, &scd, &swap, &device, &flOut, &ctx);
    }
    if (FAILED(hr) || swap == nullptr) {
        log::Error("[overlay] falha ao criar device/swapchain dummy (hr=0x%08lX)",
                   static_cast<unsigned long>(hr));
        DestroyWindow(hwnd);
        return false;
    }

    void** vtbl = *reinterpret_cast<void***>(swap);
    *outPresent = vtbl[8]; // IDXGISwapChain::Present - posicao fixa da interface COM

    if (ctx)    ctx->Release();
    if (device) device->Release();
    if (swap)   swap->Release();
    DestroyWindow(hwnd);

    if (*outPresent == nullptr) {
        log::Error("[overlay] ponteiro do Present vazio na vtable");
        return false;
    }
    return true;
}

// ---- ImGui ----------------------------------------------------------------
void InitImGuiForSwapChain(IDXGISwapChain* swap) {
    DXGI_SWAP_CHAIN_DESC description{};
    if (FAILED(swap->GetDesc(&description))) return;
    const HWND hwnd=description.OutputWindow;
    DWORD owner=0;
    if (!hwnd || !GetWindowThreadProcessId(hwnd,&owner) || owner!=GetCurrentProcessId()) return;
    ID3D11Device* device = nullptr;
    if (FAILED(swap->GetDevice(IID_ID3D11Device, reinterpret_cast<void**>(&device))) ||
        device == nullptr) {
        log::Error("[overlay] swap chain do jogo nao forneceu o device D3D11");
        g_disabled = true;
        return;
    }

    ID3D11DeviceContext* ctx = nullptr;
#ifdef NFSMOD_HARDWARE_HUD
    performance::AttachDevice(device);
#endif
    device->GetImmediateContext(&ctx);

    ImGui::CreateContext();
    ui::hud::LoadFonts();
    ui::hud::store.Load();
    ImGui::GetIO().IniFilename = nullptr; // nao gravar imgui.ini na pasta do jogo
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    const bool okWin32 = ImGui_ImplWin32_Init(hwnd);
    const bool okDx11  = okWin32 && ImGui_ImplDX11_Init(device, ctx);
    if (!okWin32 || !okDx11) {
        log::Error("[overlay] falha ao inicializar backends ImGui (Win32/DX11)");
        g_disabled = true;
        ImGui::DestroyContext();
        if (ctx)    ctx->Release();
        if (device) device->Release();
        return;
    }

    if (hwnd != nullptr && g_origWndProc == nullptr) {
        g_gameHwnd    = hwnd;
        g_origWndProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC,
                              reinterpret_cast<LONG_PTR>(&GameWndProc)));
        if (g_origWndProc) log::Info("[overlay] janela DXGI (hwnd=0x%p)", (void*)hwnd);
        else log::Error("[overlay] falha no WndProc: %lu",GetLastError());
    }

    if (ctx)    ctx->Release();
    if (device) device->Release();

    g_imguiReady = true;
    log::Info("[overlay] ImGui inicializado");
}

// ---- janela do overlay ----------------------------------------------------
void DrawOverlayWindow() {
    using namespace ui::hud;
    Theme theme;
    if (editing) {Editor(); return;}
    const auto* view=ImGui::GetMainViewport();
#ifdef NFSMOD_LAN
    const bool docked=!floatingMenu;
#else
    const bool docked=false;
#endif
    if (docked) {
        const float margin=view->WorkSize.x*.018f;
        const float width=std::min(view->WorkSize.x-2*margin,
            std::clamp(view->WorkSize.x*.35f*menuZoom,510.f,std::max(510.f,view->WorkSize.y*.70f*menuZoom)));
        const float height=view->WorkSize.y*.70f*menuZoom;
        menuScale=std::clamp(std::min(width/803.f,height/895.f),.61f,1.65f);
        const float u=menuScale;
        ImGui::SetNextWindowPos({view->WorkPos.x+margin,view->WorkPos.y+(view->WorkSize.y-height)*.5f});
        ImGui::SetNextWindowSize({width,height});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
        ImGui::Begin("##RivalsDock",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoBackground|
            ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar();
        auto* draw=ImGui::GetWindowDrawList();
        const auto p=ImGui::GetWindowPos();
        draw->AddRectFilled(p,{p.x+width,p.y+height},IM_COL32(4,11,18,prefs.menuOpacity*235/100),24*u);
        draw->AddLine({p.x+39*u,p.y+111*u},{p.x+width-42*u,p.y+111*u},rule);
        for (int i=0;i<2;++i) {
            const float x=p.x+(49+19*i)*u,y=p.y+41*u;
            draw->AddQuadFilled({x,y+33*u},{x+19*u,y},{x+31*u,y},{x+12*u,y+33*u},Accent());
        }
        const int first=draw->VtxBuffer.Size;
        draw->AddText(wordmark?wordmark:ImGui::GetFont(),29*u,{p.x+110*u,p.y+36*u},IM_COL32_WHITE,"RIVALSMOD");
        for (int i=first;i<draw->VtxBuffer.Size;++i) {
            float& x=draw->VtxBuffer[i].pos.x;
            x+=(x-p.x-110*u)*.34f;
        }
        draw->AddText(regular?regular:ImGui::GetFont(),26*u,{p.x+110*u,p.y+67*u},IM_COL32(210,220,229,255),"16.30");
        ImGui::SetCursorPos({width-89*u,31*u});
        ImGui::PushStyleColor(ImGuiCol_Button,IM_COL32(0,0,0,0));
        ImGui::PushStyleColor(ImGuiCol_Text,IM_COL32(0,0,0,0));
        if (ImGui::Button("Fechar",{48*u,48*u})) g_show=false;
        ImGui::PopStyleColor(2);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Fechar  [Insert]");
        const ImVec2 c{p.x+width-65*u,p.y+55*u};
        for (float sign:{-1.f,1.f}) draw->AddLine({c.x-9*u,c.y+sign*9*u},{c.x+9*u,c.y-sign*9*u},IM_COL32(199,216,228,210),1.9f*u);
        if (store.failed || store.saved!=store.pending) {
            ImGui::SetCursorPos({width-252*u,44*u});
            ImGui::TextDisabled("%s",store.failed?"Erro ao salvar":"Salvando...");
        }
#ifdef NFSMOD_TELEMETRY
        ImGui::SetCursorPos({0,143*u});
#endif
    } else {
        menuScale=.78f;
        const ImVec2 limit(std::max(1.f,view->WorkSize.x-16),std::max(1.f,view->WorkSize.y-16));
        const ImVec2 size(std::min(limit.x,prefs.menuWidth),std::min(limit.y,prefs.menuHeight));
        const ImVec2 start(view->WorkPos.x+8,view->WorkPos.y+8);
        static ImVec2 previousSize{};
        const bool resize=previousSize.x!=limit.x || previousSize.y!=limit.y || resetMenu;
        previousSize=limit;
        resetMenu=false;
        const auto condition=resize?ImGuiCond_Always:ImGuiCond_Appearing;
        ImGui::SetNextWindowPos({start.x+(limit.x-size.x)*prefs.menuX,start.y+(limit.y-size.y)*prefs.menuY},condition);
        ImGui::SetNextWindowSize(size,condition);
        ImGui::SetNextWindowSizeConstraints({std::min(610.f,limit.x),std::min(390.f,limit.y)},limit);
        ImGui::Begin("NFS Rivals Mod",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
        const auto window=ImGui::GetWindowSize(),pos=ImGui::GetWindowPos();
        const float horizontal=std::max(0.f,limit.x-window.x),vertical=std::max(0.f,limit.y-window.y);
        const ImVec2 offset(std::clamp(pos.x-start.x,0.f,horizontal),std::clamp(pos.y-start.y,0.f,vertical));
        if (horizontal>0) prefs.menuX=offset.x/horizontal;
        if (vertical>0) prefs.menuY=offset.y/vertical;
        if (window.x<limit.x || prefs.menuWidth<limit.x) prefs.menuWidth=window.x;
        if (window.y<limit.y || prefs.menuHeight<limit.y) prefs.menuHeight=window.y;
        if (!ImGui::IsMouseDown(0) && (pos.x!=start.x+offset.x || pos.y!=start.y+offset.y))
            ImGui::SetWindowPos({start.x+offset.x,start.y+offset.y});
        Heading("RIVALSMOD",23);
        ImGui::SameLine(ImGui::GetWindowWidth()-114);
        if (ImGui::Button("Fechar",{94,30})) g_show=false;
        ImGui::Separator();
    }
#ifdef NFSMOD_TELEMETRY
    ui::DrawTelemetryPanel();
#elif defined(NFSMOD_B2)
    ui::DrawDinheiroPanel();
#endif
    if (closeMenu) { closeMenu=false; g_show=false; }
    ImGui::End();
}

// ---- cursor/mouse (liberar ao abrir o painel) ------------------------------
RECT s_savedClip{};
bool s_cursorReleased = false;
bool s_savedClipValid = false;
int s_cursorIncrements = 0;

bool GameFocused() {
    const HWND foregroundWindow=GetForegroundWindow();
    return foregroundWindow && (foregroundWindow==g_gameHwnd || foregroundWindow==GetAncestor(g_gameHwnd,GA_ROOT));
}

void ReleaseCursorForPanel() {
    s_savedClipValid=GetClipCursor(&s_savedClip)!=FALSE;
    ClipCursor(nullptr);
    do {
        ++s_cursorIncrements;
    } while (ShowCursor(TRUE)<0 && s_cursorIncrements<16);
    ImGui::GetIO().MouseDrawCursor = true;
    s_cursorReleased = true;
    log::Info("[overlay] cursor liberado (painel aberto)");
}

void RestoreCursorForPanel() {
    if (ImGui::GetCurrentContext() != nullptr) {
        auto& io=ImGui::GetIO();
        io.MouseDrawCursor=false;
        io.ClearEventsQueue();
        io.ClearInputMouse();
        io.ClearInputKeys();
    }
    if (s_savedClipValid && GameFocused()) ClipCursor(&s_savedClip);
    while (s_cursorIncrements>0) {
        ShowCursor(FALSE);
        --s_cursorIncrements;
    }
    s_cursorReleased = false;
    log::Info("[overlay] cursor restaurado (painel fechado)");
}

// ---- b1v3: bloqueio do recentralizar (SetCursorPos) + log de ShowCursor ----
using SetCursorPosFn = BOOL(WINAPI*)(int, int);
using ShowCursorFn   = int(WINAPI*)(BOOL);

std::atomic<unsigned long long> g_scpAberto{0};
std::atomic<unsigned long long> g_scpFechado{0};
std::atomic<unsigned long long> g_shcAberto{0};
std::atomic<unsigned long long> g_shcFechado{0};
SetCursorPosFn g_origSetCursorPos = nullptr;
ShowCursorFn   g_origShowCursor   = nullptr;
void* g_targetSetCursorPos = nullptr;
void* g_targetShowCursor   = nullptr;
HMODULE g_selfModule = nullptr;   // b1v4: modulo da propria dxgi.dll do mod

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

BOOL WINAPI HookedSetCursorPosB1V3(int X, int Y) {
#ifdef NFSMOD_QUIET_INPUT
    if (CursorActive() && g_imguiReady) return TRUE;
    return g_origSetCursorPos(X, Y);
#else
    void* ret = _ReturnAddress();
    if (CursorActive() && g_imguiReady) {
        const unsigned long long n = g_scpAberto.fetch_add(1) + 1;
        if (n <= 50 || (n % 1000) == 0) {
            char retTxt[96];
            RetAsModuloOffset(ret, retTxt, sizeof(retTxt));
            log::Info("[b1v3] SetCursorPos BLOQUEADO #%llu x=%d y=%d ret=%s painel=ABERTO",
                      n, X, Y, retTxt);
        }
        return TRUE;  // painel aberto: NAO chama a original (bloqueia o recentralizar)
    }
    const unsigned long long n = g_scpFechado.fetch_add(1) + 1;
    if (n <= 50) {   // FECHADO: somente as primeiras 50
        char retTxt[96];
        RetAsModuloOffset(ret, retTxt, sizeof(retTxt));
        log::Info("[b1v3] SetCursorPos repassado #%llu x=%d y=%d ret=%s painel=FECHADO",
                  n, X, Y, retTxt);
    }
    return g_origSetCursorPos(X, Y);
#endif
}

int WINAPI HookedShowCursorB1V3(BOOL bShow) {
#ifdef NFSMOD_QUIET_INPUT
    // O painel chama ShowCursor diretamente; chamadas externas com FALSE
    // continuam compensadas na mesma thread, como na b1v5a.
    if (!CursorActive() || !g_imguiReady || bShow != FALSE)
        return g_origShowCursor(bShow);
#endif
    void* ret = _ReturnAddress();
#ifndef NFSMOD_QUIET_INPUT
    const DWORD tid = GetCurrentThreadId();
#endif

    // b1v4 (Opcao B): modulo da propria dxgi.dll (resolvido 1x)
    if (g_selfModule == nullptr) {
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&HookedShowCursorB1V3), &g_selfModule);
    }
    HMODULE hmodRet = nullptr;
    const bool temModulo = ret != nullptr &&
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(ret), &hmodRet) &&
        hmodRet != nullptr;
    const bool vemDaDxgi = temModulo && hmodRet == g_selfModule;

    const bool aberto = CursorActive() && g_imguiReady;

    if (aberto) {
#ifndef NFSMOD_QUIET_INPUT
        const unsigned long long n = g_shcAberto.fetch_add(1) + 1;
#endif
        // b1v4 (Opcao B): ShowCursor(FALSE) do JOGO com painel aberto -> deixa a
        // original executar e COMPENSA com ShowCursor(TRUE) na MESMA thread:
        // contador liquido nao muda e o cursor permanece visivel.
        if (bShow == FALSE && !vemDaDxgi) {
            const int r1 = g_origShowCursor(FALSE);
            const int r2 = g_origShowCursor(TRUE);
#ifndef NFSMOD_QUIET_INPUT
            if (n <= 50 || (n % 1000) == 0) {
                char retTxt[96];
                RetAsModuloOffset(ret, retTxt, sizeof(retTxt));
                log::Info("[b1v4] ShowCursor(FALSE) do jogo COMPENSADO #%llu original=%d compensa=%d thread=%lu ret=%s painel=ABERTO",
                          n, r1, r2, static_cast<unsigned long>(tid), retTxt);
            }
#endif
            return r1;  // o jogo ve o retorno AUTENTICO da chamada dele
        }
#ifndef NFSMOD_QUIET_INPUT
        if (n <= 50 || (n % 1000) == 0) {
            char retTxt[96];
            RetAsModuloOffset(ret, retTxt, sizeof(retTxt));
            log::Info("[b1v3] ShowCursor #%llu show=%d ret=%s painel=%s",
                       n, static_cast<int>(bShow), retTxt, "ABERTO");
        }
#endif
        return g_origShowCursor(bShow);
    }

#ifndef NFSMOD_QUIET_INPUT
    const unsigned long long n = g_shcFechado.fetch_add(1) + 1;
    if (n <= 50 || (n % 1000) == 0) {
        char retTxt[96];
        RetAsModuloOffset(ret, retTxt, sizeof(retTxt));
        log::Info("[b1v3] ShowCursor #%llu show=%d ret=%s painel=%s",
                   n, static_cast<int>(bShow), retTxt, "FECHADO");
    }
#endif
    return g_origShowCursor(bShow);
}

// ---- Present hookado ------------------------------------------------------
#ifdef NFSMOD_FPS_HUD
IDXGISwapChain* g_fpsSwap = nullptr; // identidade; nao retém o backbuffer
nfsmod::PresentMeter g_fpsMeter
#ifdef NFSMOD_ESP_LIVE
    {1.0}
#endif
    ;
bool& g_showFps = ui::hud::prefs.performance;
bool g_prevF8 = false;

void UpdateFps(bool allowToggle) {
    static const double frequency = []() {
        LARGE_INTEGER value{};
        QueryPerformanceFrequency(&value);
        return static_cast<double>(value.QuadPart);
    }();
    LARGE_INTEGER now{};
    if (frequency > 0 && QueryPerformanceCounter(&now))
        g_fpsMeter.Sample(static_cast<double>(now.QuadPart) / frequency);
    const bool down = (GetAsyncKeyState(VK_F1+ui::hud::prefs.shortcuts[3]-1) & 0x8000) != 0;
    if (down && !g_prevF8 && allowToggle) {
        g_showFps = !g_showFps;
        log::Info("[fps] HUD %s", g_showFps ? "visivel" : "oculto");
    }
    g_prevF8 = down;
}

void DrawFps() {
    char text[96];
    if (g_fpsMeter.Ready())
        sprintf_s(text, "FPS (Present): %.1f | %.2f ms", g_fpsMeter.Fps(), g_fpsMeter.Milliseconds());
    else
        sprintf_s(text, "FPS (Present): medindo...");
    const auto box=ui::hud::Bounds(ui::hud::Fps);
    const auto pos=box.pos;
    const float fontSize=18*box.scale;
    ImDrawList* draw = ImGui::GetForegroundDrawList();
    draw->AddRectFilled(pos,{pos.x+box.size.x,pos.y+box.size.y},ui::hud::Background(),6);
    draw->AddText(ImGui::GetFont(),fontSize,{pos.x+9*box.scale,pos.y+9*box.scale},IM_COL32_WHITE,text);
#ifdef NFSMOD_HARDWARE_HUD
    ui::DrawPerformanceHud();
#endif
}
#endif

HRESULT __stdcall HookedPresentImpl(IDXGISwapChain* swap, UINT syncInterval, UINT flags) {
#ifdef NFSMOD_FPS_HUD
    if ((flags & DXGI_PRESENT_TEST) != 0 || (g_fpsSwap != nullptr && swap != g_fpsSwap))
        return g_origPresent(swap, syncInterval, flags);
#endif
    if (!g_imguiReady && !g_disabled) {
        InitImGuiForSwapChain(swap);
    }

    // b1v5a: estado do polling de mouse (thread unica do Present)
    static bool g_prevMouse[3] = { false, false, false }; // ESQ, DIR, MEIO
    static bool g_syncFeito = false;
    static std::atomic<unsigned long long> g_cliquesB1v5{0};

    if (g_imguiReady) {
        const bool focused=GameFocused();
        const bool f1Down=(GetAsyncKeyState(VK_F1+ui::hud::prefs.shortcuts[0]-1)&0x8000)!=0;
        const bool toggled=focused && f1Down && !g_prevF1;
        g_prevF1=f1Down;
        if (toggled) {
            g_uiHidden=!g_uiHidden;
            log::Info("[overlay] F1 interface %s",g_uiHidden?"oculta":"visivel");
        }
        const bool allowToggle=focused && !g_uiHidden && !toggled;
        const bool down=(GetAsyncKeyState(VK_INSERT)&0x8000)!=0;
        if (!allowToggle) g_show=false;
        else if (down && !g_prevInsert) {
            g_show=!g_show;
            log::Info("[overlay] Insert: janela %s",g_show?"ABERTA":"FECHADA");
        }
        g_prevInsert=down;
#ifdef NFSMOD_FPS_HUD
        if (g_fpsSwap == nullptr) g_fpsSwap = swap;
        UpdateFps(allowToggle);
#ifdef NFSMOD_LAN
        static auto previousFrame=std::chrono::steady_clock::now();
        static bool lastHidden=false,measuring=false;
        const auto frameTime=std::chrono::steady_clock::now();
        const auto elapsed=std::chrono::duration<double,std::milli>(frameTime-previousFrame).count();
        const bool measure=focused && !g_show.load();
        if (measure && measuring && lastHidden==g_uiHidden && elapsed>0 && elapsed<1000)
            ui::hud::metrics[g_uiHidden?ui::hud::Hidden:ui::hud::Visible].Add(elapsed);
        lastHidden=g_uiHidden; measuring=measure; previousFrame=frameTime;
#endif
#endif
#ifdef NFSMOD_ESP_TEST
        ui::UpdateEspToggle(focused,g_showFps || g_show.load(),!g_uiHidden,allowToggle);
#ifdef NFSMOD_LAN
        g_mapInput=focused && !g_uiHidden && ui::MapVisible();
#endif
#endif
#ifdef NFSMOD_TELEMETRY
        // Present only signals UI demand; catalog/file/memory reads run on the
        // telemetry worker, never synchronously on the render thread.
        telemetry::SetUiDemand(g_show.load());
#ifdef NFSMOD_HARDWARE_HUD
        performance::Heartbeat(!g_uiHidden && (g_show.load() || g_showFps));
#endif
#endif

        // Cursor: reconciliacao por frame (cobre Insert, botao Fechar e o X da janela)
        if (CursorActive()) {
            if (!s_cursorReleased) {
                ReleaseCursorForPanel();
            } else {
                RECT clip{};
                RECT client{};
                if (GetClipCursor(&clip) && GetClientRect(g_gameHwnd,&client) &&
                    (clip.right-clip.left<client.right || clip.bottom-clip.top<client.bottom))
                    ClipCursor(nullptr);
            }
        } else if (s_cursorReleased) {
            RestoreCursorForPanel();
            g_syncFeito = false;
        }

#ifndef NFSMOD_QUIET_INPUT
        // diag2: janela em foco / janela sob o cursor — 1x por segundo
        static long long ultimaJanelaMs = 0;
        const long long agoraMs = static_cast<long long>(GetTickCount64());
        if (agoraMs - ultimaJanelaMs >= 1000) {
            ultimaJanelaMs = agoraMs;
            HWND fg = GetForegroundWindow();
            POINT pt{};
            GetCursorPos(&pt);
            HWND sobPonto = WindowFromPoint(pt);
            char fgTxt[32], ptTxt[32], ghTxt[32];
            sprintf_s(fgTxt, sizeof(fgTxt), "0x%p", (void*)fg);
            sprintf_s(ptTxt, sizeof(ptTxt), "0x%p", (void*)sobPonto);
            sprintf_s(ghTxt, sizeof(ghTxt), "0x%p", (void*)g_gameHwnd);
            char linha[224];
            sprintf_s(linha, sizeof(linha), "[diag2] janela foreground=%s pontoCursor=%s g_gameHwnd=%s fgIgual=%s pontoIgual=%s painel=ABERTO",
                      fgTxt, ptTxt, ghTxt,
                      (fg == g_gameHwnd ? "SIM" : "NAO"),
                      (sobPonto == g_gameHwnd ? "SIM" : "NAO"));
            log::Info(linha);
        }

        // diag2: botao fisico (GetAsyncKeyState) — borda de descida/subida
        static bool prevLButtonDown = false;
        const bool lDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        if (lDown != prevLButtonDown) {
            char linha[128];
            sprintf_s(linha, sizeof(linha), "[diag2] VK_LBUTTON %s (fisico, GetAsyncKeyState) painel=ABERTO",
                      (lDown ? "descida" : "subida"));
            log::Info(linha);
        }
        prevLButtonDown = lDown;
#endif

        static bool menuWasOpen=false;
        if (!g_show) ui::hud::editing=false;
        ui::hud::store.Update(menuWasOpen && !g_show);
        menuWasOpen=g_show.load();
        if (g_uiHidden) {
#ifdef NFSMOD_LAN
            if (ui::LanActive()) ui::DrawEspHud(false);
#endif
            return g_origPresent(swap,syncInterval,flags);
        }
        if (g_show
#ifdef NFSMOD_ESP_TEST
            || ui::EspHudActive()
#endif
#ifdef NFSMOD_FPS_HUD
            || g_showFps
#endif
        ) {
            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();

            // b1v5a: posicao em coordenadas de cliente e BOTOES por polling.
            // O jogo consome Raw Input, entao nenhuma WM_LBUTTON* chega ao WndProc;
            // o clique precisa ser injetado no ImGui via AddMouseButtonEvent.
            POINT ptCliente{};
            if (CursorActive() && focused && GetCursorPos(&ptCliente) && ScreenToClient(g_gameHwnd,&ptCliente)) {
                ImGuiIO& io = ImGui::GetIO();
                io.AddMousePosEvent(static_cast<float>(ptCliente.x),static_cast<float>(ptCliente.y));
                const bool swap = GetSystemMetrics(SM_SWAPBUTTON) != 0;
                const int vkEsq = swap ? VK_RBUTTON : VK_LBUTTON;
                const int vkDir = swap ? VK_LBUTTON : VK_RBUTTON;
                const bool botaoDown[3] = { (GetAsyncKeyState(vkEsq) & 0x8000) != 0,
                                            (GetAsyncKeyState(vkDir) & 0x8000) != 0,
                                            (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0 };
                for (int button = 0; button < 3; ++button) {
                    if (g_syncFeito && botaoDown[button] != g_prevMouse[button]) {
                        io.AddMouseButtonEvent(button, botaoDown[button]);
#ifndef NFSMOD_QUIET_INPUT
                        if (button == 0) {
                            const unsigned long long nc = g_cliquesB1v5.fetch_add(1) + 1;
                            if (nc <= 50) {
                                char linha[160];
                                _snprintf_s(linha, sizeof(linha), _TRUNCATE,
                                    "[b1v5] clique ESQ %s pos=(%ld,%ld) painel=ABERTO",
                                    (botaoDown[button] ? "descida" : "subida"),
                                    static_cast<long>(ptCliente.x), static_cast<long>(ptCliente.y));
                                log::Info("%s", linha);
                            }
                        }
#endif
                    }
                    g_prevMouse[button]=botaoDown[button];
                }
                g_syncFeito=true;
            }
            ImGui::NewFrame();
            const bool menuOpen=g_show.load();
            if (menuOpen) DrawOverlayWindow();
#ifdef NFSMOD_FPS_HUD
            if (!menuOpen && !g_mapInput && g_showFps) DrawFps();
#endif
#ifdef NFSMOD_ESP_TEST
            ui::DrawEspHud(!menuOpen);
#endif
            ImGui::Render();
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        }
    }

    return g_origPresent(swap, syncInterval, flags);
}

// Thunk com SEH: se algo explodir dentro do overlay, desliga o overlay e
// chama o Present original - o jogo NUNCA deve travar por causa do mod.
HRESULT __stdcall HookedPresentThunk(IDXGISwapChain* swap, UINT syncInterval, UINT flags) {
    if (g_disabled || g_origPresent == nullptr) {
        return g_origPresent(swap, syncInterval, flags);
    }
    HRESULT hr = E_FAIL;
    __try {
        hr = HookedPresentImpl(swap, syncInterval, flags);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_disabled = true;
        log::Error("[overlay] excecao dentro do Present do overlay - overlay desligado (jogo segue normal)");
        hr = g_origPresent(swap, syncInterval, flags);
    }
    return hr;
}

// ---- diag2: contadores de mensagens do mouse (somente log) -----------------
std::atomic<unsigned long long>& Diag2MsgCounter(bool aberto, int idx) {
    static std::atomic<unsigned long long> contadores[2][3] = {};
    return contadores[aberto ? 1 : 0][idx];
}

LRESULT CALLBACK GameWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Quando o overlay esta oculto, NAO captura input (so repassa).
    const bool painelAberto = CursorActive() && g_imguiReady;
    LRESULT imguiRc = -1;   // -1 = handler nao chamado (painel fechado)
    if (painelAberto) {
        imguiRc = ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam);
    }

#ifndef NFSMOD_QUIET_INPUT
    // diag2: WM_LBUTTONDOWN/UP e WM_MOUSEMOVE (50 primeiras + 1 a cada 1000)
    if (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP || msg == WM_MOUSEMOVE) {
        int idx = 0;
        const char* nome = "WM_LBUTTONDOWN";
        if (msg == WM_LBUTTONUP) { idx = 1; nome = "WM_LBUTTONUP"; }
        else if (msg == WM_MOUSEMOVE) { idx = 2; nome = "WM_MOUSEMOVE"; }
        const unsigned long long n = Diag2MsgCounter(painelAberto, idx).fetch_add(1) + 1;
        if (n <= 50 || (n % 1000) == 0) {
            char hwndTxt[32];
            sprintf_s(hwndTxt, sizeof(hwndTxt), "0x%p", (void*)hWnd);
            char linha[192];
            sprintf_s(linha, sizeof(linha), "[diag2] %s #%llu hwnd=%s igualGame=%s imgui=%s painel=%s",
                      nome, n, hwndTxt,
                      (hWnd == g_gameHwnd ? "SIM" : "NAO"),
                      (painelAberto ? (imguiRc != 0 ? "1" : "0") : "-"),
                      (painelAberto ? "ABERTO" : "FECHADO"));
            log::Info(linha);
        }
    }
#endif

    if (painelAberto && imguiRc != 0) {
        return 1;
    }
    if (g_origWndProc != nullptr) {
        return CallWindowProcW(g_origWndProc, hWnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

// ---- thread de inicializacao (fora do loader lock) ------------------------
DWORD WINAPI OverlayInitThread(LPVOID) {
    void* present = nullptr;
    if (!GetPresentAddress(&present)) {
        log::Error("[overlay] hook do Present NAO instalado (sem vtable) - jogo segue sem overlay");
        return 0;
    }
    const MH_STATUS mhInit = MH_Initialize();
    if (mhInit != MH_OK && mhInit != MH_ERROR_ALREADY_INITIALIZED) {
        // No DIAG, o monitor de SetCursorPos/ClipCursor pode inicializar o
        // MinHook antes; isso nao muda o comportamento em B1/B2 (unico init).
        log::Error("[overlay] MH_Initialize falhou - jogo segue sem overlay");
        return 0;
    }
#ifdef NFSMOD_TELEMETRY
    HMODULE pinnedModule = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_PIN,
            reinterpret_cast<LPCWSTR>(&HookedPresentThunk), &pinnedModule)) {
        log::Error("[telemetry] nao foi possivel fixar DLL; hooks nao serao instalados");
        return 0;
    }
#endif
    if (MH_CreateHook(present, reinterpret_cast<void*>(&HookedPresentThunk),
                      reinterpret_cast<void**>(&g_origPresent)) != MH_OK) {
        log::Error("[overlay] MH_CreateHook(Present) falhou - jogo segue sem overlay");
        return 0;
    }
#ifdef NFSMOD_TELEMETRY
    // Initialize service/events before Present can signal demand. No disk or
    // target reads occur until a visible UI heartbeat arrives.
    if (!telemetry::StartWorker())
        log::Error("[telemetry] worker nao iniciou; overlay continua sem snapshot");
#ifdef NFSMOD_HARDWARE_HUD
    if (!performance::StartWorker())
        log::Error("[hardware] worker nao iniciou");
#endif
#ifdef NFSMOD_ESP_LIVE
    if (!esp::StartWorker())
        log::Error("[esp-live] worker nao iniciou");
#endif
#endif
    if (MH_EnableHook(present) != MH_OK) {
#ifdef NFSMOD_ESP_LIVE
        esp::RequestStop();
#endif
#ifdef NFSMOD_TELEMETRY
        telemetry::RequestStop();
#ifdef NFSMOD_HARDWARE_HUD
        performance::RequestStop();
#endif
#endif
        log::Error("[overlay] MH_EnableHook(Present) falhou - jogo segue sem overlay");
        return 0;
    }
    // b1v3: bloqueio do recentralizar + log de ShowCursor (depois do MH_Initialize)
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32 != nullptr) {
        void* pSet = reinterpret_cast<void*>(GetProcAddress(user32, "SetCursorPos"));
        void* pShc = reinterpret_cast<void*>(GetProcAddress(user32, "ShowCursor"));
        if (pSet != nullptr && pShc != nullptr) {
            const MH_STATUS stSet = MH_CreateHook(pSet, reinterpret_cast<void*>(&HookedSetCursorPosB1V3),
                                                  reinterpret_cast<void**>(&g_origSetCursorPos));
            const MH_STATUS stShc = MH_CreateHook(pShc, reinterpret_cast<void*>(&HookedShowCursorB1V3),
                                                  reinterpret_cast<void**>(&g_origShowCursor));
            if (stSet == MH_OK && stShc == MH_OK &&
                MH_EnableHook(pSet) == MH_OK && MH_EnableHook(pShc) == MH_OK) {
                g_targetSetCursorPos = pSet;
                g_targetShowCursor   = pShc;
                log::Info("[b1v3] hooks de SetCursorPos (bloqueio) e ShowCursor (log) instalados");
            } else {
                log::Error("[b1v3] falha ao instalar hooks de SetCursorPos/ShowCursor (overlay segue)");
            }
        } else {
            log::Error("[b1v3] SetCursorPos/ShowCursor nao encontrados em user32 (overlay segue)");
        }
    }
    InterlockedExchange(&g_hookActive, 1);
    log::Info("[overlay] hook do Present instalado (0x%p) - aguardando primeiro frame", present);
    return 0;
}

} // namespace

void Start() {
    if (g_threadStarted) {
        return;
    }
    g_threadStarted = true;
    g_thread = CreateThread(nullptr, 0, &OverlayInitThread, nullptr, 0, nullptr);
    if (g_thread == nullptr) {
        log::Error("[overlay] CreateThread falhou - jogo segue sem overlay");
    }
}

bool IsPanelVisible() {
    // Somente leitura do estado (usado pelo alvo DIAG para rotular o log).
    return g_show;
}

void Shutdown() {
#ifdef NFSMOD_ESP_LIVE
    esp::RequestStop();
#endif
#ifdef NFSMOD_TELEMETRY
    // Nonblocking request only. Never wait/join under loader lock; this variant
    // pins its module for the lifetime of its active hooks.
    telemetry::RequestStop();
#ifdef NFSMOD_HARDWARE_HUD
    performance::RequestStop();
#endif
#endif
    // b1v3: desativa e remove os hooks de input (se instalados)
    if (g_targetSetCursorPos != nullptr) {
        MH_DisableHook(g_targetSetCursorPos);
        MH_RemoveHook(g_targetSetCursorPos);
        g_targetSetCursorPos = nullptr;
        log::Info("[b1v3] hook de SetCursorPos desativado e removido");
    }
    if (g_targetShowCursor != nullptr) {
        MH_DisableHook(g_targetShowCursor);
        MH_RemoveHook(g_targetShowCursor);
        g_targetShowCursor = nullptr;
        log::Info("[b1v3] hook de ShowCursor desativado e removido");
    }
    // Cursor: se o painel estava aberto, restaura antes de qualquer outra coisa
    if (s_cursorReleased) {
        RestoreCursorForPanel();
    }
    if (InterlockedExchange(&g_hookActive, 0) == 1) {
        MH_DisableHook(MH_ALL_HOOKS);
        log::Info("[overlay] hook do Present desativado");
    }
    if (g_gameHwnd != nullptr && g_origWndProc != nullptr) {
        SetWindowLongPtrW(g_gameHwnd, GWLP_WNDPROC,
                          reinterpret_cast<LONG_PTR>(g_origWndProc));
        g_origWndProc = nullptr;
        log::Info("[overlay] wndproc original restaurado");
    }
    // ImGui/D3D: liberados pelo fim do processo. Destruir aqui, dentro do
    // loader lock, seria mais arriscado do que util.
}

} // namespace nfsmod::overlay
