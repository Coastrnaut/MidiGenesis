// MG-233 acceptance: six percussion-composition strategies. The kit map is compared with a GM percussion table written
// here independently (no claim of verification against the GM1 document; see research.md), every hit must use a key
// from its strategy's documented set on the step grid, each strategy's structural property is read from the notes and
// must fail for the other strategies and for existing drum strategies, and a Drums track lands on channel 10.
// Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/score.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/generators/percussion_composition.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace pc = mg::gen::perc;

namespace {

const std::vector<std::string> kIds = {"pc_call_response", "pc_tom_fill", "pc_brush_accents", "pc_breakbeat_variation",
                                       "pc_ostinato_development", "pc_phrase_boundary_fills"};
const std::vector<std::string> kExisting = {"drums_breakbeat", "drums_rock", "euclid_drum_layers"};

// Independently written GM percussion keys (GM1 percussion map as widely published).
const std::vector<std::pair<std::string, int>> kGmTable = {
    {"kick", 36},          {"side stick", 37},   {"snare", 38},          {"low floor tom", 41}, {"closed hi-hat", 42},
    {"high floor tom", 43}, {"pedal hi-hat", 44}, {"low tom", 45},        {"open hi-hat", 46},   {"low-mid tom", 47},
    {"hi-mid tom", 48},    {"crash", 49},        {"high tom", 50},       {"ride", 51},          {"cowbell", 56},
    {"high wood block", 76}, {"low wood block", 77}};
const std::set<int> kToms = {41, 43, 45, 47, 48, 50};
int height(int key) { const int order[] = {41, 43, 45, 47, 48, 50}; for (int i = 0; i < 6; ++i) if (order[i] == key) return i + 1; return 0; }

const std::map<std::string, std::set<int>> kKeySets = {
    {"pc_call_response", {36, 38, 42, 41, 50, 47}},
    {"pc_tom_fill", {36, 38, 42, 49, 50, 48, 47, 45, 43, 41}},
    {"pc_brush_accents", {38, 44, 51}},
    {"pc_breakbeat_variation", {36, 38, 42, 46}},
    {"pc_ostinato_development", {76, 77, 56, 36, 38, 42}},
    {"pc_phrase_boundary_fills", {36, 38, 42, 49, 50, 48, 47, 45, 43, 41}}};

Tick beatOf(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar); }
int beatsPerBar(const StrategyInput& in) { return in.ctx.timeMap.meterAtBar(in.startBar).numerator; }
Tick stepOf(const StrategyInput& in) { return beatOf(in) / (beatsPerBar(in) == 6 ? 2 : 4); }
Tick barLen(const StrategyInput& in) { return in.ctx.barTick(in.startBar + 1) - in.ctx.barTick(in.startBar); }
int stepsPerBar(const StrategyInput& in) { return static_cast<int>(barLen(in) / stepOf(in)); }
int stepsPerBeat(const StrategyInput& in) { return static_cast<int>(beatOf(in) / stepOf(in)); }

// bar -> (step, key) -> velocity; off-grid notes make the reading fail.
using Bar = std::map<std::pair<int, int>, int>;
struct Reading { bool onGrid = true; std::vector<Bar> bars; };
Reading readHits(const StrategyInput& in, const std::vector<Note>& notes) {
    Reading r;
    r.bars.resize(static_cast<std::size_t>(in.bars));
    Tick t0 = in.ctx.barTick(in.startBar), st = stepOf(in);
    int N = stepsPerBar(in);
    for (const auto& n : notes) {
        if ((n.start - t0) % st != 0 || n.start < t0) { r.onGrid = false; continue; }
        int g = static_cast<int>((n.start - t0) / st), b = g / N;
        if (b >= in.bars) { r.onGrid = false; continue; }
        r.bars[static_cast<std::size_t>(b)][{g % N, n.pitch}] = n.velocity;
    }
    return r;
}
std::set<int> keysIn(const Bar& b) { std::set<int> s; for (const auto& [k, v] : b) s.insert(k.second); return s; }
std::set<std::pair<int, int>> hitSet(const Bar& b) { std::set<std::pair<int, int>> s; for (const auto& [k, v] : b) s.insert(k); return s; }

