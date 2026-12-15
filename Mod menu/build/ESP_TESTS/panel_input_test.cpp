#include <windows.h>
#include <imgui.h>
#include <backends/imgui_impl_dx11.h>
#include <backends/imgui_impl_win32.h>
#include <cstdio>
#include <cstring>
#define NFSMOD_QUIET_INPUT
#define NFSMOD_FPS_HUD
#define NFSMOD_ESP_TEST
#define NFSMOD_ESP_LIVE
#define NFSMOD_LAN
#define NFSMOD_ROOM_TEST_PORT 39840
static HWND game=reinterpret_cast<HWND>(10);
static HWND foreground=game;
static bool keys[256]{};
static POINT cursor{15,15};
static int renders=0;
static int cursorCount=-1;
static ImVec2 closeCenter;
namespace ImGui {
bool TestButton(const char* label,ImVec2 size={}) {
    const bool result=Button(label,size);
    if (strcmp(label,"Fechar")==0) {
        const auto start=GetItemRectMin(),end=GetItemRectMax();
        closeCenter={(start.x+end.x)/2,(start.y+end.y)/2};
    }
    return result;
}
}
#define Button TestButton
#define GetForegroundWindow() foreground
#define GetAncestor(handle,flag) (handle)
#define GetAsyncKeyState(key) (keys[key]?0x8000:0)
#define GetCursorPos(point) ((*(point)=cursor),TRUE)
#define ScreenToClient(handle,point) ((point)->x-=10,(point)->y-=10,TRUE)
#define GetClipCursor(rect) (SetRect(rect,0,0,1920,1080))
#define ClipCursor(rect) TRUE
#define GetSystemMetrics(which) 0
#define ShowCursor(show) ((show)?++cursorCount:--cursorCount)
#define ImGui_ImplDX11_NewFrame() ((void)0)
#define ImGui_ImplWin32_NewFrame() ((void)0)
#define ImGui_ImplDX11_RenderDrawData(data) (++renders)
#include "../../overlay.cpp"
#include "../../ui/panels_esp_live.cpp"
namespace nfsmod::esp {
Diagnostics GetDiagnostics() { return {}; }
const char* PhaseText(WorkerPhase) { return ""; }
void Heartbeat(bool) {}
bool StartWorker() { return true; }
void RequestStop() {}
std::shared_ptr<const Snapshot> TrySnapshot() { return {}; }
}
void nfsmod::log::Info(const char*,...) {}
void nfsmod::log::Error(const char*,...) {}
static HRESULT __stdcall Present(IDXGISwapChain*,UINT,UINT) {return S_OK;}
int main(int argc,char**) {
    using namespace nfsmod::overlay;
    using namespace nfsmod::ui;
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.DisplaySize={1920,1080};
    unsigned char* pixels=nullptr;
    int width=0,height=0;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    g_origPresent=Present;
    g_gameHwnd=game;
    g_imguiReady=true;
    auto frame=[](int key=0) {
        keys[key]=true;
        HookedPresentImpl(nullptr,1,0);
        keys[key]=false;
    };
    frame(VK_INSERT); frame();
    if (!IsPanelVisible() || closeCenter.x<80) return 10;
    if (argc==1) {
        cursor={LONG(closeCenter.x)+10,LONG(closeCenter.y)+10};
        frame(); frame(); frame(VK_LBUTTON); frame(); frame();
        printf("Close at %.0f %.0f, panel %s, cursor released %d\n",closeCenter.x,closeCenter.y,IsPanelVisible()?"OPEN":"CLOSED",s_cursorReleased);
        if (IsPanelVisible() || s_cursorReleased || cursorCount!=-1) return 11;
        frame(VK_INSERT); frame(); frame();
        io.AddMouseButtonEvent(0,true);
        io.AddMouseButtonEvent(0,false);
        frame(); frame(); frame();
        if (IsPanelVisible() || s_cursorReleased || cursorCount!=-1) return 17;
        puts("PASS mouse");
        frame('M'); frame();
        if (!MapVisible() || !s_cursorReleased || !io.MouseDrawCursor) return 24;
        cursor={1166,550}; frame(); frame(VK_LBUTTON); frame(); frame();
        if (!club::marked || std::abs(club::destination[0]-50/.675f)>2) return 25;
        io.AddMouseWheelEvent(0,1); frame(); frame();
        if (club::mapView.zoom<=1 || club::mapView.follow) return 26;
        const auto anchor=club::mapView.center;
        frame(VK_LBUTTON); cursor.x+=90; frame(VK_LBUTTON); frame(); frame();
        if (club::mapView.center==anchor || std::abs(club::destination[0]-50/.675f)>2) return 27;
        frame('M'); frame();
        if (MapVisible() || s_cursorReleased || cursorCount!=-1) return 28;
        frame('M'); frame(); frame(VK_F1); frame();
        if (MapVisible() || s_cursorReleased || cursorCount!=-1) return 29;
        puts("PASS map click, wheel, drag, M, F1 and cursor release");
    } else {
        nfsmod::lan::Room peer;
        if (club::room.Open(false,22,0) || peer.Open(true,11)) return 20;
        club::room.Join(0x0100007f,11);
        renders=0;
        frame(VK_F1); frame(VK_F1); frame();
        printf("F1: draws=%d, menu=%d, cursor=%d\n",renders,IsPanelVisible(),s_cursorReleased);
        if (renders || IsPanelVisible() || s_cursorReleased || io.MouseDrawCursor) return 12;
        for(int step=0;step<6;++step) {
            Sleep(20);
            frame();
            peer.Pump(GetTickCount64());
        }
        if (!club::room.seen || peer.grid.Find(22)<1) return 22;
        club::room.Close(); peer.Close();
        frame(VK_F6); frame(); frame(VK_F7); frame();
        if (!listVisible || enabled) return 23;
        frame(VK_INSERT); frame(); frame(VK_F8); frame();
        if (renders || !g_showFps || IsPanelVisible()) return 13;
        foreground=nullptr; frame(VK_F1); frame();
        if (renders) return 14;
        foreground=game; frame(VK_F1); frame();
        if (!renders || IsPanelVisible()) return 15;
        frame(VK_INSERT); frame(VK_LBUTTON);
        foreground=nullptr; frame();
        if (s_cursorReleased || io.MouseDown[0] || IsPanelVisible()) return 16;
        puts("PASS F1, LAN while hidden, held keys, focus and restore");
    }
    ImGui::DestroyContext();
}
