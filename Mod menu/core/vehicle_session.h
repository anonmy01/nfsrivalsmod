#pragma once

#include "../modules/esp_service.h"
#include <cmath>
#include <array>
#include <cstdint>

namespace nfsmod::esp {
struct RecentDrive {
    struct Sample { std::uint64_t at; float speed,acceleration; bool measured; };
    static constexpr int capacity=301;
    std::array<Sample,capacity> data{};
    int head=0,count=0;
    const Sample& Get(int i) const { return data[(head+capacity-count+i)%capacity]; }
    void Clear() { head=count=0; }
    void Add(Sample sample) {
        if (count) {
            const auto last=Get(count-1).at;
            if (sample.at<=last || sample.at-last<100) return;
            while (count && sample.at-Get(0).at>30000) --count;
        }
        data[head]=sample;
        head=(head+1)%capacity;
        if (count<capacity) ++count;
    }
    double Mean() const {
        if (count<2) return count?Get(0).speed:0;
        double area=0;
        for(int i=1;i<count;++i)
            area+=(Get(i-1).speed+Get(i).speed)*.5*double(Get(i).at-Get(i-1).at);
        return area/double(Get(count-1).at-Get(0).at);
    }
};
class VehicleSessionTelemetry {
public:
    RecentDrive recent;
    bool speedValid = false;
    bool maximumSpeedValid = false;
    bool accelerationValid = false;
    bool bestZeroToHundredValid = false;
    bool bestZeroToTwoHundredValid = false;
    bool bestHundredToTwoHundredValid = false;
    bool peakAccelerationValid = false;
    bool peakDecelerationValid = false;
    bool bestBrakingMetersValid = false;
    double bestBrakingMeters = 0;
    float speedKmh = 0;
    float maximumSpeedKmh = 0;
    double accelerationMetersPerSecondSquared = 0;
    double peakAccelerationMetersPerSecondSquared = 0;
    double peakDecelerationMetersPerSecondSquared = 0;
    double distanceKilometers = 0;
    double bestZeroToHundredSeconds = 0;
    double bestZeroToTwoHundredSeconds = 0;
    double bestHundredToTwoHundredSeconds = 0;

    void Reset() { *this = VehicleSessionTelemetry{}; }

    void MarkUnavailable() {
        recent.Clear();
        speedValid = false;
        BreakContinuity();
        sampleAt_ = 0;
    }

    bool Armed() const { return armed_; }
    bool Running() const { return running_; }

