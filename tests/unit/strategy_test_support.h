#pragma once
// Shared, independent test helpers for the round-2 strategy features (MG-222..MG-225): contexts in several
// keys/meters, rule checks written separately from the generator code, and the frozen 118-strategy baseline.
#include <QtTest>

#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/math.h"

namespace mgtest {

using namespace mg;
using namespace mg::gen;

inline Context makeContext(int tonic, const std::string& scale, int num, int den, const std::vector<std::string>& prog, int bars = 8) {
    Context c;
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(0, num, den);
    c.key = {tonic, scale};
    for (int b = 0; b < bars && !prog.empty(); ++b) {
        auto ch = theory::romanToChord(prog[static_cast<std::size_t>(b) % prog.size()], c.key).value();
        ChordEvent e;
        e.start = c.timeMap.barToTick(b);
        e.duration = c.timeMap.ticksPerBar(b);
        e.roman = prog[static_cast<std::size_t>(b) % prog.size()];
        e.symbol = ch.symbol(true);
        e.root = ch.root;
        e.pitchClasses = ch.pitchClasses();
        c.chords.push_back(e);
    }
    return c;
}

struct NamedInput { std::string name; StrategyInput in; };

// Fixture (D minor 4/4), E major 3/4, D minor 6/8, a narrow register and a context without harmony.
// The narrow register is 60-72 (one octave) because it must hold a D-minor tonic; 64-72 contains none.
inline std::vector<NamedInput> standardInputs() {
    std::vector<NamedInput> v;
    auto mk = [](Context c, int low, int high) { StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Lead; in.startBar = 0; in.bars = 8; in.low = low; in.high = high; return in; };
    v.push_back({"fixture_dminor_4_4", mk(catalogFixtureContext(), 60, 91)});
    v.push_back({"emajor_3_4", mk(makeContext(4, "major", 3, 4, {"I", "IV", "V", "I"}), 60, 88)});
    v.push_back({"dminor_6_8", mk(makeContext(2, "minor", 6, 8, {"i", "VI", "III", "VII"}), 60, 88)});
    v.push_back({"narrow_60_72", mk(catalogFixtureContext(), 60, 72)});
    v.push_back({"gmajor_no_harmony", mk(makeContext(7, "major", 4, 4, {}), 55, 84)});
    return v;
}

inline bool inScale(const StrategyInput& in, int pitch) { return theory::inScale(pitch, in.ctx.key.tonic, in.ctx.scale()); }

// Chord pitch classes at t; tonic triad of the key when the context has no harmony.
inline std::vector<int> chordPcs(const StrategyInput& in, Tick t) {
    if (const ChordEvent* ch = in.ctx.chordAt(t)) return ch->pitchClasses;
    auto s = in.ctx.scale();
    std::vector<int> v;
    for (int d : {0, 2, 4}) v.push_back(theory::pc(in.ctx.key.tonic + s.intervals[static_cast<std::size_t>(d) % s.intervals.size()]));
    return v;
}
inline bool chordTone(const StrategyInput& in, Tick t, int pitch) {
    for (int p : chordPcs(in, t)) if (theory::pc(pitch) == p) return true;
    return false;
}

// Strong beat: bar downbeat; plus beat 3 of four-beat bars and beat 4 of six-beat (compound) bars.
inline bool strongAt(const StrategyInput& in, Tick t) {
    auto bp = in.ctx.timeMap.tickToBar(t);
    Tick beat = in.ctx.timeMap.ticksPerBeat(bp.bar);
    if (bp.tickInBar % beat != 0) return false;
    auto m = in.ctx.timeMap.meterAtBar(bp.bar);
    Tick k = bp.tickInBar / beat;
    return k == 0 || (m.numerator == 4 && k == 2) || (m.numerator == 6 && k == 3);
}

inline int barOf(const StrategyInput& in, Tick t) { return in.ctx.timeMap.tickToBar(t).bar; }

// Generic validity: inside span, inside register, diatonic, monophonic, positive durations.
inline std::string basicViolations(const StrategyInput& in, const std::vector<Note>& notes) {
    if (notes.empty()) return "no notes";
    Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
    Tick prevEnd = t0;
    for (const auto& n : notes) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if (!inScale(in, n.pitch)) return "non-diatonic " + std::to_string(n.pitch);
        if (n.start < prevEnd) return "overlap at " + std::to_string(n.start);
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        prevEnd = n.end();
    }
    return {};
}

inline std::vector<Note> run(const std::string& id, StrategyInput in, std::uint64_t seed, std::map<std::string, double> params = {}) {
    in.params = std::move(params);
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(seed));
    if (!r) { qWarning("%s: %s", id.c_str(), r.error().message.c_str()); return {}; }
    return r.value();
}

inline std::vector<int> intervals(const std::vector<Note>& n) {
    std::vector<int> v;
    for (std::size_t i = 1; i < n.size(); ++i) v.push_back(n[i].pitch - n[i - 1].pitch);
    return v;
}

inline std::string fixturePath(const std::string& rel) { return std::string(MG_FIXTURE_DIR) + "/" + rel; }

// The 118 baseline strategies frozen before round 2 (tests/fixtures/catalog_baseline_118.json) keep their IDs
// and exact fingerprints.
inline void verifyBaselineFingerprints() {
    std::ifstream f(fixturePath("catalog_baseline_118.json"), std::ios::binary);
    QVERIFY2(f.good(), "frozen baseline fixture missing");
    std::stringstream ss; ss << f.rdbuf();
    auto j = Json::parse(ss.str());
    QVERIFY(j.ok());
    QCOMPARE(j.value()["count"].asInt(), std::int64_t(118));
    const auto& fx = j.value()["fixtures"];
    QCOMPARE(fx.size(), std::size_t(118));
    const auto& reg = GeneratorRegistry::builtin();
    int checked = 0;
    for (const auto& s : reg.list(true)) {
        if (!fx.contains(s.id)) continue;
        auto out = reg.run(s.id, catalogFixtureInput(s), RandomStream(kCatalogFixtureSeed));
        QVERIFY2(out.ok(), s.id.c_str());
        const std::string got = catalogFingerprint(out.value());
        QVERIFY2(fx[s.id]["sha256"].asString() == got, (s.id + " baseline fingerprint changed (now " + got + ")").c_str());
        // MG-653 (R6-015): the six drum engines are version 2 (energy now scales velocities; outputs at non-default
        // energies changed) while their default-parameter fingerprints above stay frozen.
        // MG-1108 (FB-028): ambient_texture is version 2 (the swell third follows chord and mode); its fixture context
        // is minor, so its fingerprint was regenerated with the version change (listed in specs/1108-.../tasks.md).
        // MG-3487: the arp_* strategies are version 2 (without a chord they take the third of the key); the fixture context has
        // chords, so their fingerprints did not change.
        const bool v2 = s.id.rfind("drums_", 0) == 0 || s.id == "ambient_texture" || s.id.rfind("arp_", 0) == 0;
        QCOMPARE(s.version, v2 ? 2 : 1);
        ++checked;
    }
    QCOMPARE(checked, 118);
}

}  // namespace mgtest
