#include "../core/telemetry_catalog.h"
#include "../core/telemetry_resolver.h"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <unordered_map>

using namespace nfsmod::telemetry;

namespace {
struct Memory {
    std::unordered_map<std::uint64_t, std::uint64_t> pointers;
    std::unordered_map<std::uint64_t, std::uint32_t> values;
};

bool Read(void* opaque, std::uint64_t address, void* output, size_t size, std::string& error) {
    auto& memory = *static_cast<Memory*>(opaque);
    if (size == sizeof(std::uint64_t)) {
        const auto it = memory.pointers.find(address);
        if (it == memory.pointers.end()) { error = "fake pointer absent"; return false; }
        std::memcpy(output, &it->second, sizeof(it->second));
        return true;
    }
    if (size == sizeof(std::uint32_t)) {
        const auto it = memory.values.find(address);
        if (it == memory.values.end()) { error = "fake value absent"; return false; }
        std::memcpy(output, &it->second, sizeof(it->second));
        return true;
    }
    error = "unexpected fake read size";
    return false;
}

Field MoneyField(const char* id, std::vector<std::int64_t> offsets,
                 const char* mode, const char* destination) {
    Field field;
    field.id = id;
    field.label = id;
    field.group = "dinheiro";
    field.type = ValueType::Int32;
    field.rootRva = 0x1000;
    field.offsets = std::move(offsets);
    field.chainDefined = true;
    field.enabled = true;
    field.writable = true;
    field.semantic = "observed_money";
    field.writeMode = mode;
    field.writeField = destination;
    return field;
}

void SetInt(Memory& m, std::uint64_t address, std::int32_t value) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    m.values[address] = bits;
}
}