using Prop = std::function<bool(const StrategyInput&, const Reading&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["pc_call_response"] = [](const StrategyInput& in, const Reading& r) {
        if (!r.onGrid) return false;
        int N = stepsPerBar(in), spb = stepsPerBeat(in);
        auto strip = [](const Bar& b) { std::multiset<int> steps; std::set<int> keys; for (const auto& [k, v] : b) if (k.second != 42) { steps.insert(k.first); keys.insert(k.second); } return std::make_pair(steps, keys); };
        for (int b = 0; b < in.bars; ++b) {  // hi-hat on every beat, only there
            std::set<int> hats;
            for (const auto& [k, v] : r.bars[static_cast<std::size_t>(b)]) if (k.second == 42) hats.insert(k.first);
            std::set<int> want; for (int s = 0; s < N; s += spb) want.insert(s);
            if (hats != want) return false;
        }
        for (int b = 0; b < in.bars; b += 2) {
            auto [cs, ck] = strip(r.bars[static_cast<std::size_t>(b)]);
            if (cs.size() < 4 || cs.size() > 7 || !r.bars[static_cast<std::size_t>(b)].count({0, 36})) return false;
            for (int k : ck) if (k != 36 && k != 38) return false;
            if (b + 1 >= in.bars) continue;
            auto [rs, rk] = strip(r.bars[static_cast<std::size_t>(b + 1)]);
            if (rs != cs) return false;
            for (int k : rk) if (!kToms.count(k)) return false;
        }
        return in.bars >= 2;
    };
    m["pc_tom_fill"] = [](const StrategyInput& in, const Reading& r) {
        if (!r.onGrid) return false;
        int N = stepsPerBar(in);
        for (int b = 0; b < in.bars; ++b) {
            const auto& bar = r.bars[static_cast<std::size_t>(b)];
            std::vector<int> run(static_cast<std::size_t>(N), 0);
            for (const auto& [k, v] : bar) {
                if (k.first < N / 2) continue;
                if (!kToms.count(k.second) || run[static_cast<std::size_t>(k.first)]) return false;
                run[static_cast<std::size_t>(k.first)] = k.second;
            }
            std::set<int> toms;
            for (int s = N / 2; s < N; ++s) {
                int key = run[static_cast<std::size_t>(s)];
                if (!key) return false;
                if (s > N / 2 && height(key) > height(run[static_cast<std::size_t>(s - 1)])) return false;
                toms.insert(key);
            }
            if (toms.size() < 3) return false;
            if ((b >= 1) != (bar.count({0, 49}) == 1)) return false;
        }
        return true;
    };
    m["pc_brush_accents"] = [](const StrategyInput& in, const Reading& r) {
        if (!r.onGrid) return false;
        int N = stepsPerBar(in), spb = stepsPerBeat(in);
        for (const auto& bar : r.bars) {
            for (int k : keysIn(bar)) if (k != 38 && k != 44 && k != 51) return false;
            for (int beat = 0; beat * spb < N; ++beat) {
                int s0 = beat * spb;
                if (!bar.count({s0, 51})) return false;
                bool accent = beat % 2 == 1;
                if (accent != (bar.count({s0, 44}) == 1)) return false;
                int prev = -1;
                for (int s = s0; s < s0 + spb; ++s) {
                    auto it = bar.find({s, 38});
                    if (it == bar.end()) return false;
                    if (accent && s == s0) { if (it->second < 90) return false; continue; }
                    if (it->second > 50 || it->second <= prev) return false;
                    prev = it->second;
                }
            }
        }
        return true;
    };
    m["pc_breakbeat_variation"] = [](const StrategyInput& in, const Reading& r) {
        if (!r.onGrid) return false;
        int N = stepsPerBar(in);
        std::set<std::pair<int, int>> base = {{0, 36}, {3 * N / 8, 36}, {5 * N / 8, 36}, {N / 4, 38}, {3 * N / 4, 38}};
        for (int s = 0; s < N; s += 2) base.insert({s, 42});
        std::set<std::pair<int, int>> prev;
        for (int b = 0; b < in.bars; ++b) {
            auto cur = hitSet(r.bars[static_cast<std::size_t>(b)]);
            std::vector<std::pair<int, int>> diff;
            std::set_symmetric_difference(cur.begin(), cur.end(), base.begin(), base.end(), std::back_inserter(diff));
            if (b % 4 == 0 ? !diff.empty() : (diff.empty() || diff.size() > 4)) return false;
            if (b > 0 && cur == prev) return false;
            for (const auto& [k, v] : r.bars[static_cast<std::size_t>(b)])  // FR-006: ghost snares on odd steps at 30-40
                if (k.second == 38 && k.first % 2 == 1 && !base.count(k) && (v < 30 || v > 40)) return false;
            prev = cur;
        }
        return in.bars >= 2;
    };
    m["pc_ostinato_development"] = [](const StrategyInput& in, const Reading& r) {
        if (!r.onGrid || in.bars < 4) return false;
        const std::set<int> ost = {56, 76, 77};
        auto ostOf = [&](const Bar& b) { std::set<std::pair<int, int>> s; for (const auto& [k, v] : b) if (ost.count(k.second)) s.insert(k); return s; };
        auto first = ostOf(r.bars[0]);
        if (first.size() < 3 || keysIn(r.bars[0]) != [&] { std::set<int> k; for (auto& x : first) k.insert(x.second); return k; }()) return false;
        std::size_t prevCount = 0;
        for (const auto& bar : r.bars) {
            if (ostOf(bar) != first) return false;
            std::size_t c = keysIn(bar).size();
            if (c < prevCount) return false;
            prevCount = c;
        }
        return keysIn(r.bars.back()).size() >= keysIn(r.bars.front()).size() + 2;
    };
    m["pc_phrase_boundary_fills"] = [](const StrategyInput& in, const Reading& r) {
        if (!r.onGrid) return false;
        int N = stepsPerBar(in), L = in.bars >= 4 ? 4 : 2;
        const std::set<int> fill = {38, 41, 43, 45, 47, 48, 50};
        for (int b = 0; b < in.bars; ++b) {
            const auto& bar = r.bars[static_cast<std::size_t>(b)];
            bool final = (b + 1) % L == 0 || b == in.bars - 1;
            bool hasTom = false;
            for (int k : keysIn(bar)) hasTom = hasTom || kToms.count(k);
            if (hasTom && !final) return false;
            bool crash = false;
            for (const auto& [k, v] : bar) if (k.second == 49) { if (k.first != 0) return false; crash = true; }
            if (crash != (b % L == 0 && b >= 1)) return false;
            if (!final) continue;
            std::set<int> used;
            for (int s = N / 2; s < N; ++s) {
                bool any = false;
                for (int k : fill) if (bar.count({s, k})) { any = true; used.insert(k); }
                if (!any) return false;
            }
            if (used.size() < 2) return false;
            int prevVel = 0;  // FR-008: rising fill velocity
            for (int s = N / 2; s < N; ++s)
                for (int k : fill) if (auto it = bar.find({s, k}); it != bar.end()) { if (it->second < prevVel) return false; prevVel = it->second; }
        }
        return true;
    };
    return m;
}

