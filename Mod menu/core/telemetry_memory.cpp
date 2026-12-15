#include "telemetry_memory.h"
#include <windows.h>
#include <cstring>

namespace nfsmod::telemetry {
namespace {

// Keep SEH in leaf functions without C++ objects requiring unwinding (/EHsc).
bool CopySeh(std::uint64_t address, void* output, size_t size) {
    __try {
        memcpy(output, reinterpret_cast<const void*>(address), size);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool CasSeh(std::uint64_t address, long expected, long desired, long* observed) {
    __try {
        *observed = InterlockedCompareExchange(reinterpret_cast<volatile long*>(address), desired, expected);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool Readable(DWORD protection) {
    if (protection & (PAGE_GUARD | PAGE_NOACCESS)) return false;
    switch (protection & 0xFF) {
    case PAGE_READONLY: case PAGE_READWRITE: case PAGE_WRITECOPY:
    case PAGE_EXECUTE_READ: case PAGE_EXECUTE_READWRITE: case PAGE_EXECUTE_WRITECOPY:
        return true;
    default: return false;
    }
}

} // namespace

bool ReadLocalMemory(void*, std::uint64_t address, void* output, size_t size, std::string& error) {
    if (!output || !size || address < 0x10000 || address > UINT64_MAX - size) {
        error = "Endereco/tamanho invalido";
        return false;
    }
    std::uint64_t position = address;
    const std::uint64_t end = address + size;
    while (position < end) {
        MEMORY_BASIC_INFORMATION info{};
        if (VirtualQuery(reinterpret_cast<const void*>(position), &info, sizeof(info)) != sizeof(info) ||
            info.State != MEM_COMMIT || !Readable(info.Protect)) {
            error = "VirtualQuery: regiao nao legivel/guardada";
            return false;
        }
        const auto base = reinterpret_cast<std::uint64_t>(info.BaseAddress);
        if (base > UINT64_MAX - info.RegionSize || base + info.RegionSize <= position) {
            error = "Limites invalidos de regiao";
            return false;
        }
        position = base + info.RegionSize;
    }
    if (!CopySeh(address, output, size)) {
        error = "SEH: memoria mudou durante leitura";
        return false;
    }
    return true;
}

bool CompareExchangeMoney(std::uint64_t address, std::int32_t expected,
    std::int32_t desired, std::int32_t& observed, std::string& error) {
    if (address < 0x10000 || address > UINT64_MAX - 4 || (address & 3) != 0) {
        error = "Escrita exige int32 alinhado";
        return false;
    }
    MEMORY_BASIC_INFORMATION info{};
    if (VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) != sizeof(info) ||
        info.State != MEM_COMMIT || info.Type != MEM_PRIVATE ||
        info.Protect != PAGE_READWRITE ||
        info.RegionSize < 4 || address < reinterpret_cast<std::uint64_t>(info.BaseAddress) ||
        address - reinterpret_cast<std::uint64_t>(info.BaseAddress) > info.RegionSize - 4) {
        error = "Escrita exige memoria privada PAGE_READWRITE (sem VirtualProtect)";
        return false;
    }
    long current = 0;
    if (!CasSeh(address, expected, desired, &current)) {
        error = "SEH: memoria mudou durante compare/exchange";
        return false;
    }
    observed = static_cast<std::int32_t>(current);
    if (observed != expected) {
        error = "Valor mudou desde a amostra; escrita recusada";
        return false;
    }
    return true;
}

} // namespace nfsmod::telemetry
