#pragma once
#include "../core/performance_types.h"
#include <windows.h>
#include <dxgi.h>
namespace nfsmod::performance {
// Read-only subset of the documented NVML C ABI. No PCI structure ABI guesses.
class Nvml {
public:
    ~Nvml();
    void Sample(Snapshot& snapshot, const DXGI_ADAPTER_DESC* adapter);
private:
    using Device = void*;
    struct Utilization { unsigned gpu, memory; };
    using Init = int (__cdecl*)();
    using Count = int (__cdecl*)(unsigned*);
    using Handle = int (__cdecl*)(unsigned, Device*);
    using Name = int (__cdecl*)(Device, char*, unsigned);
    using Temperature = int (__cdecl*)(Device, unsigned, unsigned*);
    using Util = int (__cdecl*)(Device, Utilization*);
    HMODULE library_ = nullptr;
    Init shutdown_ = nullptr;
    Count count_ = nullptr;
    Handle handle_ = nullptr;
    Name name_ = nullptr;
    Temperature temperature_ = nullptr;
    Util utilization_ = nullptr;
    bool attempted_ = false, initialized_ = false;
    std::string failure_;
    void Open();
};
}
