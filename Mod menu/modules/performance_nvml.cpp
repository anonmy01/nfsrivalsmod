#include "performance_nvml.h"
#include <algorithm>
#include <cctype>
#include <cstdio>

namespace nfsmod::performance {
namespace {
std::string Normalize(std::string value) {
    value.erase(std::remove_if(value.begin(), value.end(), [](unsigned char c) { return std::isspace(c) != 0; }), value.end());
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}
std::string Status(const char* call, int status) {
    char text[128]; sprintf_s(text, "%s: NVML status %d", call, status); return text;
}
}
void Nvml::Open() {
    attempted_ = true;
    wchar_t path[MAX_PATH]{};
    const UINT n = GetSystemDirectoryW(path, MAX_PATH);
    if (!n || n + 10 >= MAX_PATH) { failure_ = "GetSystemDirectoryW indisponivel"; return; }
    wcscat_s(path, L"\\nvml.dll");
    library_ = LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!library_) { failure_ = "NVML nao disponivel no caminho absoluto System32\\nvml.dll"; return; }
    const auto init = reinterpret_cast<Init>(GetProcAddress(library_, "nvmlInit_v2"));
    shutdown_ = reinterpret_cast<Init>(GetProcAddress(library_, "nvmlShutdown"));
    count_ = reinterpret_cast<Count>(GetProcAddress(library_, "nvmlDeviceGetCount_v2"));
    handle_ = reinterpret_cast<Handle>(GetProcAddress(library_, "nvmlDeviceGetHandleByIndex_v2"));
    name_ = reinterpret_cast<Name>(GetProcAddress(library_, "nvmlDeviceGetName"));
    temperature_ = reinterpret_cast<Temperature>(GetProcAddress(library_, "nvmlDeviceGetTemperature"));
    utilization_ = reinterpret_cast<Util>(GetProcAddress(library_, "nvmlDeviceGetUtilizationRates"));
    if (!init || !shutdown_ || !count_ || !handle_ || !name_ || !temperature_ || !utilization_) {
        failure_ = "NVML exports documentados incompletos"; return;
    }
    const int status = init(); initialized_ = status == 0;
    if (!initialized_) failure_ = Status("nvmlInit_v2", status);
}
Nvml::~Nvml() {
    if (initialized_) shutdown_();
    if (library_) FreeLibrary(library_);
}
void Nvml::Sample(Snapshot& s, const DXGI_ADAPTER_DESC* adapter) {
    if (!attempted_) Open();
    bool tempValid = false, utilValid = false;
    unsigned temp = 0; Utilization util{};
    std::string reason = failure_, utilReason;
    // This fallback is deliberately explicit: unique NVML name + DXGI NVIDIA
    // vendor, not an asserted PCI/LUID proof. Reject duplicate names or incomplete
    // enumeration. Never treat enumeration index 0 as the selected adapter.
    if (initialized_ && adapter && adapter->VendorId == 0x10DE) {
        char adapterName[512]{};
        WideCharToMultiByte(CP_UTF8, 0, adapter->Description, -1, adapterName, sizeof(adapterName), nullptr, nullptr);
        unsigned count = 0, matches = 0; Device selected = nullptr;
        int status = count_(&count);
        bool complete = status == 0 && count <= 64;
        if (complete) for (unsigned i = 0; i < count; ++i) {
            Device candidate = nullptr; char name[256]{};
            status = handle_(i, &candidate);
            if (!status) status = name_(candidate, name, sizeof(name));
            if (status) { complete = false; break; }
            name[sizeof(name) - 1] = 0;
            if (Normalize(name) == Normalize(adapterName)) { ++matches; selected = candidate; }
        }
        if (!complete) reason = Status("NVML enumeracao incompleta/limite", status);
        else if (matches != 1) reason = "identidade NVML ambigua/ausente: exige um nome unico igual ao DXGI NVIDIA";
        else {
            status = temperature_(selected, 0 /* NVML_TEMPERATURE_GPU */, &temp);
            tempValid = status == 0 && temp < 200;
            reason = status ? Status("nvmlDeviceGetTemperature", status) : "NVML temperatura fora de faixa";
            status = utilization_(selected, &util);
            utilValid = status == 0 && util.gpu <= 100;
            utilReason = status ? Status("nvmlDeviceGetUtilizationRates", status) : "NVML carga fora de faixa";
        }
    } else if (initialized_) reason = adapter ? "adapter DXGI nao NVIDIA" : "aguardando identidade do adapter real";
    const char* source = "System32 NVML; match DXGI vendor NVIDIA + nome unico (sem prova PCI/LUID)";
    s.metrics.push_back({"Temperatura GPU Core", "C", source, reason, static_cast<double>(temp), tempValid, GetTickCount64()});
    s.metrics.push_back({"GPU dispositivo inteiro (NVML)", "%", source,
        utilReason.empty() ? reason : utilReason, static_cast<double>(util.gpu), utilValid, GetTickCount64()});
}
}
