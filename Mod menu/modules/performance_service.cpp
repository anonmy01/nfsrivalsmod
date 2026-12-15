#include "performance_service.h"
#include "performance_nvml.h"
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_4.h>
#include <psapi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <wbemidl.h>
#include <wrl/client.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <vector>

namespace nfsmod::performance {
namespace {
using Microsoft::WRL::ComPtr;
struct State {
    std::atomic<bool> stop{false}, demand{false}, attached{false};
    std::atomic<ULONGLONG> heartbeat{0};
    std::atomic<ID3D11Device*> device{nullptr};
    std::mutex mutex;
    std::shared_ptr<const Snapshot> snapshot;
};
// Module is pinned by overlay before StartWorker. State deliberately has process
// lifetime: never destroy mutexes or join a worker from DllMain.
std::atomic<State*> g_state{nullptr};
std::string Utf8(const wchar_t* s) {
    const int count = WideCharToMultiByte(CP_UTF8, 0, s, -1, nullptr, 0, nullptr, nullptr);
    if (count <= 1) return {};
    std::string result(count, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s, -1, result.data(), count, nullptr, nullptr);
    result.pop_back();
    return result;
}
std::string Error(const char* what, unsigned long code) {
    char text[160]; sprintf_s(text, "%s: 0x%08lX", what, code); return text;
}
std::uint64_t Ticks(FILETIME value) {
    return (static_cast<std::uint64_t>(value.dwHighDateTime) << 32) | value.dwLowDateTime;
}
void Add(Snapshot& s, const char* label, const char* unit, const char* source,
         bool valid, double value, std::string reason) {
    s.metrics.push_back({label, unit, source, std::move(reason), value, valid, s.at});
}
struct Pdh {
    PDH_HQUERY query = nullptr;
    PDH_HCOUNTER counter = nullptr;
    bool primed = false;
    ~Pdh() { if (query) PdhCloseQuery(query); }
    void Reset() {
        if (query) PdhCloseQuery(query);
        query = nullptr; counter = nullptr; primed = false;
    }
    void Sample(Snapshot& s, const DXGI_ADAPTER_DESC& desc, bool adapter) {
        const char* reason = "adapter real ainda indisponivel";
        double maximum = 0; bool valid = false;
        std::string detail = reason;
        if (adapter) {
            PDH_STATUS status = ERROR_SUCCESS;
            if (!query) {
                status = PdhOpenQueryW(nullptr, 0, &query);
                if (status == ERROR_SUCCESS) status = PdhAddEnglishCounterW(query,
                    L"\\GPU Engine(*)\\Utilization Percentage", 0, &counter);
                if (status != ERROR_SUCCESS) { Reset(); }
            }
            if (status == ERROR_SUCCESS) status = PdhCollectQueryData(query);
            if (status != ERROR_SUCCESS) {
                detail = Error("PDH GPU Engine", status); Reset();
            } else if (!primed) {
                primed = true; detail = "PDH aguardando segundo delta";
            } else {
                DWORD bytes = 0, count = 0;
                status = PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100,
                    &bytes, &count, nullptr);
                if (status == PDH_MORE_DATA && bytes <= 16 * 1024 * 1024) {
                    std::vector<unsigned char> buffer(bytes);
                    status = PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100,
                        &bytes, &count, reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buffer.data()));
                    if (status == ERROR_SUCCESS) {
                        detail = "sem instancia 3D valida para PID + LUID + phys_0";
                        const auto* items = reinterpret_cast<const PDH_FMT_COUNTERVALUE_ITEM_W*>(buffer.data());
                        bool invalid = false;
                        for (DWORD i = 0; i < count; ++i) {
                            if (!EngineMatches(items[i].szName, GetCurrentProcessId(),
                                static_cast<std::uint32_t>(desc.AdapterLuid.HighPart), desc.AdapterLuid.LowPart)) continue;
                            const auto& v = items[i].FmtValue;
                            if ((v.CStatus != PDH_CSTATUS_VALID_DATA && v.CStatus != PDH_CSTATUS_NEW_DATA) ||
                                !std::isfinite(v.doubleValue) || v.doubleValue < 0 || v.doubleValue > 100) {
                                invalid = true; continue;
                            }
                            maximum = (std::max)(maximum, v.doubleValue); valid = true;
                        }
                        if (invalid) { valid = false; detail = "contador 3D correspondente invalido/fora de 0..100"; }
                    }
                }
                if (status != ERROR_SUCCESS) detail = Error("PDH array", status);
            }
        }
        Add(s, "GPU jogo: maior engine 3D (no 0)", "%", "PDH GPU Engine; PID + LUID real + phys_0; max, sem soma",
            valid, maximum, detail);
    }
};