    void Update(const Snapshot& snapshot, std::uint64_t now) {
        if (snapshot.selectionValidated && snapshot.managerIdentity &&
            snapshot.at <= now && now - snapshot.at < kFreshMs) {
            for (const auto& entity : snapshot.entities) {
                if (entity.selected) {
                    UpdateSelected(snapshot, entity, now);
                    return;
                }
            }
        }
        MarkUnavailable();
    }

private:
    void UpdateSelected(const Snapshot& snapshot, const Entity& entity, std::uint64_t now) {
        if (!entity.identity || !entity.observedAt ||
            entity.observedAt > now || now - entity.observedAt >= kFreshMs ||
            !entity.speedKmhValid || !std::isfinite(entity.speedKmh) || entity.speedKmh < 0) {
            MarkUnavailable();
            return;
        }

        if (managerIdentity_ != snapshot.managerIdentity || vehicleIdentity_ != entity.identity) {
            Reset();
            managerIdentity_ = snapshot.managerIdentity;
            vehicleIdentity_ = entity.identity;
        }

        if (entity.observedAt <= sampleAt_) return;
        speedValid = true;
        speedKmh = entity.speedKmh;
        if (!maximumSpeedValid || speedKmh > maximumSpeedKmh) {
            maximumSpeedKmh = speedKmh;
            maximumSpeedValid = true;
        }

        const std::uint64_t previousAt = sampleAt_;
        const float previousSpeed = previousSpeedKmh_;
        bool continuous = false;
        std::uint64_t elapsedMs = 0;
        if (previousAt) {
            elapsedMs = entity.observedAt - previousAt;
            if (elapsedMs < kMinimumSampleMs) return;
            if (elapsedMs >= kFreshMs) {
                BreakContinuity();
            } else {
                continuous = true;
                const double elapsedSeconds = static_cast<double>(elapsedMs) / 1000.0;
                distanceKilometers +=
                    (static_cast<double>(previousSpeed) + speedKmh) * 0.5 * elapsedSeconds / 3600.0;
                UpdateAcceleration(previousSpeed, speedKmh, elapsedSeconds);
            }
        }

        if (speedKmh <= kStoppedSpeedKmh) {
            if (running_) {
                running_ = false;
                armed_ = false;
                stationaryTracking_ = false;
            }
            if (!stationaryTracking_) {
                stationaryTracking_ = true;
                stationarySinceMs_ = entity.observedAt;
            }
            if (!armed_ && entity.observedAt - stationarySinceMs_ >= kArmDurationMs)
                armed_ = true;
        } else if (!running_) {
            stationaryTracking_ = false;
            if (continuous && armed_ && previousSpeed <= kStoppedSpeedKmh) {
                running_ = true;
                armed_ = false;
                runStartMs_ = previousAt;
                runHundredReached_ = false;
                runTwoHundredReached_ = false;
                runHundredAtMs_ = 0;
            }
        }

        if (running_ && continuous) RecordThresholds(previousSpeed, speedKmh, previousAt, entity.observedAt);
        UpdateBraking(previousSpeed, speedKmh, previousAt, entity.observedAt, continuous);
        if (!continuous) recent.Clear();
        recent.Add({entity.observedAt,speedKmh,float(accelerationMetersPerSecondSquared),accelerationValid});
        sampleAt_ = entity.observedAt;
        previousSpeedKmh_ = speedKmh;
    }

    static constexpr std::uint64_t kFreshMs = 250;
    static constexpr std::uint64_t kMinimumSampleMs = 30;
    static constexpr std::uint64_t kArmDurationMs = 400;
    static constexpr float kStoppedSpeedKmh = 3.0f;

    std::uint64_t managerIdentity_ = 0;
    std::uintptr_t vehicleIdentity_ = 0;
    std::uint64_t sampleAt_ = 0;
    std::uint64_t stationarySinceMs_ = 0;
    std::uint64_t runStartMs_ = 0;
    std::uint64_t runHundredAtMs_ = 0;
    float previousSpeedKmh_ = 0;
    double filteredAcceleration_ = 0;
    bool accelerationFilterValid_ = false;
    bool stationaryTracking_ = false;
    bool armed_ = false;
    bool running_ = false;
    bool runHundredReached_ = false;
    bool runTwoHundredReached_ = false;
    bool braking_ = false;
    double brakingDistanceKm_ = 0;

    void BreakContinuity() {
        accelerationValid = false;
        accelerationFilterValid_ = false;
        stationaryTracking_ = false;
        armed_ = false;
        running_ = false;
        runHundredReached_ = false;
        runTwoHundredReached_ = false;
        runHundredAtMs_ = 0;
        braking_ = false;
    }

    // PATCH 15.30: braking distance from 100 km/h to a practical stop (the same
    // 3 km/h threshold used to arm a run). The integration starts exactly at the
    // crossing sample — only the fraction of that sample after 100 km/h counts —
    // and keeps the shortest complete stop. A re-acceleration or a discontinuity
    // aborts the measurement; stops shorter than 10 m (about 4 g of average
    // deceleration, typical of a crash instead of braking) are discarded.
    void UpdateBraking(float previousSpeed, float speed, std::uint64_t previousAt,
                       std::uint64_t at, bool continuous) {
        if (!continuous) { braking_ = false; return; }
        const double elapsedSeconds = static_cast<double>(at - previousAt) / 1000.0;
        if (!braking_) {
            if (previousSpeed >= 100 && speed < 100) {
                const double fraction =
                    speed < previousSpeed ? (previousSpeed - 100) / (previousSpeed - speed) : 0.0;
                brakingDistanceKm_ = (previousSpeed + speed) * 0.5 * elapsedSeconds * fraction / 3600.0;
                braking_ = true;
            }
            return;
        }
        if (speed > previousSpeed + 2 || speed > 100) { braking_ = false; return; }
        brakingDistanceKm_ += (previousSpeed + speed) * 0.5 * elapsedSeconds / 3600.0;
        if (speed <= kStoppedSpeedKmh) {
            const double meters = brakingDistanceKm_ * 1000.0;
            if (meters >= 10 && meters < 2000)
                KeepBest(meters, bestBrakingMeters, bestBrakingMetersValid);
            braking_ = false;
        }
    }

