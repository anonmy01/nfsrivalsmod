#include "telemetry_resolver.h"
#include <cmath>
#include <cstring>
#include <limits>

namespace nfsmod::telemetry {

bool AddOffset(std::uint64_t base, std::int64_t offset, std::uint64_t& output) {
    if (offset >= 0) {
        const auto magnitude = static_cast<std::uint64_t>(offset);
        if (base > UINT64_MAX - magnitude) return false;
        output = base + magnitude;
    } else {
        const auto magnitude = static_cast<std::uint64_t>(-(offset + 1)) + 1;
        if (base < magnitude) return false;
        output = base - magnitude;
    }
    return true;
}

const Resolver::Cached& Resolver::Read(std::uint64_t address, bool pointer) {
    auto& cache = pointer ? pointers_ : values_;
    const auto found = cache.find(address);
    if (found != cache.end()) {
        ++stats_.cacheHits;
        return found->second;
    }
    Cached item;
    if (pointer) ++stats_.pointerReads;
    else ++stats_.valueReads;
    item.valid = read_(context_, address, &item.bits, pointer ? 8 : 4, item.error);
    if (!item.valid && item.error.empty()) item.error = "Leitura indisponivel";
    return cache.emplace(address, std::move(item)).first->second;
}

Reading Resolver::Resolve(std::uint64_t moduleBase, std::uint64_t imageSize, const Field& field) {
    Reading reading;
    if (!field.enabled || !field.error.empty() || field.semantic == "not_confirmed") {
        reading.error = !field.error.empty() ? field.error : "Campo desabilitado: " + field.reason;
        return reading;
    }
    if (!field.chainDefined || !field.rootRva) {
        reading.error = "Cadeia nao definida";
        return reading;
    }
    if (!moduleBase || imageSize < 8 || *field.rootRva > imageSize - 8 ||
        moduleBase > UINT64_MAX - *field.rootRva) {
        reading.error = "Modulo/RVA invalido";
        return reading;
    }
    std::uint64_t current = moduleBase + *field.rootRva;
    reading.rootAddress = current;
    for (const auto offset : field.offsets) {
        Hop hop;
        hop.source = current;
        hop.offset = offset;
        const auto& pointer = Read(current, true);
        if (!pointer.valid || pointer.bits < 0x10000) {
            hop.error = pointer.valid ? "Ponteiro nulo/invalido" : pointer.error;
            if (pointer.valid) hop.pointer = pointer.bits;
            reading.error = hop.error + " em " + Hex(current);
            reading.hops.push_back(std::move(hop));
            return reading;
        }
        hop.pointer = pointer.bits;
        std::uint64_t next = 0;
        if (!AddOffset(pointer.bits, offset, next) || next < 0x10000) {
            hop.error = "Overflow/underflow/endereco invalido no offset assinado";
            reading.error = hop.error;
            reading.hops.push_back(std::move(hop));
            return reading;
        }
        hop.next = next;
        reading.hops.push_back(std::move(hop));
        current = next;
    }
    reading.address = current;
    const auto& value = Read(current, false);
    if (!value.valid) {
        reading.error = value.error + " em " + Hex(current);
        return reading;
    }
    const auto bits = static_cast<std::uint32_t>(value.bits);
    if (field.type == ValueType::Float32) {
        float numeric = 0;
        std::memcpy(&numeric, &bits, sizeof(numeric));
        if (!std::isfinite(numeric)) {
            reading.error = "Float32 NaN/Inf: valor recusado";
            return reading;
        }
    }
    reading.bits = bits;
    return reading;
}

} // namespace nfsmod::telemetry
