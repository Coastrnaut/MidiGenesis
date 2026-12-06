// MG-736 (R6-177) core.r6_key_notes_only_ignores_chords (spec US2, FR-006): in notes_only mode the key-estimate result
// is byte-identical (canonical JSON) for compositions that differ only in their chord map. For every composition of
// the equivalence set the variants are: chord map removed; the last stored chord's root set to each other pitch
// class; the chord map replaced by I-IV-V-I in C over the same length; a chord map added when there is none.
// Negative self-test: the same comparison in shipped mode finds at least one difference across the set (US2-2).
// US2-3: a notes_only request with final_root_boost 3.0 reports final_root_boost null and not applied.
// Qt-free, offline; every preset.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "key_test_inputs.h"
#include "midigenesis/analysis/key_estimate.h"

namespace {
using namespace mg;
using namespace mg::analysis;

std::vector<ChordEvent> iIvVI(Tick length) {
    const Tick len = length > 0 ? length : 4 * 1920;
    const Tick q = std::max<Tick>(1, len / 4);
    std::vector<ChordEvent> out;
    out.push_back({0, q, "C", "I", 0, {0, 4, 7}, -1, false});
    out.push_back({q, q, "F", "IV", 5, {5, 9, 0}, -1, false});
    out.push_back({2 * q, q, "G", "V", 7, {7, 11, 2}, -1, false});
    out.push_back({3 * q, len - 3 * q, "C", "I", 0, {0, 4, 7}, -1, false});
    return out;
}

std::vector<Composition> chordVariants(const Composition& c) {
    std::vector<Composition> v;
    Composition removed = c;
    removed.chords.clear();
    v.push_back(removed);
    if (!c.chords.empty()) {
        for (int pc = 0; pc < 12; ++pc) {
            if (pc == c.chords.back().root) continue;
            Composition x = c;
            x.chords.back().root = pc;
            v.push_back(x);
        }
    }
    Composition replaced = c;
    replaced.chords = iIvVI(c.endTick());
    v.push_back(replaced);  // also "a chord map added" when c has none
    return v;
}

std::string dumpOf(const Composition& c, KeyMode m) {
    KeyOptions o;
    o.mode = m;
    auto r = estimateKeyWith(c, o);
    return r.ok() ? toJson(r.value()).dump() : "error:" + r.error().code;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_key_notes_only_ignores_chords_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_key_notes_only_ignores_chords_check <repo root>\n");
        return 2;
    }
    std::vector<std::string> errors;
    const auto items = keytest::loadEquivalenceSet(argv[1], errors);
    int failures = 0;
    auto fail = [&](const std::string& what) {
        if (failures < 40) std::printf("FAIL %s\n", what.c_str());
        ++failures;
    };
    for (const auto& e : errors) fail("load " + e);
    if (items.size() != 806) fail("equivalence set has " + std::to_string(items.size()) + " compositions, want 806");

    std::size_t comparisons = 0, shippedDifferences = 0;
    for (const auto& it : items) {
        const std::string base = dumpOf(it.comp, KeyMode::NotesOnly);
        if (base.rfind("error:", 0) == 0) { fail(it.id() + ": " + base); continue; }
        const std::string baseShipped = dumpOf(it.comp, KeyMode::Shipped);
        for (const auto& var : chordVariants(it.comp)) {
            ++comparisons;
            if (dumpOf(var, KeyMode::NotesOnly) != base) fail(it.id() + ": notes_only result depends on the chord map");
            if (dumpOf(var, KeyMode::Shipped) != baseShipped) ++shippedDifferences;
        }
    }
    if (shippedDifferences == 0) fail("negative self-test: shipped mode never changed with the chord map");

    // US2-3.
    {
        KeyOptions o;
        o.mode = KeyMode::NotesOnly;
        o.finalRootBoost = 3.0;
        Composition c = items.empty() ? Composition{} : items.front().comp;
        auto r = estimateKeyWith(c, o);
        if (!r.ok()) fail("notes_only with final_root_boost 3.0 refused");
        else {
            const Json j = toJson(r.value());
            if (!j["final_root_boost"].isNull()) fail("notes_only reports a final_root_boost");
            if (j["final_root_boost_applied"].asBool(true)) fail("notes_only reports final_root_boost_applied");
        }
    }
    if (failures) {
        std::printf("r6_key_notes_only_ignores_chords_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_key_notes_only_ignores_chords_check: OK (%zu compositions, %zu chord-map variants byte-identical in "
                "notes_only; shipped differs on %zu)\n",
                items.size(), comparisons, shippedDifferences);
    return 0;
}