std::wstring Property(IWbemClassObject* object, const wchar_t* name) {
    VARIANT v; VariantInit(&v); std::wstring result;
    if (SUCCEEDED(object->Get(name, 0, &v, nullptr, nullptr)) && v.vt == VT_BSTR && v.bstrVal)
        result = v.bstrVal;
    VariantClear(&v); return result;
}
// Only actual sensor providers. Never query ACPI thermal zones as CPU temperature.
struct Sensors {
    ComPtr<IWbemLocator> locator;
    ComPtr<IWbemServices> service;
    std::string provider, failure = "bridge OHM/LHM nao disponivel";
    ULONGLONG retryAt = 0;
    bool com = false;
    Sensors() { com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)); }
    ~Sensors() { service.Reset(); locator.Reset(); if (com) CoUninitialize(); }
    void Sample(Snapshot& s) {
        bool valid = false; double temperature = 0;
        std::string reason = failure;
        if (com && !service && s.at >= retryAt) {
            retryAt = s.at + 30000;
            HRESULT hr = CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
                IID_PPV_ARGS(&locator));
            if (SUCCEEDED(hr)) {
                for (auto ns : {L"ROOT\\LibreHardwareMonitor", L"ROOT\\OpenHardwareMonitor"}) {
                    BSTR path = SysAllocString(ns);
                    hr = locator->ConnectServer(path, nullptr, nullptr, nullptr, 0, nullptr, nullptr, &service);
                    SysFreeString(path);
                    if (SUCCEEDED(hr)) {
                        hr = CoSetProxyBlanket(service.Get(), RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE,
                            nullptr, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);
                        if (SUCCEEDED(hr)) { provider = Utf8(ns); break; }
                        service.Reset();
                    }
                }
            }
            failure = Error("WMI OHM/LHM", hr); reason = failure;
        }
        if (!com) reason = "CoInitializeEx indisponivel no worker";
        if (service) {
            ComPtr<IEnumWbemClassObject> rows;
            BSTR language = SysAllocString(L"WQL");
            BSTR query = SysAllocString(L"SELECT Name, Parent, Value FROM Sensor WHERE SensorType='Temperature'");
            HRESULT hr = service->ExecQuery(language, query,
                WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, &rows);
            SysFreeString(language); SysFreeString(query);
            reason = "sensor CPU Package identificado nao exposto";
            if (SUCCEEDED(hr)) {
                const auto deadline = GetTickCount64() + 300;
                unsigned matches = 0;
                while (GetTickCount64() < deadline && !g_state.load()->stop.load()) {
                    ComPtr<IWbemClassObject> row; ULONG returned = 0;
                    hr = rows->Next(50, 1, &row, &returned);
                    if (hr == WBEM_S_FALSE) break;
                    if (hr == WBEM_S_TIMEDOUT) { reason = "WMI sensor timeout"; valid = false; break; }
                    if (FAILED(hr) || !returned) break;
                    const auto name = Property(row.Get(), L"Name"), parent = Property(row.Get(), L"Parent");
                    if (name != L"CPU Package" ||
                        (parent.find(L"/intelcpu/") != 0 && parent.find(L"/amdcpu/") != 0)) continue;
                    VARIANT v; VariantInit(&v); row->Get(L"Value", 0, &v, nullptr, nullptr);
                    VARIANT number; VariantInit(&number);
                    if ((v.vt == VT_R4 || v.vt == VT_R8) &&
                        SUCCEEDED(VariantChangeType(&number, &v, 0, VT_R8)) &&
                        std::isfinite(number.dblVal) && number.dblVal > -50 && number.dblVal < 200) {
                        temperature = number.dblVal; ++matches; valid = true;
                    }
                    VariantClear(&number); VariantClear(&v);
                }
                if (GetTickCount64() >= deadline) { valid = false; reason = "WMI sensor deadline"; }
                if (matches > 1) { valid = false; reason = "mais de um CPU Package; identidade ambigua"; }
            }
            if (FAILED(hr)) { valid = false; reason = Error("WMI sensores", hr); service.Reset(); }
        }
        Add(s, "Temperatura CPU Package", "C", provider.empty() ? "WMI OHM/LHM" : provider.c_str(), valid, temperature, reason);
    }
};

