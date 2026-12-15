#include "telemetry_catalog.h"

#include <windows.h>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <set>

namespace nfsmod::telemetry {
namespace {

std::string Trim(std::string text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

std::string Lower(std::string text) {
    for (char& c : text) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return text;
}

// Catalog contents use the Windows profile APIs. The shared catalog is ASCII,
// so the wide API reads it identically without depending on the active codepage.
class Profile {
public:
    explicit Profile(const std::wstring& path) : path_(path) {
        HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ |
            FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (file == INVALID_HANDLE_VALUE) return;
        CloseHandle(file);
        good_ = true;
    }

    bool Good() const { return good_; }
    const std::string& Error() const { return error_; }

    std::vector<std::string> Sections(bool& truncated) const {
        truncated = false;
        std::vector<std::string> result;
        std::vector<wchar_t> data(65536);
        const DWORD n = GetPrivateProfileSectionNamesW(data.data(),
            static_cast<DWORD>(data.size()), path_.c_str());
        truncated = n >= data.size() - 2;
        for (const wchar_t* p = data.data(); *p; p += wcslen(p) + 1)
            result.push_back(Utf8(p));
        return result;
    }

    std::optional<std::string> Get(const std::string& section, const char* key) const {
        constexpr char missing[] = "{nfsmod-missing-7F10}";
        const std::wstring wideSection(section.begin(), section.end());
        const std::wstring wideKey(key, key + strlen(key));
        wchar_t data[4096]{};
        const DWORD n = GetPrivateProfileStringW(wideSection.c_str(),
            wideKey.c_str(), L"{nfsmod-missing-7F10}", data, 4096, path_.c_str());
        if (n >= 4095) return std::nullopt;
        const std::string text = Utf8(data);
        if (text == missing) return std::nullopt;
        return Trim(text);
    }

private:
    std::wstring path_;
    bool good_ = false;
    std::string error_ = "Catalogo ausente ou ilegivel";
};

bool IdValid(const std::string& id) {
    if (id.empty() || id.size() > 96) return false;
    return std::all_of(id.begin(), id.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '_' || c == '-' || c == '.';
    });
}

bool PathIs(const Field& field, std::initializer_list<std::int64_t> offsets) {
    return field.chainDefined && field.rootRva == kMoneyRootRva &&
        field.offsets == std::vector<std::int64_t>(offsets);
}

void Reject(Field& field, const std::string& error) {
    if (!field.error.empty()) field.error += "; ";
    field.error += error;
    field.enabled = false;
    field.writable = false;
}

} // namespace

std::string Utf8(const std::wstring& text) {
    if (text.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(),
        static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
        &result[0], size, nullptr, nullptr);
    return result;
}

std::string Hex(std::uint64_t value) {
    char buffer[32]{};
    sprintf_s(buffer, "0x%llX", static_cast<unsigned long long>(value));
    return buffer;
}

std::string SignedHex(std::int64_t value) {
    if (value >= 0) return "+" + Hex(static_cast<std::uint64_t>(value));
    const auto magnitude = static_cast<std::uint64_t>(-(value + 1)) + 1;
    return "-" + Hex(magnitude);
}

std::string PathText(const Field& field) {
    if (!field.chainDefined || !field.rootRva) return "nao definida";
    std::string result = "M+" + Hex(*field.rootRva);
    for (const auto offset : field.offsets)
        result = "(D(" + result + ")" + SignedHex(offset) + ")";
    return result;
}

std::int32_t IntValue(const Reading& reading) {
    std::int32_t value = 0;
    if (reading.bits) memcpy(&value, &*reading.bits, sizeof(value));
    return value;
}

std::string ValueText(const Field& field, const Reading& reading) {
    if (!reading.bits) return "indisponivel";
    if (field.type == ValueType::Int32) return std::to_string(IntValue(reading));
    float value = 0;
    memcpy(&value, &*reading.bits, sizeof(value));
    if (!std::isfinite(value)) return "float nao finito (" + Hex(*reading.bits) + ")";
    char text[64]{};
    sprintf_s(text, "%.7g", static_cast<double>(value));
    return text;
}

bool ParseUnsigned(const std::string& input, std::uint64_t& value) {
    std::string text = Trim(input);
    if (text.empty() || text[0] == '-' || text[0] == '+') return false;
    int base = 10;
    if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        text.erase(0, 2);
        base = 16;
    }
    if (text.empty()) return false;
    std::uint64_t parsed = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), parsed, base);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) return false;
    value = parsed;
    return true;
}