StrategyInput mkInput(Context c, int low = 27, int high = 87, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Drums; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext())},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}))},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}))},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}))}};
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestPercussionComposition : public QObject {
    Q_OBJECT
private slots:
    void kitMapMatchesIndependentGmTable();
    void registryContracts();
    void keysAndGridPerStrategy();
    void drumsTrackUsesChannelTen();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }
};

void TestPercussionComposition::kitMapMatchesIndependentGmTable() {
    const auto& kit = pc::kitMap();
    QCOMPARE(kit.size(), kGmTable.size());
    for (std::size_t i = 0; i < kit.size(); ++i) {
        QCOMPARE(kit[i].name, kGmTable[i].first);
        QCOMPARE(kit[i].key, kGmTable[i].second);
        QCOMPARE(kit[i].tomHeight, height(kit[i].key));
        QVERIFY(kit[i].key >= pc::kLowestKey && kit[i].key <= pc::kHighestKey);
    }
    auto key = [&](const std::string& n) { for (const auto& e : kit) if (e.name == n) return e.key; return -1; };
    QCOMPARE(key("kick"), gm::Kick);       QCOMPARE(key("snare"), gm::Snare);       QCOMPARE(key("closed hi-hat"), gm::ClosedHat);
    QCOMPARE(key("pedal hi-hat"), gm::PedalHat); QCOMPARE(key("open hi-hat"), gm::OpenHat); QCOMPARE(key("low tom"), gm::LowTom);
    QCOMPARE(key("low-mid tom"), gm::MidTom); QCOMPARE(key("high tom"), gm::HighTom); QCOMPARE(key("crash"), gm::Crash);
    QCOMPARE(key("ride"), gm::Ride);
}

