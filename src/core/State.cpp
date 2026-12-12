#include "State.hpp"

#include <algorithm>
#include <chrono>

namespace iri::state {
    double now() {
        using namespace std::chrono;
        static auto const start = steady_clock::now();
        return duration<double>(steady_clock::now() - start).count();
    }

    void resetAttemptStats() {
        noclipHits = 0;
        noclipTotalTicks = 0;
        noclipDeadTicks = 0;
        noclipHitThisTick = false;
        noclipHitLastTick = false;
    }

    int currentCPS() {
        double t = now();
        while (!clickTimes.empty() && t - clickTimes.front() > 1.0) {
            clickTimes.pop_front();
        }
        int cps = static_cast<int>(clickTimes.size());
        peakCPS = std::max(peakCPS, cps);
        return cps;
    }

    float noclipAccuracy() {
        if (noclipTotalTicks <= 0) return 100.f;
        float acc = 100.f * (1.f - static_cast<float>(noclipDeadTicks) / static_cast<float>(noclipTotalTicks));
        return std::clamp(acc, 0.f, 100.f);
    }
}
