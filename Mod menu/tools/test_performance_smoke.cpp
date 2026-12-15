#include "../modules/performance_service.h"
#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <cstdio>
#include <string>
using Microsoft::WRL::ComPtr;
int main() {
    // Creates only our own D3D11 device; never opens or attaches to the game.
    ComPtr<ID3D11Device> device;
    D3D_FEATURE_LEVEL level{};
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &device, &level, nullptr);
    if (FAILED(hr)) { std::printf("FAIL: own D3D11 device 0x%08lX\n", hr); return 1; }
    if (!nfsmod::performance::StartWorker()) return 2;
    nfsmod::performance::AttachDevice(device.Get());
    std::shared_ptr<const nfsmod::performance::Snapshot> last;
    const auto start = GetTickCount64();
    while (GetTickCount64() - start < 6500) {
        nfsmod::performance::Heartbeat(true);
        if (auto s = nfsmod::performance::TrySnapshot()) last = std::move(s);
        Sleep(100);
    }
    nfsmod::performance::RequestStop();
    if (!last) { std::puts("FAIL: no hardware snapshot"); return 3; }
    std::printf("Own PID=%lu adapter=%s tick=%llu\n", GetCurrentProcessId(), last->adapter.c_str(), last->at);
    bool memory = false, cpu = false, local = false, cpuTemp = false, gpuTemp = false;
    for (const auto& m : last->metrics) {
        std::printf("%s = %s | source=%s | unit=%s | tick=%llu\n", m.label.c_str(),
            nfsmod::performance::ValueText(m, GetTickCount64()).c_str(), m.source.c_str(), m.unit.c_str(), m.at);
        if (m.label == "RAM jogo working set") memory = m.valid && m.value > 0;
        if (m.label == "CPU jogo (normalizada CPUs logicas)") cpu = m.valid;
        if (m.label == "GPU memoria processo local") local = m.valid;
        if (m.label == "Temperatura CPU Package") cpuTemp = m.valid || !m.reason.empty();
        if (m.label == "Temperatura GPU Core") gpuTemp = m.valid || !m.reason.empty();
    }
    // Allow worker to release its provider resources outside loader lock.
    Sleep(500);
    if (!memory || !cpu || !local || !cpuTemp || !gpuTemp) { std::puts("FAIL: required metrics/diagnostics"); return 4; }
    std::puts("PASS: own-process sampler and provider diagnostics (no game runtime validation)");
}
