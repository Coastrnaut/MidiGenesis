// MG-622 measuring tool: the cookbook-style lead sweep with guards on and off (see tests/support/melody_guard_sweep.h).
// Usage: mg_core_tests melody_guard_sweep [--seeds N] [--preset ID]... Prints one line per preset with a Lead role and
// a summary line. Evidence only (minutes); the reduced version runs in core.melody_guards.
#include "mg_test_main.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "melody_guard_sweep.h"

MG_TEST_MAIN_ARGS(melody_guard_sweep, int argc, char** argv) {
    std::vector<std::string> presets;
    std::vector<std::uint64_t> seeds = {1, 2, 3};
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--preset" && i + 1 < argc) presets.push_back(argv[++i]);
        else if (a == "--seeds" && i + 1 < argc) {
            seeds.clear();
            for (int s = 1, n = std::atoi(argv[++i]); s <= n; ++s) seeds.push_back(static_cast<std::uint64_t>(s));
        }
    }
    if (presets.empty()) presets = mgtest::cookbookPresets();
    const auto engines = mgtest::leadEngines();
    std::printf("melody_guard_sweep: %s, %zu lead engines, %zu seeds, objectives melody.motif_recurrence more + melody.stepwise_ratio more\n",
                mg::evo::kMelodyGuardsVersion, engines.size(), seeds.size());
    std::printf("preset\tengines\tfailures\ttop_on\tentropy_on\tstepwise_on\ttop_off\tentropy_off\tstepwise_off\n");
    int genres = 0, onOk = 0, offLow = 0;
    for (const auto& p : presets) {
        if (!mgtest::presetHasLead(p)) { std::printf("%s\t(no lead role: skipped, as in the cookbook)\n", p.c_str()); continue; }
        const auto t = mgtest::sweepPreset(p, engines, seeds);
        ++genres;
        onOk += t.entropyOn >= 0.5 ? 1 : 0;
        offLow += (t.entropyOff >= 0 && t.entropyOff < 0.5) ? 1 : 0;
        std::printf("%s\t%zu\t%zu\t%s\t%.3f\t%.3f\t%s\t%.3f\t%.3f\n", p.c_str(), t.engines, t.failures, t.topOn.c_str(), t.entropyOn, t.stepwiseOn,
                    t.topOff.c_str(), t.entropyOff, t.stepwiseOff);
        std::fflush(stdout);
    }
    std::printf("summary: %d genres with a lead; guards on: top lead interval entropy >= 0.5 in %d; guards off: below 0.5 in %d\n", genres, onOk, offLow);
    return onOk == genres ? 0 : 1;
}