bool ParseSigned(const std::string& input, std::int64_t& value) {
    std::string text = Trim(input);
    if (text.empty()) return false;
    const bool negative = text[0] == '-';
    if (negative || text[0] == '+') text.erase(0, 1);
    std::uint64_t magnitude = 0;
    if (!ParseUnsigned(text, magnitude)) return false;
    const std::uint64_t limit = static_cast<std::uint64_t>(INT64_MAX) + (negative ? 1 : 0);
    if (magnitude > limit) return false;
    value = negative ? (magnitude == limit ? INT64_MIN : -static_cast<std::int64_t>(magnitude))
                     : static_cast<std::int64_t>(magnitude);
    return true;
}

bool ParseOffsets(const std::string& input, std::vector<std::int64_t>& offsets) {
    offsets.clear();
    const std::string text = Trim(input);
    if (text.empty()) return true; // Explicit empty list: direct module field.
    size_t position = 0;
    while (position < text.size()) {
        if (offsets.size() >= 32) return false;
        const size_t comma = text.find(',', position);
        std::int64_t offset = 0;
        if (!ParseSigned(text.substr(position, comma - position), offset)) return false;
        offsets.push_back(offset);
        if (comma == std::string::npos) return true;
        position = comma + 1;
    }
    return false; // A trailing comma is not a zero offset.
}

Catalog LoadCatalog(const std::wstring& path) {
    Catalog catalog;
    catalog.path = path;
    Profile profile(path);
    if (!profile.Good()) {
        catalog.diagnostics.push_back(profile.Error());
        return catalog;
    }
    bool truncated = false;
    const auto sections = profile.Sections(truncated);
    if (truncated) {
        catalog.diagnostics.push_back("Lista de secoes excede limite do Windows INI");
        return catalog;
    }
    const auto get = [&](const std::string& section, const char* key) {
        return profile.Get(section, key).value_or("");
    };
    catalog.process = get("target", "process");
    catalog.sha256 = Lower(get("target", "sha256"));
    catalog.provenance = get("target", "provenance");
    if (Lower(catalog.process) != "nfs14.exe" || catalog.sha256 != kKnownSha256 ||
        !ParseUnsigned(get("target", "image_size"), catalog.imageSize) ||
        catalog.imageSize != kKnownImageSize || catalog.provenance.empty()) {
        catalog.diagnostics.push_back("[target] nao corresponde a identidade conhecida/proveniencia");
        return catalog;
    }
    std::uint64_t interval = 0;
    if (!ParseUnsigned(get("target", "interval_ms"), interval) || interval < 100 || interval > 10000) {
        catalog.diagnostics.push_back("interval_ms deve estar entre 100 e 10000; catalogo bloqueado");
        return catalog;
    }
    catalog.intervalMs = static_cast<unsigned>(interval);
    std::set<std::string> ids;
    for (const auto& section : sections) {
        if (section.compare(0, 6, "field:") != 0) continue;
        if (catalog.fields.size() >= 512) {
            catalog.diagnostics.push_back("Mais de 512 campos: catalogo bloqueado");
            return catalog;
        }
        Field field;
        field.id = section.substr(6);
        field.label = get(section, "label");
        field.group = get(section, "group");
        field.semantic = get(section, "semantic");
        field.reason = get(section, "reason");
        field.provenance = get(section, "provenance");
        field.writeMode = get(section, "write_mode");
        field.writeField = get(section, "write_field");
        field.enabled = get(section, "enabled") == "true";
        field.writable = get(section, "writable") == "true";
        const std::string type = get(section, "type");
        if (type == "float32") field.type = ValueType::Float32;
        else if (type != "int32") Reject(field, "Tipo desconhecido");
        if (!IdValid(field.id) || !ids.insert(field.id).second) Reject(field, "ID invalido/duplicado");
        if (field.label.empty() || field.reason.empty() || field.provenance.empty())
            Reject(field, "Label, reason e provenance sao obrigatorios");
        if (field.group != "dinheiro" && field.group != "veiculo" &&
            field.group != "data" && field.group != "candidatos") Reject(field, "Grupo desconhecido");
        if (field.semantic != "observed_money" && field.semantic != "data_layout" &&
            field.semantic != "candidate" && field.semantic != "not_confirmed")
            Reject(field, "Semantica desconhecida");
        if (get(section, "enabled") != "true" && get(section, "enabled") != "false")
            Reject(field, "enabled ausente/invalido");
        if (get(section, "writable") != "true" && get(section, "writable") != "false")
            Reject(field, "writable ausente/invalido");
        std::uint64_t root = 0;
        const auto offsets = profile.Get(section, "offsets");
        if (ParseUnsigned(get(section, "root_rva"), root) && root <= catalog.imageSize - 8 &&
            offsets && ParseOffsets(*offsets, field.offsets)) {
            field.rootRva = root;
            field.chainDefined = true;
        } else {
            Reject(field, "Cadeia nao definida/invalida (sem fallback)");
        }
        if (field.semantic == "not_confirmed") Reject(field, "Campo nao confirmado: desabilitado");
        if (!field.error.empty()) catalog.diagnostics.push_back(field.id + ": " + field.error);
        if (field.writable && !CanWriteMoney(field)) {
            field.writable = false;
            catalog.diagnostics.push_back(field.id + ": escrita recusada pela whitelist nativa");
        }
        catalog.fields.push_back(std::move(field));
    }
    catalog.valid = !catalog.fields.empty();
    if (!catalog.valid) catalog.diagnostics.push_back("Nenhuma secao [field:<id>] encontrada");
    return catalog;
}

