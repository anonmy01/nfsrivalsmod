#pragma once
#include <cstdint>
#include <string>

namespace nfsmod::telemetry {

bool ReadLocalMemory(void*, std::uint64_t address, void* output, size_t size, std::string& error);
bool CompareExchangeMoney(std::uint64_t address, std::int32_t expected,
    std::int32_t desired, std::int32_t& observed, std::string& error);

} // namespace nfsmod::telemetry
