#include "../core/present_meter.h"
#include <cmath>
#include <cstdio>

int main() {
    nfsmod::PresentMeter meter;
    meter.Sample(0.0);
    if (meter.Ready()) return 1;
    for (int i = 1; i <= 30; ++i) meter.Sample(i / 60.0);
    if (!meter.Ready() || std::abs(meter.Fps() - 60.0) > 0.001 ||
        std::abs(meter.Milliseconds() - 1000.0 / 60.0) > 0.001) return 2;
    for (int i = 1; i <= 15; ++i) meter.Sample(0.5 + i / 30.0);
    if (std::abs(meter.Fps() - 30.0) > 0.001) return 3;
    meter.Sample(-1.0);
    if (meter.Ready()) return 4;
    std::puts("PASS: PresentMeter 60 FPS, 30 FPS, periodo inicial e relogio reiniciado");
    return 0;
}