void TestPercussionComposition::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("drums"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Drums);
        QVERIFY(info.value().provenance.find("original") != std::string::npos);
    }
}

void TestPercussionComposition::keysAndGridPerStrategy() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                std::string tag = id + " @ " + ni.name + " seed " + std::to_string(seed);
                auto notes = run(id, ni.in, seed);
                QVERIFY2(!notes.empty(), tag.c_str());
                Tick st = stepOf(ni.in), t0 = ni.in.ctx.barTick(0), t1 = ni.in.ctx.barTick(ni.in.bars);
                std::set<std::pair<Tick, int>> seen;
                for (const auto& n : notes) {
                    QVERIFY2(kKeySets.at(id).count(n.pitch), (tag + ": key " + std::to_string(n.pitch)).c_str());
                    QVERIFY2(n.pitch >= 35 && n.pitch <= 81, tag.c_str());
                    QVERIFY2((n.start - t0) % st == 0 && n.start >= t0 && n.end() <= t1, tag.c_str());
                    QVERIFY2(n.duration == st / 2 && n.velocity >= 1 && n.velocity <= 127, tag.c_str());
                    QVERIFY2(seen.insert({n.start, n.pitch}).second, (tag + ": duplicate hit").c_str());
                }
            }
}

void TestPercussionComposition::drumsTrackUsesChannelTen() {
    QCOMPARE(kPercussionChannel, 9);
    for (const auto& id : kIds) {
        Composition c;
        Track t;
        t.role = GeneratorRegistry::builtin().info(id).value().roles.front();
        t.channel = 0;
        t.notes = run(id, validInputs().front().in, 1);
        c.tracks.push_back(t);
        QVERIFY(assignChannels(c).ok());
        QCOMPARE(c.tracks[0].channel, kPercussionChannel);
    }
}

void TestPercussionComposition::propertiesHoldAcrossSeedsAndContexts() {
    auto props = properties();
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto notes = run(id, ni.in, seed);
                QVERIFY2(props.at(id)(ni.in, readHits(ni.in, notes)), (id + " property fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                QCOMPARE(run(id, ni.in, seed), notes);
                fps.insert(catalogFingerprint(notes));
            }
            QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
}

void TestPercussionComposition::propertyMatrixSeparatesStrategies() {
    auto props = properties();
    std::vector<std::string> others = kIds;
    others.insert(others.end(), kExisting.begin(), kExisting.end());
    for (const auto& id : kIds)
        for (const auto& o : others) {
            if (o == id) continue;
            int holds = 0, total = 0;
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += props.at(id)(ni.in, readHits(ni.in, run(o, ni.in, seed))) ? 1 : 0;
            QVERIFY2(holds < total, (id + " property also holds for " + o).c_str());
        }
}

void TestPercussionComposition::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 27, 87, 1)), std::string("percussion.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91)), std::string("percussion.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 27, 87, 2)), std::string("ok"));
    }
    RandomStream rng(1);
    auto u = pc::percussionHits("pc_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "percussion.unknown_strategy");
}

void TestPercussionComposition::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(pc::percussionHits(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

MG_QTEST_GUILESS_MAIN(test_percussion_composition, TestPercussionComposition)
#include "test_percussion_composition.moc"