    void UpdateAcceleration(float previousSpeed, float speed, double elapsedSeconds) {
        const double raw = (static_cast<double>(speed) - previousSpeed) / 3.6 / elapsedSeconds;
        if (!std::isfinite(raw)) {
            accelerationValid = false;
            accelerationFilterValid_ = false;
            return;
        }
        const double alpha = elapsedSeconds / (0.25 + elapsedSeconds);
        filteredAcceleration_ = accelerationFilterValid_ ?
            filteredAcceleration_ + alpha * (raw - filteredAcceleration_) : raw;
        accelerationFilterValid_ = true;
        accelerationMetersPerSecondSquared = filteredAcceleration_;
        accelerationValid = true;
        if (filteredAcceleration_ > 0 &&
            (!peakAccelerationValid || filteredAcceleration_ > peakAccelerationMetersPerSecondSquared)) {
            peakAccelerationMetersPerSecondSquared = filteredAcceleration_;
            peakAccelerationValid = true;
        }
        if (filteredAcceleration_ < 0 &&
            (!peakDecelerationValid || filteredAcceleration_ < peakDecelerationMetersPerSecondSquared)) {
            peakDecelerationMetersPerSecondSquared = filteredAcceleration_;
            peakDecelerationValid = true;
        }
    }

    static std::uint64_t CrossingTime(float previousSpeed, float speed,
                                      float threshold, std::uint64_t previousAt,
                                      std::uint64_t at) {
        const double fraction = (threshold - previousSpeed) / (speed - previousSpeed);
        return previousAt + static_cast<std::uint64_t>(fraction * static_cast<double>(at - previousAt));
    }

    static void KeepBest(double candidate, double& best, bool& valid) {
        if (candidate < 0 || !std::isfinite(candidate)) return;
        if (!valid || candidate < best) {
            best = candidate;
            valid = true;
        }
    }

    void RecordThresholds(float previousSpeed, float speed,
                          std::uint64_t previousAt, std::uint64_t at) {
        if (!runHundredReached_ && previousSpeed < 100 && speed >= 100) {
            runHundredAtMs_ = CrossingTime(previousSpeed, speed, 100, previousAt, at);
            const double elapsed = static_cast<double>(runHundredAtMs_ - runStartMs_) / 1000.0;
            KeepBest(elapsed, bestZeroToHundredSeconds, bestZeroToHundredValid);
            runHundredReached_ = true;
        }
        if (!runTwoHundredReached_ && previousSpeed < 200 && speed >= 200) {
            const std::uint64_t crossing = CrossingTime(previousSpeed, speed, 200, previousAt, at);
            const double elapsed = static_cast<double>(crossing - runStartMs_) / 1000.0;
            KeepBest(elapsed, bestZeroToTwoHundredSeconds, bestZeroToTwoHundredValid);
            if (runHundredReached_ && crossing >= runHundredAtMs_) {
                const double hundredToTwoHundred =
                    static_cast<double>(crossing - runHundredAtMs_) / 1000.0;
                KeepBest(hundredToTwoHundred, bestHundredToTwoHundredSeconds,
                         bestHundredToTwoHundredValid);
            }
            runTwoHundredReached_ = true;
            running_ = false;
        }
    }
};
} // namespace nfsmod::esp
