#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace nfsmod::telemetry {

inline constexpr char kKnownSha256[] =
    "cf186cd4d3cc0a6a2626cb2db3983689a63f7e0eac4fe014c58141f7f6796839";
inline constexpr std::uint64_t kKnownImageSize = 0x20BE000;
inline constexpr std::uint64_t kMoneyRootRva = 0x1D964E8;
inline constexpr std::int32_t kMoneyMin = 0;
inline constexpr std::int32_t kMoneyMax = 2000000000;

enum class ValueType { Int32, Float32 };

struct Field {
    std::string id;
    std::string label;
    std::string group;
    ValueType type = ValueType::Int32;
    std::optional<std::uint64_t> rootRva;
    std::vector<std::int64_t> offsets;
    bool chainDefined = false;
    bool enabled = false;
    bool writable = false;
    std::string semantic;
    std::string writeMode;
    std::string writeField;
    std::string reason;
    std::string provenance;
    std::string error;
};

struct Catalog {
    bool valid = false;
    std::wstring path;
    std::string process;
    std::string sha256;
    std::uint64_t imageSize = 0;
    unsigned intervalMs = 250;
    std::string provenance;
    std::vector<Field> fields;
    std::vector<std::string> diagnostics;
};

struct Identity {
    bool inspected = false;
    bool valid = false;
    std::string process;
    std::string sha256;
    std::uint64_t moduleBase = 0;
    std::uint64_t imageSize = 0;
    std::string error;
};

struct Hop {
    std::uint64_t source = 0;
    std::optional<std::uint64_t> pointer;
    std::int64_t offset = 0;
    std::optional<std::uint64_t> next;
    std::string error;
};

struct Reading {
    std::optional<std::uint64_t> rootAddress;
    std::optional<std::uint64_t> address;
    // Bits are present only after a successful read. A real zero stays present.
    std::optional<std::uint32_t> bits;
    std::vector<Hop> hops;
    std::string error;
};

struct ReadStats {
    unsigned pointerReads = 0;
    unsigned valueReads = 0;
    unsigned cacheHits = 0;
};

struct Snapshot {
    std::shared_ptr<const Catalog> catalog;
    Identity identity;
    std::vector<Reading> readings;
    std::uint64_t catalogRevision = 0;
    std::uint64_t sequence = 0;
    std::uint64_t sampledAtMs = 0;
    double sampleDurationMs = 0;
    ReadStats stats;
    bool workerRunning = false;
    std::string status = "Aguardando abertura do painel";
    std::uint64_t actionSequence = 0;
    std::string actionMessage;
    std::shared_ptr<const std::string> clipboardText;
};

struct WriteRequest {
    std::string id;
    std::uint64_t catalogRevision = 0;
    std::uint64_t snapshotSequence = 0;
    std::uint64_t sampledAtMs = 0;
    std::uint64_t expectedAddress = 0;
    std::int32_t expectedValue = 0;
    std::int32_t desiredValue = 0;
};

std::string Hex(std::uint64_t value);
std::string SignedHex(std::int64_t value);
std::string PathText(const Field& field);
std::string ValueText(const Field& field, const Reading& reading);
std::int32_t IntValue(const Reading& reading);
std::string Utf8(const std::wstring& text);

} // namespace nfsmod::telemetry
