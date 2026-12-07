// MG-653 (R6-015) Qt-free check core.r6_energy_response: every catalogue drum engine responds to `energy` over the
// whole range (no dead zone on the grid 0.0, 0.1, ..., 1.0; 0.1 and 0.4 differ; louder with more energy), the default
// energy 0.7 keeps its pinned pre-feature fingerprint, the engines are version 2 with a described velocity response,
// and the opt-in `velocity` parameter scales loudness only. Catalogue fixture song, 4 bars, register 35..81, seed 7.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace {
using namespace mg;
using gen::GeneratorRegistry;
using gen::StrategyInput;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}

const char* const kStyles[] = {"four_on_floor", "breakbeat", "half_time", "rock", "broken_beat", "ambient_pulse"};

// Default-energy fingerprints recorded from the build before MG-653 (T001); the default output must not change.
const std::map<std::string, std::string>& pinnedDefaults() {
    static const std::map<std::string, std::string> m = {
        {"drums_four_on_floor", "789cc96f7eec0f499ba631322fdae561b14024a8826f63e373427a69b3a1c91c"},
        {"drums_breakbeat", "f39a7573f4fcc062b1b580ee7b310e71c2672d0b0a65a2cb816d30a607a03abf"},
        {"drums_half_time", "956e02dd8731562186ea181a8ffb5a075c549d3ac3ccf96f0126bc6184f3f4ba"},
        {"drums_rock", "124282ca7100cdb14201762347ddba143b5f265d629c0ac226b286ec5d8500f0"},
        {"drums_broken_beat", "7351e5813e8dc537bbfc0d873d7c00b2cd303cf7bb94f410cb1e4cfd9aa84434"},
        {"drums_ambient_pulse", "4c4c2bbda355d94426a9ff5badf96d6d62b9e8d7519d07b26522ad405bbeea22"},
    };
    return m;
}

StrategyInput input(std::map<std::string, double> params) {
    StrategyInput in;
    in.ctx = gen::catalogFixtureContext();
    in.role = TrackRole::Drums;
    in.startBar = 0;
    in.bars = 4;
    in.low = 35;
    in.high = 81;
    in.params = std::move(params);
    return in;
}

struct Run { bool ok = false; std::string code; std::vector<Note> notes; };
Run run(const std::string& id, std::map<std::string, double> params) {
    Run r;
    auto out = GeneratorRegistry::builtin().run(id, input(std::move(params)), RandomStream(7));
    r.ok = out.ok();
    if (r.ok) r.notes = out.value();
    else r.code = out.error().code;
    return r;
}
double totalVelocity(const std::vector<Note>& v) {
    double s = 0.0;
    for (const auto& n : v) s += n.velocity;
    return s;
}
double meanVelocity(const std::vector<Note>& v) {
    if (v.empty()) return 0.0;
    double s = 0.0;
    for (const auto& n : v) s += n.velocity;
    return s / static_cast<double>(v.size());
}
std::vector<std::pair<Tick, int>> onsetsAndKeys(const std::vector<Note>& v) {
    std::vector<std::pair<Tick, int>> o;
    for (const auto& n : v) o.push_back({n.start, n.pitch});
    return o;
}
// Drum-track fingerprint of a one-section MGL plan at the given section ENERGY (and optional track PARAMs).
// MG-894: with velocitiesToo false only the pattern (onsets, durations and keys) is fingerprinted.
std::string mglDrums(const char* energy, const std::string& params, bool& ok, bool velocitiesToo = true) {
    const std::string text = std::string("MGL 1\nCOMPOSITION \"Energy\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 4 BARS { TYPE VERSE; ENERGY ") + energy +
                             "; HARMONY main }\nHARMONY main { C | Am | F | G }\nTRACK KIT { ENGINE drums_rock; ROLE DRUMS" + params + " }\n";
    auto p = mgl::parseText(text);
    ok = p.ok();
    if (!ok) return {};
    auto r = mgl::compile(*p.document);
    ok = r.ok();
    if (!ok) {
        for (const auto& d : r.diagnostics) std::printf("mgl: %s %s\n", d.code.c_str(), d.message.c_str());
        return {};
    }
    for (const auto& t : r.composition->tracks)
        if (t.name == "KIT") {
            if (velocitiesToo) return gen::catalogFingerprint(t.notes);
            auto pattern = t.notes;
            for (auto& n : pattern) n.velocity = 90;
            return gen::catalogFingerprint(pattern);
        }
    ok = false;
    return {};
}
}  // namespace

