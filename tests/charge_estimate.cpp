// Run from the repo root with c++ -std=c++11 tests/charge_estimate.cpp -o /tmp/frame-test && /tmp/frame-test
#include "../HttpImageRetrieverRunner/src/FramePower/ChargeEstimate.h"
#include <cassert>
#include <cstdio>

int main()
{
    ChargeEstimate state = {};
    for (unsigned mv = 2800; mv <= 4300; ++mv) {
        state = {};
        const auto band = state.Update(true, mv, 0);
        assert(band.upper <= 100 && !band.low);
        assert(band.lower % 5 == 0 && band.upper % 5 == 0);
        assert(band.upper - band.lower == 10 || (band.upper == 100 && band.lower == 80));
    }
    assert(!state.Update(true, 4301, 30).upper);
    assert(!state.Update(true, 2799, 60).upper);
    assert(!state.initialized);
    assert(!state.Update(false, 3820, 90).upper);
    assert(state.Update(true, 3860, 690).lower == 40); // Average 40 and 50
    assert(state.percent == 45);
    assert(!state.Update(false, 3860, 720).upper);
    assert(state.Update(true, 3860, 1320).lower == 45);
    for (int t = 30; t <= 7920; t += 30) {
        state.Update(true, 3860 + (t % 60 ? 4 : -4), 1320 + t);
    }
    assert(state.percent > 52 && state.percent < 55);
    assert(state.Update(true, 3860, 0).lower == 45); // Clock reset
    assert(state.Update(true, 3970, 5000).lower == 65); // Missing polls

    // Simulate 44 hours of timer wakes with a rising voltage, then
    // another full day on external power at the voltage plateau.
    state = {};
    BatteryOverlay previous = {};
    int changes = 0;
    for (int t = 0; t <= 68 * 3600; t += 30) {
        const unsigned mv = t >= 44 * 3600 ? 4200 : 3300 + t * 900 / (44 * 3600);
        const auto next = state.Update(true, mv, t);
        assert(next.lower >= previous.lower && next.upper >= previous.upper);
        if (next != previous) ++changes;
        previous = next;
    }
    assert(previous.lower == 80 && previous.upper == 100);
    assert(changes == 18);
    printf("Passed charge model checks, %d distinct ranges over simulated cycle.\n", changes);
}
