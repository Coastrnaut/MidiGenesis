// MG-715 (R6-140) core.r6_mt_engines: every enabled engine of the generator catalog gets a recorded verdict per
// relation. Arguments: <verdicts.json> [--write].
//  transpose_equivariant    the catalog fixture input (D minor, i-VI-III-VII, seed 2026) and its copy in the key
//                           moved by k (k = +3, -5; chords rebuilt from their roman numerals, requested range moved by k)
//                           give the same notes (onset, duration, velocity, order) with every pitch moved by k;
//  register_after_transpose the same moved key with the requested range unchanged keeps every note in [low, high].
// Drum engines (category drums, or only drum or percussion roles) are not_declared. An engine error is a failure with
// the error code; a base note that would leave MIDI 0..127 makes the case inapplicable. Qt-free, offline.
#include "mg_test_main.h"

#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/theory/theory.h"
#include "../mt_verdicts.h"

namespace {
using namespace mg;
using namespace mg::gen;

constexpr int kShifts[] = {3, -5};

bool isDrumEngine(const StrategyInfo& s) {
    if (s.category == "drums") return true;
    if (s.roles.empty()) return false;
    for (auto r : s.roles)
        if (r != TrackRole::Drums && r != TrackRole::Percussion) return false;
    return true;
}

// The fixture context in the key moved by k: tonic moved, every chord rebuilt from its roman numeral in the new key
// (root, pitch classes, symbol), or moved by k when the numeral does not parse.
Context movedContext(const Context& base, int k) {
    Context c = base;
    c.key.tonic = ((base.key.tonic + k) % 12 + 12) % 12;
    for (auto& e : c.chords) {
        auto ch = theory::romanToChord(e.roman, c.key);
        if (ch.ok()) {
            e.symbol = ch.value().symbol(theory::keyPrefersFlats(c.key.tonic, c.key.scale));
            e.root = ch.value().root;
            e.pitchClasses = ch.value().pitchClasses();
            if (e.bass >= 0) e.bass = ((e.bass + k) % 12 + 12) % 12;
        } else {
            e.root = ((e.root + k) % 12 + 12) % 12;
            for (auto& pc : e.pitchClasses) pc = ((pc + k) % 12 + 12) % 12;
            if (e.bass >= 0) e.bass = ((e.bass + k) % 12 + 12) % 12;
        }
    }
    return c;
}

std::string noteText(const Note& n) {
    return "{start " + std::to_string(n.start) + ", dur " + std::to_string(n.duration) + ", pitch " + std::to_string(n.pitch) +
           ", vel " + std::to_string(n.velocity) + "}";
}

Result<std::vector<Note>> runEngine(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& in) {
    return reg.run(id, in, RandomStream(kCatalogFixtureSeed));
}

// First difference between the base output moved by k and the moved run; empty when equivariant.
std::string equivarianceMismatch(const std::vector<Note>& base, const std::vector<Note>& moved, int k) {
    const std::string tag = "k " + std::to_string(k) + ": ";
    for (std::size_t i = 0; i < base.size() && i < moved.size(); ++i) {
        Note want = base[i];
        want.pitch += k;
        const Note& got = moved[i];
        if (want.start != got.start || want.duration != got.duration || want.velocity != got.velocity || want.pitch != got.pitch)
            return tag + "note " + std::to_string(i) + " expected " + noteText(want) + " got " + noteText(got);
    }
    if (base.size() != moved.size())
        return tag + "note count expected " + std::to_string(base.size()) + " got " + std::to_string(moved.size());
    return {};
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mt_engines_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: r6_mt_engines_check <verdicts.json> [--write]\n");
        return 2;
    }
    const bool write = argc >= 3 && std::string(argv[2]) == "--write";
    const auto& reg = GeneratorRegistry::builtin();
    mttest::Table t;
    t.suite = "engines";
    const auto engines = reg.list();
    t.inputs["engines"] = static_cast<int>(engines.size());
    t.inputs["fixture"] = "catalogFixtureInput, D minor i-VI-III-VII, 8 bars, seed 2026";
    t.inputs["transpositions"] = "+3, -5";

    for (const auto& info : engines) {
        auto& eq = t.at(info.id, "transpose_equivariant");
        auto& reg2 = t.at(info.id, "register_after_transpose");
        if (isDrumEngine(info)) {
            eq.declared = reg2.declared = false;
            eq.reason = reg2.reason = "drum engine: fixed kit pitches, transposition not declared";
            continue;
        }
        const StrategyInput baseIn = catalogFixtureInput(info);
        const auto base = runEngine(reg, info.id, baseIn);
        if (!base.ok()) {
            const std::string why = "base run error " + base.error().code;
            eq.appliedCase(false, why);
            reg2.appliedCase(false, why);
            continue;
        }
        for (int k : kShifts) {
            bool inRange = true;
            for (const auto& n : base.value())
                if (n.pitch + k < 0 || n.pitch + k > 127) inRange = false;
            StrategyInput moved = baseIn;
            moved.ctx = movedContext(baseIn.ctx, k);
            if (!inRange) {
                eq.inapplicableCase("transpose.out_of_range");
            } else {
                moved.low = baseIn.low + k;
                moved.high = baseIn.high + k;
                const auto out = runEngine(reg, info.id, moved);
                if (!out.ok()) eq.appliedCase(false, "k " + std::to_string(k) + ": error " + out.error().code);
                else {
                    const std::string mm = equivarianceMismatch(base.value(), out.value(), k);
                    eq.appliedCase(mm.empty(), mm);
                }
            }
            StrategyInput same = baseIn;
            same.ctx = moved.ctx;
            const auto out2 = runEngine(reg, info.id, same);
            if (!out2.ok()) {
                reg2.appliedCase(false, "k " + std::to_string(k) + ": error " + out2.error().code);
                continue;
            }
            std::string mm;
            for (std::size_t i = 0; i < out2.value().size() && mm.empty(); ++i) {
                const auto& n = out2.value()[i];
                if (n.pitch < same.low || n.pitch > same.high)
                    mm = "k " + std::to_string(k) + ": note " + std::to_string(i) + " " + noteText(n) + " outside [" +
                         std::to_string(same.low) + ", " + std::to_string(same.high) + "]";
            }
            reg2.appliedCase(mm.empty(), mm);
        }
    }
    return mttest::finish("r6_mt_engines_check", t, argv[1], write);
}
