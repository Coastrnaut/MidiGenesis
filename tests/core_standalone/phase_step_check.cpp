// MG-1498 AC-4: the phasing process (mp_phase_shift) lets the person set the phase step length in bars (step_bars). The
// upper voice keeps its offset for step_bars bars and moves one slot per step; the last bar of each step drifts (N + 1
// notes). The default (2) is the original rule. A song text that sets step_bars shows it again after save and reopen
// and regenerates the same notes. Contract: specs/1498-mg-1498-evaluation-rhythm-musician-interact-part-4/contracts/phase-step.md
#include "mg_test_main.h"
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"
#include "midigenesis/generators/minimalism_phase.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
using namespace mg::gen;

#define PS_CHECK(x) do { if (!(x)) { std::printf("phase_step_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr int kBars = 16;
constexpr int kUpperVelocity = 70;  // the engine's upper voice (the lower voice plays 88)

StrategyInput input(std::optional<double> step) {
    StrategyInput in;
    in.ctx.timeMap = TimeMap(480);
    in.ctx.timeMap.setMeter(0, 4, 4);
    in.role = TrackRole::Lead;
    in.startBar = 0;
    in.bars = kBars;
    in.low = 55;
    in.high = 84;
    if (step) in.params["step_bars"] = *step;
    return in;
}

// Upper-voice pitches per bar, in time order.
std::vector<std::vector<int>> upperByBar(const StrategyInput& in, const std::vector<Note>& notes) {
    std::vector<std::vector<int>> out(kBars);
    for (const auto& n : notes)
        if (n.velocity == kUpperVelocity) out[static_cast<std::size_t>(in.ctx.timeMap.tickToBar(n.start).bar)].push_back(n.pitch);
    return out;
}

std::vector<int> rotate(const std::vector<int>& v, int d) {
    std::vector<int> r;
    for (std::size_t j = 0; j < v.size(); ++j) r.push_back(v[(j + static_cast<std::size_t>(d)) % v.size()]);
    return r;
}

// True when all N rotations of the base differ, so an offset can be read back unambiguously.
bool distinctRotations(const std::vector<int>& base) {
    for (int a = 0; a < static_cast<int>(base.size()); ++a)
        for (int b = a + 1; b < static_cast<int>(base.size()); ++b)
            if (rotate(base, a) == rotate(base, b)) return false;
    return true;
}

// The offset read from bar b's first N upper notes, -1 if none matches.
int offsetOf(const std::vector<int>& base, const std::vector<int>& bar) {
    if (bar.size() < base.size()) return -1;
    std::vector<int> head(bar.begin(), bar.begin() + static_cast<long>(base.size()));
    for (int d = 0; d < static_cast<int>(base.size()); ++d)
        if (rotate(base, d) == head) return d;
    return -1;
}

std::string notesKey(const std::vector<Note>& v) {
    std::string s;
    for (const auto& n : v) s += std::to_string(n.start) + ":" + std::to_string(n.duration) + ":" + std::to_string(n.pitch) + ":" + std::to_string(n.velocity) + ";";
    return s;
}

std::string songText(const std::string& param) {
    return "MGL 1\n"
           "COMPOSITION \"Phase step\"\n"
           "KEY C_MAJOR\n"
           "TEMPO 100\n"
           "METER 4/4\n"
           "SECTION A1 16 BARS { TYPE VERSE; HARMONY loop_a }\n"
           "HARMONY loop_a { C | Am | F | G }\n"
           "TRACK PHASE { ENGINE mp_phase_shift; ROLE LEAD; REGISTER G3..C6" + param + " }\n";
}

const mgl::TrackStmt* phaseTrack(const mgl::Document& d) {
    for (const auto& t : d.tracks)
        if (t.name == "PHASE") return &t;
    return nullptr;
}

}  // namespace

