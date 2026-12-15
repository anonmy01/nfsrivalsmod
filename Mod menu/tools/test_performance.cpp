#include "../core/performance_types.h"
#include <cstdio>
#include <cmath>
#include <cstdlib>
using namespace nfsmod::performance;
void Check(bool value, const char* test) { if (!value) { std::printf("FAIL: %s\n", test); std::exit(1); } }
int main() {
    double value = -1;
    Check(CpuPercent(10, 10000010, 10000000, 6, value) && std::abs(value - 100.0 / 6) < 1e-6, "one busy core normalized by six");
    Check(CpuPercent(0, 60000000, 10000000, 6, value) && value == 100, "six busy cores");
    Check(CpuPercent(100, 100, 10, 6, value) && value == 0, "valid idle zero");
    Check(!CpuPercent(100, 99, 10, 6, value), "counter reset");
    Check(!CpuPercent(0, 10, 0, 6, value), "zero elapsed");
    Check(!CpuPercent(0, 10, 10, 0, value), "zero processors");
    Check(!CpuPercent(0, 700, 100, 6, value), "invalid percent over capacity");
    Check(SystemCpuPercent(10, 20, 30, 30, 70, 80, value) && value == 80, "kernel includes idle");
    Check(!SystemCpuPercent(10, 20, 30, 10, 20, 30, value), "system zero delta");
    Check(!SystemCpuPercent(10, 20, 30, 9, 70, 80, value), "system reset");
    Check(!SystemCpuPercent(0, 0, 0, 200, 100, 0, value), "idle greater than total");
    Metric m{"bytes", "bytes", "test", "provider failure", 1048576, true, 1000};
    Check(ValueText(m, 1000) == "1.0 MiB", "bytes use MiB");
    m.value = 0;
    Check(ValueText(m, 1000) == "0.0 MiB", "valid zero remains valid");
    m.valid = false;
    Check(ValueText(m, 1000) == "N/D (provider failure)", "failed zero never reported as usage");
    m.valid = true;
    Check(!IsFresh(m, 4501) && ValueText(m, 4501).find("obsoleta") != std::string::npos, "stale suppresses number");
    Check(IsFresh(m, 4500) && !IsFresh(m, 999), "stale boundary and clock reset");
    const auto engine = L"pid_42_luid_0x00000001_0x00000002_phys_0_eng_3_engtype_3D";
    Check(EngineMatches(engine, 42, 1, 2), "exact identity");
    Check(!EngineMatches(engine, 4, 1, 2), "reject PID prefix");
    Check(!EngineMatches(engine, 42, 2, 1), "reject swapped LUID");
    Check(!EngineMatches(engine, 42, 1, 2, 1), "reject wrong physical node");
    Check(!EngineMatches(L"pid_42_luid_0x1_0x2_phys_0_eng_3_engtype_Copy", 42, 1, 2), "reject non 3D");
    Check(!EngineMatches(L"pid_42_luid_0x1_0x2_phys_0_eng_3_engtype_3D_extra", 42, 1, 2), "reject suffix");
    std::puts("PASS: performance formulas, invalid/reset/zero/stale, byte units and exact PID/LUID/node/3D filter");
}