DWORD WorkerImpl(void* parameter) {
    auto& state = *static_cast<State*>(parameter);
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIAdapter3> adapter3;
    DXGI_ADAPTER_DESC desc{};
    std::string adapterError = "aguardando device da swapchain real";
    Pdh pdh; Sensors sensors; Nvml nvml;
    bool previous = false;
    std::uint64_t proc0 = 0, wall0 = 0, idle0 = 0, kernel0 = 0, user0 = 0;
    ULONGLONG next = 0;
    const unsigned processors = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    while (!state.stop.load()) {
        if (auto* raw = state.device.exchange(nullptr)) {
            ComPtr<ID3D11Device> device; device.Attach(raw);
            ComPtr<IDXGIDevice> dxgi;
            HRESULT hr = device.As(&dxgi);
            if (SUCCEEDED(hr)) hr = dxgi->GetAdapter(&adapter);
            if (SUCCEEDED(hr)) {
                hr = adapter->GetDesc(&desc);
                if (FAILED(hr)) adapter.Reset();
            }
            if (SUCCEEDED(hr)) hr = adapter.As(&adapter3);
            adapterError = FAILED(hr) ? Error("adapter/IDXGIAdapter3", hr) : "";
        }
        const auto now = GetTickCount64();
        if (!state.demand.load() || now - state.heartbeat.load() > 1500) {
            previous = false; pdh.Reset(); next = 0; Sleep(100); continue;
        }
        if (now < next) { Sleep(50); continue; }
        next = now +
#ifdef NFSMOD_ESP_LIVE
            2000;
#else
            1000;
#endif
        auto s = std::make_shared<Snapshot>(); s->at = now;
        if (adapter) {
            char luid[96]; sprintf_s(luid, " | LUID %08lX:%08lX | node 0", static_cast<unsigned long>(desc.AdapterLuid.HighPart), desc.AdapterLuid.LowPart);
            s->adapter = Utf8(desc.Description) + luid;
        } else s->adapter = adapterError;
        PROCESS_MEMORY_COUNTERS_EX memory{}; memory.cb = sizeof(memory);
        const bool memoryOk = GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory), sizeof(memory)) != FALSE;
        const auto memoryError = memoryOk ? "" : Error("GetProcessMemoryInfo", GetLastError());
        Add(*s, "RAM jogo working set", "bytes", "GetProcessMemoryInfo.WorkingSetSize (paginas residentes)", memoryOk, static_cast<double>(memory.WorkingSetSize), memoryError);
        Add(*s, "RAM jogo private commit", "bytes", "GetProcessMemoryInfo.PrivateUsage (commit privado)", memoryOk, static_cast<double>(memory.PrivateUsage), memoryError);
        MEMORYSTATUSEX global{}; global.dwLength = sizeof(global);
        const bool globalOk = GlobalMemoryStatusEx(&global) != FALSE;
        const auto globalError = globalOk ? "" : Error("GlobalMemoryStatusEx", GetLastError());
        Add(*s, "RAM sistema usada", "bytes", "GlobalMemoryStatusEx: total fisica - disponivel", globalOk, static_cast<double>(global.ullTotalPhys - global.ullAvailPhys), globalError);
        Add(*s, "RAM sistema total", "bytes", "GlobalMemoryStatusEx.ullTotalPhys", globalOk, static_cast<double>(global.ullTotalPhys), globalError);
        FILETIME creation{}, exit{}, pk{}, pu{}, idle{}, kernel{}, user{};
        const bool processOk = GetProcessTimes(GetCurrentProcess(), &creation, &exit, &pk, &pu) != FALSE;
        const bool systemOk = GetSystemTimes(&idle, &kernel, &user) != FALSE;
        // Monotonic elapsed time avoids wall clock adjustment. Units: 100 ns.
        const auto wall1 = now * 10000, proc1 = Ticks(pk) + Ticks(pu);
        double cpu = 0, systemCpu = 0;
        const bool cpuOk = previous && processOk && CpuPercent(proc0, proc1, wall1 - wall0, processors, cpu);
        const bool sysOk = previous && systemOk && SystemCpuPercent(idle0, kernel0, user0, Ticks(idle), Ticks(kernel), Ticks(user), systemCpu);
        Add(*s, "CPU jogo (normalizada CPUs logicas)", "%", "GetProcessTimes / tempo monotono / GetActiveProcessorCount", cpuOk, cpu, "delta inicial/reset/invalido ou GetProcessTimes indisponivel");
        Add(*s, "CPU sistema", "%", "GetSystemTimes: (kernel + user - idle) / (kernel + user)", sysOk, systemCpu, "delta inicial/reset/invalido ou GetSystemTimes indisponivel");
        previous = processOk && systemOk; proc0 = proc1; wall0 = wall1;
        idle0 = Ticks(idle); kernel0 = Ticks(kernel); user0 = Ticks(user);
        for (auto segment : {DXGI_MEMORY_SEGMENT_GROUP_LOCAL, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL}) {
            DXGI_QUERY_VIDEO_MEMORY_INFO info{};
            const HRESULT hr = adapter3 ? adapter3->QueryVideoMemoryInfo(0, segment, &info) : E_NOINTERFACE;
            const bool local = segment == DXGI_MEMORY_SEGMENT_GROUP_LOCAL;
            const std::string reason = adapter3 ? Error("QueryVideoMemoryInfo", hr) : adapterError;
            Add(*s, local ? "GPU memoria processo local" : "GPU memoria processo nao local", "bytes", "IDXGIAdapter3.CurrentUsage; node 0", SUCCEEDED(hr), static_cast<double>(info.CurrentUsage), reason);
            Add(*s, local ? "GPU orcamento processo local" : "GPU orcamento processo nao local", "bytes", "IDXGIAdapter3.Budget; node 0 (nao VRAM fisica total)", SUCCEEDED(hr), static_cast<double>(info.Budget), reason);
        }
        pdh.Sample(*s, desc, adapter != nullptr);
        sensors.Sample(*s);
        nvml.Sample(*s, adapter ? &desc : nullptr);
        for (const auto& metric : s->metrics) {
            if (metric.unit == "C" && !metric.valid) continue;
            s->hud += metric.label + ": " + ValueText(metric, GetTickCount64()) + "\n";
        }
        { std::lock_guard<std::mutex> lock(state.mutex); state.snapshot = std::move(s); }
    }
    if (auto* raw = state.device.exchange(nullptr)) raw->Release();
    return 0;
}
DWORD WINAPI Worker(void* parameter) {
    // Provider/allocation failures cannot propagate out of a thread and abort
    // the host. The last snapshot naturally expires in the UI.
    try { return WorkerImpl(parameter); }
    catch (...) {
        auto& state = *static_cast<State*>(parameter);
        state.stop.store(true);
        if (auto* raw = state.device.exchange(nullptr)) raw->Release();
        return 1;
    }
}
}
bool StartWorker() {
    if (g_state.load()) return false;
    auto* state = new State;
    g_state.store(state);
    HANDLE thread = CreateThread(nullptr, 0, Worker, state, 0, nullptr);
    if (!thread) { state->stop = true; return false; }
    CloseHandle(thread); return true;
}
void RequestStop() { if (auto* s = g_state.load()) s->stop.store(true); }
void AttachDevice(ID3D11Device* device) {
    auto* s = g_state.load();
    if (!s || s->stop || !device || s->attached.exchange(true)) return;
    device->AddRef(); s->device.store(device);
}
void Heartbeat(bool demanded) {
    if (auto* s = g_state.load()) {
        s->demand.store(demanded, std::memory_order_relaxed);
        s->heartbeat.store(GetTickCount64(), std::memory_order_relaxed);
    }
}
std::shared_ptr<const Snapshot> TrySnapshot() {
    auto* s = g_state.load(); if (!s) return {};
    std::unique_lock<std::mutex> lock(s->mutex, std::try_to_lock);
    return lock ? s->snapshot : nullptr;
}
}