MG_TEST_MAIN(phase_step_check) {
    const auto& reg = GeneratorRegistry::builtin();
    // ---- the setting is declared: integer 1..16, default 2, on mp_phase_shift only ----
    auto info = reg.info("mp_phase_shift");
    PS_CHECK(info.ok() && info.value().params.size() == 1);
    const ParamSpec& spec = info.value().params.front();
    PS_CHECK(spec.name == "step_bars" && spec.min == 1 && spec.max == 16 && spec.def == 2 && spec.integer);
    for (const char* other : {"mp_additive_process", "mp_subtractive_process", "mp_rhythmic_permutation", "mp_register_accumulation"})
        PS_CHECK(reg.info(other).ok() && reg.info(other).value().params.empty());
    // invalid values are refused naming the setting
    PS_CHECK(!checkStrategyParam(info.value(), "step_bars", 0).ok() && !checkStrategyParam(info.value(), "step_bars", 17).ok());
    auto frac = checkStrategyParam(info.value(), "step_bars", 2.5);
    PS_CHECK(!frac.ok() && frac.error().message.find("step_bars") != std::string::npos);
    PS_CHECK(!reg.run("mp_phase_shift", input(0.0), RandomStream(1)).ok());
    PS_CHECK(!reg.run("mp_phase_shift", input(17.0), RandomStream(1)).ok());

    // ---- SC-003: with no setting, seeds 1..20 follow the rule of before the setting: bar b starts at slot floor(b / 2) mod N, odd bars drift ----
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        auto ref = reg.run("mp_phase_shift", input(std::nullopt), RandomStream(seed));
        auto two = reg.run("mp_phase_shift", input(2.0), RandomStream(seed));
        PS_CHECK(ref.ok() && two.ok() && notesKey(ref.value()) == notesKey(two.value()));
        const auto bars = upperByBar(input(std::nullopt), ref.value());
        const std::vector<int>& base = bars[0];
        const int N = static_cast<int>(base.size());
        PS_CHECK(N >= 3);
        for (int b = 0; b < kBars; ++b) {
            const auto& bar = bars[static_cast<std::size_t>(b)];
            PS_CHECK(static_cast<int>(bar.size()) == (b % 2 == 1 ? N + 1 : N));
            PS_CHECK(std::vector<int>(bar.begin(), bar.begin() + N) == rotate(base, (b / 2) % N));
        }
    }

    // ---- US1: the upper voice moves one slot per step length; the last bar of each step drifts ----
    int checkedSeeds = 0;
    for (std::uint64_t seed = 1; seed <= 40 && checkedSeeds < 5; ++seed) {
        auto ref = reg.run("mp_phase_shift", input(std::nullopt), RandomStream(seed));
        PS_CHECK(ref.ok());
        auto refBars = upperByBar(input(std::nullopt), ref.value());
        const std::vector<int>& base = refBars[0];  // bar 0 is locked at offset 0 for L >= 2
        const int N = static_cast<int>(base.size());
        PS_CHECK(N >= 3);
        if (!distinctRotations(base)) continue;
        ++checkedSeeds;
        // the default is the original rule: offset floor(b / 2) mod N, odd bars drift
        for (int b = 0; b < kBars; ++b) {
            PS_CHECK(offsetOf(base, refBars[static_cast<std::size_t>(b)]) == (b / 2) % N);
            PS_CHECK(static_cast<int>(refBars[static_cast<std::size_t>(b)].size()) == (b % 2 == 1 ? N + 1 : N));
        }
        auto explicit2 = reg.run("mp_phase_shift", input(2.0), RandomStream(seed));
        PS_CHECK(explicit2.ok() && notesKey(explicit2.value()) == notesKey(ref.value()));
        for (int L = 1; L <= 4; ++L) {
            auto r = reg.run("mp_phase_shift", input(L), RandomStream(seed));
            PS_CHECK(r.ok());
            auto bars = upperByBar(input(L), r.value());
            int changes = 0;
            for (int b = 0; b < kBars; ++b) {
                const auto& bar = bars[static_cast<std::size_t>(b)];
                PS_CHECK(offsetOf(base, bar) == (b / L) % N);
                PS_CHECK(static_cast<int>(bar.size()) == (b % L == L - 1 ? N + 1 : N));
                if (b > 0 && offsetOf(base, bar) != offsetOf(base, bars[static_cast<std::size_t>(b - 1)])) {
                    PS_CHECK(b % L == 0);  // moves only at a step start
                    ++changes;
                }
            }
            PS_CHECK(changes == (kBars - 1) / L);  // every step start moves the voice, never inside a step
            if (L != 2) PS_CHECK(notesKey(r.value()) != notesKey(ref.value()));  // the setting is heard
        }
    }
    PS_CHECK(checkedSeeds == 5);

    // ---- US2: the setting survives save and reopen and regenerates the same notes ----
    auto first = mgl::parseText(songText("; PARAM step_bars = 3"));
    PS_CHECK(first.ok());
    const auto* t0 = phaseTrack(*first.document);
    PS_CHECK(t0 && t0->params.count("step_bars") && t0->params.at("step_bars") == 3.0);
    auto saved = mgl::formatText(*first.document);
    PS_CHECK(saved.ok() && saved.text->find("step_bars = 3") != std::string::npos);
    auto reopened = mgl::parseText(*saved.text);
    PS_CHECK(reopened.ok());
    const auto* t1 = phaseTrack(*reopened.document);
    PS_CHECK(t1 && t1->params.count("step_bars") && t1->params.at("step_bars") == 3.0);
    auto c0 = mgl::compile(*first.document);
    auto c1 = mgl::compile(*reopened.document);
    auto cd = mgl::compile(*mgl::parseText(songText("")).document);
    PS_CHECK(c0.ok() && c1.ok() && cd.ok());
    PS_CHECK(c0.composition->tracks.size() == 1 && c1.composition->tracks.size() == 1);
    PS_CHECK(notesKey(c0.composition->tracks[0].notes) == notesKey(c1.composition->tracks[0].notes));
    PS_CHECK(!c0.composition->tracks[0].notes.empty());
    PS_CHECK(notesKey(c0.composition->tracks[0].notes) != notesKey(cd.composition->tracks[0].notes));  // the setting applies
    // an invalid value in the song text is refused
    auto bad = mgl::parseText(songText("; PARAM step_bars = 2.5"));
    PS_CHECK(!bad.ok() || !mgl::compile(*bad.document).ok());

    std::printf("phase_step_check: OK (%d seeds, step lengths 1..4, reopen keeps step_bars = 3)\n", checkedSeeds);
    return 0;
}
