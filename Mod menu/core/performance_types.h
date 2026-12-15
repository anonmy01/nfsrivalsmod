#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace nfsmod::performance {
struct Metric {
    std::string label, unit, source, reason;
    double value = 0;
    bool valid = false;
    std::uint64_t at = 0;
};
struct Snapshot {
    std::uint64_t at = 0;
    std::string adapter = "Aguardando device da swapchain real";
    std::vector<Metric> metrics;
    std::string hud;
};
bool CpuPercent(std::uint64_t before, std::uint64_t after,
                std::uint64_t elapsed100ns, unsigned processors, double& out);
bool SystemCpuPercent(std::uint64_t idle0, std::uint64_t kernel0, std::uint64_t user0,
                      std::uint64_t idle1, std::uint64_t kernel1, std::uint64_t user1, double& out);
bool EngineMatches(const wchar_t* instance, unsigned pid, std::uint32_t high,
                   std::uint32_t low, unsigned node = 0);
bool IsFresh(const Metric& metric, std::uint64_t now);
std::string ValueText(const Metric& metric, std::uint64_t now);
}
