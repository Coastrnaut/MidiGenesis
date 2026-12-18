// MG-1545 backlog.cap_0183.*: the engine control-response report
// (specs/1545-mg-1545-generation-engines-musician-present-cap-0183). One program, one section per acceptance item:
//   ac1  a velocity-only control: every probed setting has the default's quantized grid;
//   ac2  an engine that plays a bar, rests a bar and restarts: silent bar 2, restart bar 3, status ok;
//   ac3  declared effects: a velocity control that also moves pitch reports pitch as undeclared; an invariant control
//        reports no change and no finding; a velocity-only control reports no undeclared effect;
//   ac4  first-species rules: a generated line lists every hard rule with 0 violations and soft rules apart; a planted
//        line with a minor-sixth leap counts one soft big-leap and stays hard-ok;
//   ac5  a chord-following engine shows changed pitches and shareB = 1 over the moved harmony; a chord-deaf one
//        shows no pitch change;
//   ac6  a control that only changes bar 3 names exactly bar 3.
// Written and compiled; run in the owner's final test run (2026-12-12 direction).
// Usage: control_response_check ac1|ac2|ac3|ac4|ac5|ac6.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/control_response.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

using Fn = std::function<Result<std::vector<Note>>(const StrategyInput&, RandomStream&)>;

StrategyInfo toyInfo(const std::string& id, const std::string& param) {
    StrategyInfo s;
    s.id = id;
    s.name = id;
    s.category = "melody";
    s.roles = {TrackRole::Lead};
    s.description = "Test engine.";
    s.provenance = "test fixture";
    s.params = {{param, 0.0, 1.0, 0.5, "test control"}};
    return s;
}

// A four-quarter-note bar at `bar` (absolute), pitches from `pitches`.
void bar4(std::vector<Note>& v, const StrategyInput& in, int bar, const std::vector<int>& pitches, int velocity) {
    const Tick beat = in.ctx.beatTicks(bar);
    for (int k = 0; k < 4; ++k) v.push_back({0, in.ctx.barTick(bar) + k * beat, beat, pitches[static_cast<std::size_t>(k)], velocity});
}

double p(const StrategyInput& in, const std::string& name) {
    auto it = in.params.find(name);
    return it == in.params.end() ? 0.5 : it->second;
}

// Plays bar 1, rests bar 2, restarts bar 1 in bar 3, then a different bar 4. The control sets the velocity; with
// `sneaky` it also moves every pitch up a tone above 0.75; with `bar3Only` it moves only bar 3's pitches instead.
Fn patterned(bool sneaky, bool bar3Only) {
    return [=](const StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
        std::vector<Note> v;
        const double c = p(in, "loud");
        const int vel = bar3Only ? 90 : 40 + static_cast<int>(std::lround(c * 80));
        const int up = sneaky && c > 0.75 ? 2 : 0;
        const int up3 = bar3Only && c > 0.75 ? 2 : 0;
        const std::vector<int> a{62 + up, 65 + up, 69 + up, 65 + up};
        bar4(v, in, in.startBar, a, vel);
        std::vector<int> b = a;
        for (auto& x : b) x += up3;
        bar4(v, in, in.startBar + 2, b, vel);
        bar4(v, in, in.startBar + 3, {60 + up, 64 + up, 67 + up, 64 + up}, vel);
        return v;
    };
}

int pcOf(int x) { return ((x % 12) + 12) % 12; }

}  // namespace

