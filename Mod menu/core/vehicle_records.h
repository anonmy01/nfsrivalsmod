#pragma once

#include "vehicle_session.h"
#include <array>
#include <cmath>
#include <cstring>

namespace nfsmod::esp {
// PATCH 15.30: all-time best results per vehicle model. The key is the model
// string from the ESP (stable between sessions); the runtime identity is a
// pointer and dies with the process. Plain POD on purpose — it is saved with
// hud::Store::WriteBytes next to the career file and validated by Valid()
// before use, following the same recovery pattern as the other stores.
struct VehicleRecords {
    static constexpr unsigned kCapacity = 24;
    static constexpr std::size_t kModelBytes = 24;

    struct Entry {
        char model[kModelBytes]{};
        unsigned zeroToHundredMs = 0;        // shortest 0-100
        unsigned zeroToTwoHundredMs = 0;     // shortest 0-200
        unsigned hundredToTwoHundredMs = 0;  // shortest 100-200
        unsigned brakingCentimeters = 0;     // shortest 100 km/h to ~stop
        unsigned topSpeedDeciKmh = 0;        // highest top speed

        bool Plausible() const {
            return model[kModelBytes - 1] == '\0' &&
                zeroToHundredMs < 600000 && zeroToTwoHundredMs < 600000 &&
                hundredToTwoHundredMs < 600000 && brakingCentimeters < 100000 &&
                topSpeedDeciKmh < 10000;
        }
    };

    unsigned version = 1;
    std::array<Entry, kCapacity> entries{};

    bool Valid() const {
        if (version != 1) return false;
        for (const auto& entry : entries) if (!entry.Plausible()) return false;
        return true;
    }

    const Entry* Find(const char* model) const {
        if (!model || !*model) return nullptr;
        for (const auto& entry : entries)
            if (entry.model[0] && std::strncmp(entry.model, model, kModelBytes) == 0) return &entry;
        return nullptr;
    }

    void Clear(const char* model) {
        if (!model || !*model) return;
        for (auto& entry : entries)
            if (entry.model[0] && std::strncmp(entry.model, model, kModelBytes) == 0) entry = {};
    }

    // Feeds the current session's bests for the model. Returns true when a new
    // entry was created or an existing one improved, so the caller knows the
    // data changed and can schedule a save.
    bool Observe(const char* model, const VehicleSessionTelemetry& session) {
        if (!model || !*model) return false;
        Entry* entry = nullptr;
        for (auto& candidate : entries) {
            if (candidate.model[0] && std::strncmp(candidate.model, model, kModelBytes) == 0) {
                entry = &candidate;
                break;
            }
            if (!entry && !candidate.model[0]) entry = &candidate;
        }
        if (!entry) return false;  // table full: keep the existing models only
        const bool fresh = !entry->model[0];
        if (fresh) {
            auto length = std::strlen(model);
            if (length >= kModelBytes) length = kModelBytes - 1;
            std::memcpy(entry->model, model, length);
            entry->model[length] = '\0';
        }
        bool improved = false;
        improved |= KeepLower(session.bestZeroToHundredValid,
                              session.bestZeroToHundredSeconds, 1000.0, 600000u,
                              entry->zeroToHundredMs);
        improved |= KeepLower(session.bestZeroToTwoHundredValid,
                              session.bestZeroToTwoHundredSeconds, 1000.0, 600000u,
                              entry->zeroToTwoHundredMs);
        improved |= KeepLower(session.bestHundredToTwoHundredValid,
                              session.bestHundredToTwoHundredSeconds, 1000.0, 600000u,
                              entry->hundredToTwoHundredMs);
        improved |= KeepLower(session.bestBrakingMetersValid,
                              session.bestBrakingMeters, 100.0, 100000u,
                              entry->brakingCentimeters);
        improved |= KeepHigher(session.maximumSpeedValid,
                               session.maximumSpeedKmh, 10.0, 10000u,
                               entry->topSpeedDeciKmh);
        return fresh || improved;
    }

private:
    // Lower is better (times and braking distance). scale converts to the
    // stored unit: 1000.0 for seconds→ms, 100.0 for meters→centimeters.
    static bool KeepLower(bool valid, double value, double scale, unsigned limit, unsigned& target) {
        if (!valid || value <= 0 || !std::isfinite(value)) return false;
        const auto candidate = static_cast<unsigned>(value * scale + 0.5);
        if (!candidate || candidate >= limit) return false;
        if (!target || candidate < target) { target = candidate; return true; }
        return false;
    }

    // Higher is better (top speed). scale 10.0 for km/h→deci-km/h.
    static bool KeepHigher(bool valid, double value, double scale, unsigned limit, unsigned& target) {
        if (!valid || value <= 0 || !std::isfinite(value)) return false;
        const auto candidate = static_cast<unsigned>(value * scale + 0.5);
        if (!candidate || candidate >= limit) return false;
        if (candidate > target) { target = candidate; return true; }
        return false;
    }
};
} // namespace nfsmod::esp
