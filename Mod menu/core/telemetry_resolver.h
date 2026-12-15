#pragma once
#include "telemetry_types.h"
#include <map>

namespace nfsmod::telemetry {

using ReadMemory = bool (*)(void* context, std::uint64_t address, void* output,
    size_t size, std::string& error);

bool AddOffset(std::uint64_t base, std::int64_t offset, std::uint64_t& output);

// One resolver per sample. Every shared dereference (including failures) and
// every shared final 4-byte read is cached only for this sample.
class Resolver {
public:
    Resolver(ReadMemory read, void* context) : read_(read), context_(context) {}
    Reading Resolve(std::uint64_t moduleBase, std::uint64_t imageSize, const Field& field);
    const ReadStats& Stats() const { return stats_; }

private:
    struct Cached {
        std::uint64_t bits = 0;
        bool valid = false;
        std::string error;
    };
    const Cached& Read(std::uint64_t address, bool pointer);
    ReadMemory read_;
    void* context_;
    std::map<std::uint64_t, Cached> pointers_;
    std::map<std::uint64_t, Cached> values_;
    ReadStats stats_;
};

} // namespace nfsmod::telemetry