MG_TEST_MAIN_ARGS(control_response_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: control_response_check ac1|ac2|ac3|ac4|ac5|ac6\n");
        return 2;
    }
    const std::string part = argv[1];
    GeneratorRegistry toy;
    CHECK(toy.add(toyInfo("toy_velocity", "loud"), patterned(false, false)).ok());
    CHECK(toy.add(toyInfo("toy_sneaky", "loud"), patterned(true, false)).ok());
    CHECK(toy.add(toyInfo("toy_bar3", "loud"), patterned(false, true)).ok());
    CHECK(toy.add(toyInfo("toy_invariant", "loud"), [](const StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
                  std::vector<Note> v;
                  bar4(v, in, in.startBar, {62, 65, 69, 72}, 90);
                  return v;
              }).ok());
    CHECK(toy.add(toyInfo("toy_follow", "loud"), [](const StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
                  std::vector<Note> v;
                  for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
                      const ChordEvent* ch = in.ctx.chordAt(in.ctx.barTick(b));
                      const int pc = ch ? pcOf(ch->root) : 2;
                      v.push_back({0, in.ctx.barTick(b), in.ctx.beatTicks(b) * 2, 60 + pc, 90});
                  }
                  return v;
              }).ok());
    CHECK(toy.add(toyInfo("toy_deaf", "loud"), [](const StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
                  std::vector<Note> v;
                  for (int b = in.startBar; b < in.startBar + in.bars; ++b) v.push_back({0, in.ctx.barTick(b), in.ctx.beatTicks(b) * 2, 62, 90});
                  return v;
              }).ok());
    const StrategyInput in = catalogFixtureInput(toyInfo("toy_velocity", "loud"));
    CHECK(in.bars >= 4);

    if (part == "ac1") {
        auto r = controlResponse(toy, "toy_velocity", in, "loud", {0.0, 1.0}, {"velocity"});
        CHECK(r.ok());
        CHECK(r.value().settings.size() == 3);
        for (const auto& s : r.value().settings) CHECK(s.ok && s.sameGridAsDefault);
        auto moved = controlResponse(toy, "toy_sneaky", in, "loud", {1.0}, {"velocity"});
        CHECK(moved.ok() && moved.value().settings.back().sameGridAsDefault);  // pitch only: grid ignores pitch
    } else if (part == "ac2") {
        auto r = controlResponse(toy, "toy_velocity", in, "loud", {1.0}, {"velocity"});
        CHECK(r.ok());
        for (const auto& s : r.value().settings) {
            CHECK(s.ok && s.error.empty());
            CHECK(std::find(s.silentBars.begin(), s.silentBars.end(), 2) != s.silentBars.end());
            CHECK(std::find(s.restartBars.begin(), s.restartBars.end(), 3) != s.restartBars.end());
            CHECK(std::find(s.restartBars.begin(), s.restartBars.end(), 4) == s.restartBars.end());
        }
        auto lines = controlResponseLines(r.value());
        CHECK(!lines.empty());
        CHECK(lines.front().find("restart bars 3") != std::string::npos);
        CHECK(lines.front().find("failed") == std::string::npos);
    } else if (part == "ac3") {
        auto sneaky = controlResponse(toy, "toy_sneaky", in, "loud", {0.0, 1.0}, {"velocity"});
        CHECK(sneaky.ok());
        CHECK(sneaky.value().undeclaredEffects == std::set<std::string>{"pitch"});
        auto honest = controlResponse(toy, "toy_velocity", in, "loud", {0.0, 1.0}, {"velocity"});
        CHECK(honest.ok() && honest.value().undeclaredEffects.empty() && honest.value().measuredEffects == std::set<std::string>{"velocity"});
        auto invariant = controlResponse(toy, "toy_invariant", in, "loud", {0.0, 1.0}, {});
        CHECK(invariant.ok() && invariant.value().measuredEffects.empty() && invariant.value().undeclaredEffects.empty());
        auto unknown = controlResponse(toy, "toy_velocity", in, "tempo");
        CHECK(!unknown.ok() && unknown.error().code == "params.unknown");
        // The shared validator: a value outside the contract is refused before anything runs (as chart-morph --params).
        auto outside = controlResponse(toy, "toy_velocity", in, "loud", {5.0});
        CHECK(!outside.ok() && outside.error().code == "params.range");
    } else if (part == "ac4") {
        KeySignature key;
        key.tonic = 0;
        key.scale = "major";
        const std::vector<int> cf{60, 62, 64, 65, 64, 62, 60};
        theory::CounterpointOptions opt;
        RandomStream rng(3);
        auto cp = theory::generateFirstSpecies(cf, key, opt, rng);
        CHECK(cp.ok());
        const auto rep = theory::counterpointRules(cf, cp.value(), key, opt);
        CHECK(rep.hard.size() == 9 && rep.soft.size() == 3);
        CHECK(rep.hardOk);
        for (const auto& [rule, n] : rep.hard) CHECK(n == 0);
        int soft = 0;
        for (const auto& [rule, n] : rep.soft) soft += n;
        CHECK(soft == rep.softViolations);
        theory::CounterpointOptions loose;
        loose.strict = false;
        const auto planted = theory::counterpointRules({60, 60}, {64, 72}, key, loose);
        CHECK(planted.hardOk);
        CHECK(planted.softViolations == 1 && planted.soft.front().first == "big-leap" && planted.soft.front().second == 1);
    } else if (part == "ac5") {
        auto follow = chordResponsiveness(toy, "toy_follow", in, 2);
        CHECK(follow.ok());
        CHECK(follow.value().pitchesChanged);
        CHECK(std::fabs(follow.value().shareB - 1.0) < 1e-9);
        CHECK(follow.value().shareAUnderB < follow.value().shareB);
        auto deaf = chordResponsiveness(toy, "toy_deaf", in, 2);
        CHECK(deaf.ok() && !deaf.value().pitchesChanged);
    } else if (part == "ac6") {
        auto r = controlResponse(toy, "toy_bar3", in, "loud", {0.0, 1.0}, {"pitch"});
        CHECK(r.ok());
        for (const auto& s : r.value().settings) {
            CHECK(s.ok);
            if (s.value == 1.0) CHECK(s.changedBars == std::vector<int>{3});
            else CHECK(s.changedBars.empty());
        }
    } else {
        std::fprintf(stderr, "unknown section %s\n", part.c_str());
        return 2;
    }
    std::printf("control_response_check: OK\n");
    return 0;
}