int main() {
    constexpr std::uint64_t base = 0x140000000ull;
    constexpr std::uint64_t root = base + 0x1000;
    Memory memory;
    memory.pointers[root] = 0x20000;
    memory.pointers[0x20070] = 0x30000;
    memory.pointers[0x30090] = 0x40000;
    memory.pointers[0x40000] = 0x50000;
    SetInt(memory, 0x40718, 0);       // C+0x718: valid zero, not unavailable.
    SetInt(memory, 0x40720, 12500);   // C+0x720.
    SetInt(memory, 0x406D8, 88);      // C+0x6D8: candidate only.
    SetInt(memory, 0x506D8, 125);     // P+0x6D8.
    SetInt(memory, 0x50720, 125);     // P+0x720.
    SetInt(memory, 0x50718, 12500);   // P+0x718: separate address, coincident value.

    Field fixed = MoneyField("money_fixed", {0x70, 0x90, 0x718}, "C++", "Saldo garagem");
    Field variable = MoneyField("money_variable", {0x70, 0x90, 0x720}, "C++", "Copia HUD");
    Field race = MoneyField("money_race", {0x70, 0x90, 0, 0x6D8}, "Python", "Corrida");
    Field raceCopy = MoneyField("money_race_copy", {0x70, 0x90, 0, 0x720}, "Python", "Copia HUD");
    Field aux = MoneyField("money_aux_cpp", {0x70, 0x90, 0x6D8}, "", "");
    aux.semantic = "candidate";
    aux.writable = false;

    Resolver resolver(&Read, &memory);
    const auto fixedRead = resolver.Resolve(base, 0x3000, fixed);
    const auto variableRead = resolver.Resolve(base, 0x3000, variable);
    const auto raceRead = resolver.Resolve(base, 0x3000, race);
    const auto copyRead = resolver.Resolve(base, 0x3000, raceCopy);
    const auto auxRead = resolver.Resolve(base, 0x3000, aux);
    assert(fixedRead.address == 0x40718 && fixedRead.bits && IntValue(fixedRead) == 0);
    assert(variableRead.address == 0x40720 && IntValue(variableRead) == 12500);
    assert(raceRead.address == 0x506D8 && IntValue(raceRead) == 125);
    assert(copyRead.address == 0x50720 && IntValue(copyRead) == 125);
    assert(auxRead.address == 0x406D8 && IntValue(auxRead) == 88);
    Field pythonAlias = MoneyField("read_only_alias", {0x70, 0x90, 0, 0x718}, "", "");
    pythonAlias.writable = false;
    const auto aliasRead = resolver.Resolve(base, 0x3000, pythonAlias);
    assert(aliasRead.address == 0x50718 && IntValue(aliasRead) == IntValue(variableRead));
    assert(aliasRead.address != variableRead.address); // Equality of observed values is not address identity.
    assert(resolver.Stats().pointerReads == 4); // common prefix cached, one extra P dereference.
    assert(resolver.Stats().cacheHits >= 10);

    // Unknown chain is not a fabricated zero; a real zero above stays present.
    Field unknown;
    unknown.id = "vehicle_health";
    unknown.enabled = false;
    unknown.semantic = "not_confirmed";
    unknown.reason = "not_defined";
    const auto unknownRead = resolver.Resolve(base, 0x3000, unknown);
    assert(!unknownRead.bits && !unknownRead.address && !unknownRead.error.empty());

    Field dataField;
    dataField.id = "data_fixture";
    dataField.rootRva = 0x2000;
    dataField.offsets = {0x18};
    dataField.chainDefined = true;
    dataField.enabled = true;
    dataField.semantic = "data_layout";
    dataField.type = ValueType::Float32;
    memory.pointers[base + 0x2000] = 0x60000;
    memory.values[0x60018] = 0x42A00000; // Float 80; no extra dereference.
    const auto dataRead = resolver.Resolve(base, 0x3000, dataField);
    assert(dataRead.address == 0x60018 && dataRead.bits && ValueText(dataField, dataRead) == "80");

    // Signed final offsets are applied after the final dereference, relative to C.
    memory.values[0x3EA48] = 0x3F800000; // C - 0x15B8 = float 1.0.
    Field candidate;
    candidate.id = "candidate_cpp_n15b8";
    candidate.group = "candidatos";
    candidate.type = ValueType::Float32;
    candidate.rootRva = 0x1000;
    candidate.offsets = {0x70, 0x90, -0x15B8};
    candidate.chainDefined = true;
    candidate.enabled = true;
    candidate.semantic = "candidate";
    Resolver signedResolver(&Read, &memory);
    const auto signedRead = signedResolver.Resolve(base, 0x3000, candidate);
    assert(signedRead.address == 0x3EA48 && signedRead.bits && ValueText(candidate, signedRead) == "1");
    std::uint64_t address = 0;
    assert(!AddOffset(0x1000, INT64_MIN, address));
    assert(AddOffset(0x40000, -0x15B8, address) && address == 0x3EA48);

    // Float NaN/Inf become unavailable readings with an explicit error.
    memory.values[0x3EA48] = 0x7FC00000;
    Resolver nanResolver(&Read, &memory);
    const auto nanRead = nanResolver.Resolve(base, 0x3000, candidate);
    assert(!nanRead.bits && nanRead.address && nanRead.error.find("NaN/Inf") != std::string::npos);

    // Whitelist uses the production RVA, not the small fake memory image RVA.
    for (auto* field : {&fixed, &variable, &race, &raceCopy, &aux}) field->rootRva = kMoneyRootRva;
    assert(CanWriteMoney(fixed));
    assert(CanWriteMoney(variable));
    assert(CanWriteMoney(race));
    assert(CanWriteMoney(raceCopy));
    assert(!CanWriteMoney(aux));
    Field spoof = MoneyField("money_racecopy", {0x70, 0x90, 0, 0x720}, "Python", "Copia HUD");
    spoof.rootRva = kMoneyRootRva;
    assert(!CanWriteMoney(spoof)); // Only the four exact shared IDs are whitelisted.
    fixed.offsets.back() = 0x6D8;
    assert(!CanWriteMoney(fixed)); // Exact root/path is part of the write gate.

    std::vector<std::int64_t> parsed;
    assert(ParseOffsets("0x70, 0x90, -0x15b8", parsed));
    assert((parsed == std::vector<std::int64_t>{0x70, 0x90, -0x15B8}));
    assert(!ParseOffsets("0x70,", parsed));

    // Read the real shared catalog offline with the production Windows INI API.
    const auto catalog = LoadCatalog(L"offsets\\telemetry_catalog.ini");
    assert(catalog.valid && catalog.fields.size() == 82);
    unsigned writable = 0, unknowns = 0, candidates = 0, data = 0, money = 0;
    for (const auto& field : catalog.fields) {
        if (CanWriteMoney(field)) ++writable;
        if (field.group == "dinheiro") ++money;
        if (field.group == "data") ++data;
        if (field.group == "candidatos") ++candidates;
        if (field.semantic == "not_confirmed") {
            ++unknowns;
            assert(!field.enabled && !field.chainDefined && !field.rootRva && !field.writable);
        } else {
            assert(field.enabled && field.chainDefined && field.rootRva && field.error.empty());
        }
        if (field.id == "money_aux_cpp") {
            assert(field.group == "dinheiro" && field.semantic == "candidate" && !field.writable);
        }
    }
    assert(writable == 4 && money == 5 && data == 4 && candidates == 70 && unknowns == 3);
    std::cout << "telemetry checks passed: signed offsets, C/P chains, cached prefixes, zero/unknown, NaN, exact write whitelist; INI 82 fields (5 money, 4 Data, 3 unknown, 70 candidates)\n";
    return 0;
}
