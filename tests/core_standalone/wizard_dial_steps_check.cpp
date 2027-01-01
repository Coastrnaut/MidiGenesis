// MG-2989 backlog.cap_2989.ac01_dial_steps: the stops of the composition wizard's sliders against the engine rule itself
// (ai::applyWizardDials). Creativity: all 101 raw values end on the stop with their outcome. Complexity: for fixed section
// energies the range is the expected one, every step inside it changes an energy, and nothing changes beyond it. Wrong
// slider states are named. Qt-free; no model, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

gen::ComposeRequest withEnergies(const std::vector<double>& energies) {
    gen::ComposeRequest r;
    for (const double e : energies) r.sections.push_back({"s", "verse", 4, e, 0.5});
    r.roleParams[TrackRole::Lead]["chord_snap"] = 1.0;
    return r;
}

std::vector<double> energiesAt(gen::ComposeRequest r, int complexity) {
    ai::applyWizardDials(r, complexity / 100.0, 0.5);
    std::vector<double> out;
    for (const auto& s : r.sections) out.push_back(s.energy);
    return out;
}

int creativity() {
    int same = 0;
    for (int v = 0; v <= 100; ++v) {
        const int stop = ai::snapCreativity(v);
        CHECK(stop == (v <= 30 ? 30 : v >= 70 ? 70 : 50));
        gen::ComposeRequest raw = withEnergies({0.5}), snapped = raw;
        ai::applyWizardDials(raw, 0.5, v / 100.0);
        ai::applyWizardDials(snapped, 0.5, stop / 100.0);
        same += raw.shareLabelMaterial == snapped.shareLabelMaterial && raw.reuseTheme == snapped.reuseTheme && raw.roleParams == snapped.roleParams;
    }
    CHECK(same == 101);
    return 0;
}

int complexity() {
    struct Case {
        std::vector<double> energies;
        int low, high;
    };
    for (const Case& c : {Case{{0.85, 0.9}, 0, 75}, Case{{0.86, 0.9}, 0, 75}, Case{{0.4, 0.9}, 0, 100}, Case{{0.0, 0.1}, 30, 100},
                          Case{{1.0, 1.0}, 0, 50}, Case{{0.0}, 50, 100}}) {
        const auto r = withEnergies(c.energies);
        const auto steps = ai::wizardDialSteps(r);
        CHECK(steps.hasSections);
        if (steps.complexityLow != c.low || steps.complexityHigh != c.high) {
            std::fprintf(stderr, "range %d..%d, expected %d..%d\n", steps.complexityLow, steps.complexityHigh, c.low, c.high);
            return 1;
        }
        for (int v = c.low; v < c.high; v += 5) CHECK(energiesAt(r, v) != energiesAt(r, v + 5));
        for (int v = 0; v <= 100; ++v) {
            if (v < c.low) CHECK(energiesAt(r, v) == energiesAt(r, c.low));
            if (v > c.high) CHECK(energiesAt(r, v) == energiesAt(r, c.high));
            const int snapped = ai::snapComplexity(v, steps);
            CHECK(snapped % 5 == 0 && snapped >= c.low && snapped <= c.high);
            if (v >= c.low && v <= c.high) CHECK(snapped - v <= 2 && v - snapped <= 2);
        }
        CHECK(energiesAt(r, 50) == c.energies);  // 50 is a stop of every range and changes nothing
        CHECK(ai::checkWizardDialState(steps, 50, 50, c.low, c.high).empty());
    }
    CHECK(!ai::wizardDialSteps(gen::ComposeRequest{}).hasSections);
    return 0;
}

int wrongStates() {
    const auto steps = ai::wizardDialSteps(withEnergies({0.85, 0.9}));
    const auto one = [&](int complexity, int creativity, int low, int high, const char* words) {
        const auto wrong = ai::checkWizardDialState(steps, complexity, creativity, low, high);
        return wrong.size() == 1 && wrong[0].find(words) != std::string::npos;
    };
    CHECK(one(50, 42, 0, 75, "creativity 42 is not a stop"));
    CHECK(one(50, 50, 0, 100, "the shown range is not 0 to 75"));
    CHECK(one(80, 50, 0, 75, "complexity 80 is outside the range"));
    CHECK(one(52, 50, 0, 75, "complexity 52 is not a step"));
    return 0;
}

}  // namespace

MG_TEST_MAIN(wizard_dial_steps_check) {
    if (creativity() != 0 || complexity() != 0 || wrongStates() != 0) return 1;
    std::printf("wizard_dial_steps_check: OK\n");
    return 0;
}