MG_TEST_MAIN(r6_energy_response_check) {
    int pairs = 0, distinctPairs = 0;
    for (const char* style : kStyles) {
        const std::string id = std::string("drums_") + style;
        // US1-AS1/AS2/AS3: grid sweep
        std::vector<std::string> fps;
        std::vector<double> means, totals;
        for (int k = 0; k <= 10; ++k) {
            Run r = run(id, {{"energy", k / 10.0}});
            check(r.ok && !r.notes.empty(), id + " energy run " + std::to_string(k));
            fps.push_back(gen::catalogFingerprint(r.notes));
            means.push_back(meanVelocity(r.notes));
            totals.push_back(totalVelocity(r.notes));
            for (const auto& n : r.notes) check(n.velocity >= 1 && n.velocity <= 127, id + " velocity range");
        }
        for (int k = 0; k < 10; ++k) {
            ++pairs;
            const bool differ = fps[static_cast<std::size_t>(k)] != fps[static_cast<std::size_t>(k) + 1];
            distinctPairs += differ ? 1 : 0;
            check(differ, id + " dead zone between energy " + std::to_string(k) + "/10 and " + std::to_string(k + 1) + "/10");
            check(totals[static_cast<std::size_t>(k) + 1] >= totals[static_cast<std::size_t>(k)], id + " total velocity falls at " + std::to_string(k + 1) + "/10");
        }
        check(fps[1] != fps[4], id + " energy 0.1 and 0.4 identical");
        check(totals[10] > totals[0] && means[10] > means[0], id + " energy 1.0 not louder than 0.0");
        std::printf("%s: mean velocity %.2f at 0.0, %.2f at 0.7, %.2f at 1.0; total velocity %.0f, %.0f, %.0f\n", id.c_str(), means[0], means[7], means[10],
                    totals[0], totals[7], totals[10]);
        // US1-AS4: default unchanged (pinned) and equal to explicit 0.7
        Run def = run(id, {});
        check(def.ok, id + " default run");
        const std::string fpDef = gen::catalogFingerprint(def.notes);
        std::printf("%s default fingerprint %s\n", id.c_str(), fpDef.c_str());
        check(fpDef == pinnedDefaults().at(id), id + " default fingerprint changed");
        check(fpDef == fps[7], id + " explicit energy 0.7 differs from the default");
        // US1-AS5: version and description
        auto info = GeneratorRegistry::builtin().info(id);
        check(info.ok() && info.value().version == 2, id + " version is not 2");
        bool described = false, velocityOptIn = false, velocityDeclared = false;
        if (info.ok())
            for (const auto& p : info.value().params) {
                if (p.name == "energy") described = p.description.find("scales hit velocities continuously") != std::string::npos;
                if (p.name == "velocity") {
                    velocityDeclared = p.min == 0.25 && p.max == 1.5 && p.def == 1.0 && !p.integer;
                    velocityOptIn = p.optIn;
                }
            }
        check(described, id + " energy description lacks the velocity response");
        // US2: velocity parameter
        check(velocityDeclared, id + " velocity parameter not declared 0.25..1.5 default 1");
        check(velocityOptIn, id + " velocity parameter is not opt-in");
        Run soft = run(id, {{"velocity", 0.5}}), loud = run(id, {{"velocity", 1.5}}), one = run(id, {{"velocity", 1.0}});
        check(soft.ok && loud.ok && one.ok, id + " velocity runs");
        check(onsetsAndKeys(soft.notes) == onsetsAndKeys(loud.notes), id + " velocity changed onsets or keys");
        check(meanVelocity(loud.notes) > meanVelocity(soft.notes), id + " velocity 1.5 not louder than 0.5");
        check(gen::catalogFingerprint(one.notes) == fpDef, id + " velocity 1.0 differs from absent");
        // energy_velocity = 0 (set by the full-song engine, which applies its own section dynamics): the threshold-only
        // response of version 1, so 0.1 and 0.4 play the same pattern at the same velocities; opt-in and whole-number.
        Run off1 = run(id, {{"energy", 0.1}, {"energy_velocity", 0}}), off4 = run(id, {{"energy", 0.4}, {"energy_velocity", 0}});
        Run offDef = run(id, {{"energy_velocity", 0}});
        check(off1.ok && off4.ok && offDef.ok, id + " energy_velocity runs");
        check(gen::catalogFingerprint(off1.notes) == gen::catalogFingerprint(off4.notes), id + " energy_velocity 0 is not threshold-only");
        check(gen::catalogFingerprint(offDef.notes) == fpDef, id + " energy_velocity 0 changes the default output");
        bool evDeclared = false;
        if (info.ok())
            for (const auto& p : info.value().params)
                if (p.name == "energy_velocity") evDeclared = p.integer && p.optIn && p.min == 0.0 && p.max == 1.0 && p.def == 1.0;
        check(evDeclared, id + " energy_velocity not declared as an opt-in 0/1 switch defaulting to 1");
        Run bad = run(id, {{"velocity", 3.0}});
        check(!bad.ok && bad.code == "registry.param_range", id + " velocity 3.0 not refused with registry.param_range");
    }
    // MGL: PARAM energy acts continuously; section ENERGY keeps the threshold-only pattern response of the pinned
    // compiled plans unless the track opts in with PARAM energy_velocity = 1 (spec FR-004b). MG-894 (section ENERGY
    // velocity factor): the section ENERGY now also scales the velocities of every note of the section, so 0.1 and 0.4
    // keep the same drum pattern (onsets, durations, keys) and differ in velocity.
    {
        bool a = false, b = false, c = false, d = false, e = false, f = false, g = false, h = false;
        const std::string p1 = mglDrums("0.1", "; PARAM energy = 0.1", a), p4 = mglDrums("0.1", "; PARAM energy = 0.4", b);
        const std::string s1 = mglDrums("0.1", "", c), s4 = mglDrums("0.4", "", d);
        const std::string q1 = mglDrums("0.1", "", g, false), q4 = mglDrums("0.4", "", h, false);
        const std::string o1 = mglDrums("0.1", "; PARAM energy_velocity = 1", e), o4 = mglDrums("0.4", "; PARAM energy_velocity = 1", f);
        check(a && b && c && d && e && f && g && h, "mgl drum plans compile");
        check(p1 != p4, "mgl PARAM energy 0.1 and 0.4 identical");
        check(q1 == q4, "mgl section ENERGY changed the pinned threshold-only drum pattern without opt-in");
        check(s1 != s4, "MG-894: mgl section ENERGY 0.1 and 0.4 still have identical drum velocities");
        check(o1 != o4, "mgl section ENERGY with energy_velocity = 1 still identical at 0.1 and 0.4");
    }
    std::printf("energy grid: %d of %d adjacent pairs differ\n", distinctPairs, pairs);
    check(pairs == 60 && distinctPairs == 60, "60 of 60 adjacent pairs must differ");
    if (failures) {
        std::printf("r6_energy_response_check: %d failures\n", failures);
        return 1;
    }
    std::printf("r6_energy_response_check: OK\n");
    return 0;
}
