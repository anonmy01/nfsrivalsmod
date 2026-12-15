#include "performance_types.h"
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <limits>

namespace nfsmod::performance {
bool CpuPercent(std::uint64_t before, std::uint64_t after,
                std::uint64_t elapsed, unsigned processors, double& out) {
    if (!elapsed || !processors || after < before) return false;
    const double value = 100.0 * static_cast<double>(after - before) / elapsed / processors;
    if (!std::isfinite(value) || value < 0 || value > 100.0) return false;
    out = value;
    return true;
}
bool SystemCpuPercent(std::uint64_t i0, std::uint64_t k0, std::uint64_t u0,
                      std::uint64_t i1, std::uint64_t k1, std::uint64_t u1, double& out) {
    if (i1 < i0 || k1 < k0 || u1 < u0) return false;
    const auto kernel = k1 - k0, user = u1 - u0;
    if (kernel > std::numeric_limits<std::uint64_t>::max() - user) return false;
    const auto total = kernel + user, idle = i1 - i0;
    if (!total || idle > total) return false;
    out = 100.0 * static_cast<double>(total - idle) / total;
    return true;
}
bool EngineMatches(const wchar_t* name, unsigned pid, std::uint32_t high,
                   std::uint32_t low, unsigned node) {
    if (!name) return false;
    unsigned p = 0, h = 0, l = 0, n = 0, engine = 0;
    wchar_t type[4]{}, suffix = 0;
    const int count = swscanf_s(name, L"pid_%u_luid_0x%x_0x%x_phys_%u_eng_%u_engtype_%3ls%lc",
        &p, &h, &l, &n, &engine, type, 4u, &suffix, 1u);
    return count == 6 && wcscmp(type, L"3D") == 0 &&
        p == pid && h == high && l == low && n == node;
}
bool IsFresh(const Metric& m, std::uint64_t now) {
    return m.valid && now >= m.at && now - m.at <= 3500;
}
std::string ValueText(const Metric& m, std::uint64_t now) {
    if (!m.valid) return "N/D (" + m.reason + ")";
    if (!IsFresh(m, now)) return "N/D (amostra obsoleta)";
    char text[96];
    if (m.unit == "bytes") sprintf_s(text, "%.1f MiB", m.value / 1048576.0);
    else sprintf_s(text, "%.1f %s", m.value, m.unit.c_str());
    return text;
}
}
