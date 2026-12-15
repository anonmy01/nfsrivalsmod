#pragma once
#include <cstdint>

namespace nfsmod {
// Conta intervalos entre chamadas Present, em janelas de pelo menos 0,5 s.
// A medida nao estabelece quantos frames foram exibidos pelo monitor.
class PresentMeter {
public:
    explicit PresentMeter(double windowSeconds=0.5) : windowSeconds_(windowSeconds>0?windowSeconds:0.5) {}
    void Sample(double seconds) {
        if (!started_ || seconds < start_) {
            started_ = true;
            start_ = seconds;
            intervals_ = 0;
            ready_ = false;
            return;
        }
        ++intervals_;
        const double elapsed = seconds - start_;
        if (elapsed >= windowSeconds_) {
            fps_ = static_cast<double>(intervals_) / elapsed;
            ms_ = elapsed * 1000.0 / static_cast<double>(intervals_);
            ready_ = true;
            start_ = seconds;
            intervals_ = 0;
        }
    }
    bool Ready() const { return ready_; }
    double Fps() const { return fps_; }
    double Milliseconds() const { return ms_; }
private:
    double windowSeconds_ = 0.5;
    bool started_ = false;
    bool ready_ = false;
    double start_ = 0.0;
    double fps_ = 0.0;
    double ms_ = 0.0;
    std::uint64_t intervals_ = 0;
};
} // namespace nfsmod
