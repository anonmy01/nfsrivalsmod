#include "../modules/esp_service.h"
#include "../core/telemetry_identity.h"
#include <windows.h>
#include <iostream>
#include <cstdarg>
#include <cstdlib>

// Deliberately reject identity: transport must publish that error, without game reads.
namespace nfsmod::telemetry {
IdentityCache::~IdentityCache() {}
Identity IdentityCache::Check(const Catalog&) {
    Identity result; result.error="synthetic identity rejection"; return result;
}
bool ReadLocalMemory(void*,std::uint64_t,void*,size_t,std::string&) { std::abort(); }
}
namespace nfsmod::log {
void Info(const char*,...) {}
void Error(const char*,...) {}
}
int main() {
    using namespace nfsmod::esp;
    if (!StartWorker()) return 1;
    std::shared_ptr<const Snapshot> snapshot;
    const auto start=GetTickCount64();
    while (GetTickCount64()-start<2000) {
        Heartbeat(true);
        snapshot=TrySnapshot();
        if (snapshot) break;
        Sleep(10);
    }
    if (!snapshot || snapshot->cameraValid || snapshot->cameraStatus.find("synthetic identity rejection")==std::string::npos) return 2;
    if (snapshot->readMilliseconds<0 || GetTickCount64()-snapshot->at>=250) return 6;
    Heartbeat(false);
    Sleep(80);
    if (!TrySnapshot() || GetDiagnostics().phase!=WorkerPhase::Idle) return 3;
    Heartbeat(true);
    Sleep(120);
    if (GetDiagnostics().published<2) return 4;
    RequestStop();
    Sleep(80);
    if (GetDiagnostics().phase!=WorkerPhase::Stopped) return 5;
    std::cout<<"worker: publish rejection, pause, retain diagnostics, resume, stop passed\n";
}
