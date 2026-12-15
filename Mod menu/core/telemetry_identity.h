#pragma once
#include "telemetry_types.h"

namespace nfsmod::telemetry {

// Worker-owned cache. Keeps the hashed image file open without write/delete
// sharing, so its on-disk identity cannot be replaced while offsets are in use.
class IdentityCache {
public:
    ~IdentityCache();
    Identity Check(const Catalog& catalog);
private:
    bool checked_ = false;
    void* file_ = nullptr;
    Identity identity_;
};

} // namespace nfsmod::telemetry