const char* MoneyRole(const Field& field) {
    if (field.id == "money_fixed" && PathIs(field, {0x70, 0x90, 0x718})) return "Saldo fixo | C+0x718";
    if (field.id == "money_variable" && PathIs(field, {0x70, 0x90, 0x720})) return "Saldo variavel | C+0x720";
    if (field.id == "money_race" && PathIs(field, {0x70, 0x90, 0, 0x6D8})) return "Corrida | P+0x6D8";
    if (field.id == "money_race_copy" && PathIs(field, {0x70, 0x90, 0, 0x720})) return "Copia da corrida | P+0x720";
    if (field.id == "money_aux_cpp" && PathIs(field, {0x70, 0x90, 0x6D8})) return "Auxiliar | C+0x6D8 (somente leitura)";
    return "Dinheiro catalogado (percurso adicional)";
}

bool CanWriteMoney(const Field& field, std::string* reason) {
    const auto deny = [&](const char* message) {
        if (reason) *reason = message;
        return false;
    };
    if (!field.enabled || !field.writable || !field.error.empty() || !field.chainDefined ||
        field.group != "dinheiro" || field.semantic != "observed_money" ||
        field.type != ValueType::Int32) return deny("Somente dinheiro observado, habilitado e int32");
    if (field.writeMode != "C++" && field.writeMode != "Python") return deny("write_mode invalido");
    bool approved = false;
    if (field.id == "money_fixed")
        approved = PathIs(field, {0x70, 0x90, 0x718}) && field.writeMode == "C++" &&
            field.writeField == "Saldo garagem";
    else if (field.id == "money_variable")
        approved = PathIs(field, {0x70, 0x90, 0x720}) && field.writeMode == "C++" &&
            field.writeField == "Copia HUD";
    else if (field.id == "money_race")
        approved = PathIs(field, {0x70, 0x90, 0, 0x6D8}) && field.writeMode == "Python" &&
            field.writeField == "Corrida";
    else if (field.id == "money_race_copy")
        approved = PathIs(field, {0x70, 0x90, 0, 0x720}) && field.writeMode == "Python" &&
            field.writeField == "Copia HUD";
    if (!approved) return deny("ID, percurso ou mapeamento de escrita fora da whitelist");
    return true;
}

} // namespace nfsmod::telemetry
