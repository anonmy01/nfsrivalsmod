#pragma once
#include "telemetry_types.h"

namespace nfsmod::telemetry {

bool ParseUnsigned(const std::string& text, std::uint64_t& value);
bool ParseSigned(const std::string& text, std::int64_t& value);
bool ParseOffsets(const std::string& text, std::vector<std::int64_t>& offsets);
Catalog LoadCatalog(const std::wstring& path);

// Explicit IDs AND their known chains form the write whitelist. Metadata alone
// can never grant write access, and auxiliary/candidate fields never qualify.
bool CanWriteMoney(const Field& field, std::string* reason = nullptr);
const char* MoneyRole(const Field& field);

} // namespace nfsmod::telemetry
