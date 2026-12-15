#include "../modules/esp_service.cpp"
#include <cstdlib>
#include <iostream>
namespace nfsmod::telemetry {
IdentityCache::~IdentityCache() {}
Identity IdentityCache::Check(const Catalog&) { return {}; }
}
namespace nfsmod::log {
void Info(const char*,...) {}
void Error(const char*,...) {}
}
int main() {
    using namespace nfsmod::esp;
    auto* memory=static_cast<unsigned char*>(VirtualAlloc(nullptr,8192,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if (!memory) return 1;
    memory[0]=42; memory[4096]=73;
    unsigned char value=0;
    const auto address=reinterpret_cast<Address>(memory);
    if (!ReadBlock(address,&value,1) || value!=42) return 2;
    if (!ReadBlock(address+4096,&value,1) || value!=73) return 3;
    DWORD old=0;
    if (!VirtualProtect(memory,8192,PAGE_NOACCESS,&old)) return 4;
    // Cache hit must still survive a protection change without crashing.
    if (ReadBlock(address,&value,1)) return 5;
    if (!readRegions.empty()) return 6;
    if (ReadBlock(address,&value,1)) return 7;
    VirtualFree(memory,0,MEM_RELEASE);
    if (ReadBlock(address,&value,1) || ReadBlock(0,&value,1)) return 8;
    std::cout<<"read cache: cached reads, protection change, invalidation and freed pages passed\n";
}
