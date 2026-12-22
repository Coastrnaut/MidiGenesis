// MG-2949 (rule-8 addition to MG-229, R-IDEA-40404): every canonic and fugal form named by the review is a catalogue
// strategy proved by a named test. The six MG-230 forms are proved by test_canonic_forms; this test holds the coverage
// table, checks every id is registered, and proves the three older forms (canon_at_octave, mirror_canon, crab_canon) by
// relationship oracles written here from their definitions, never from the generator code. Each oracle must fail for the
// other two forms and for planted mutations. Contract: specs/2949-mg-2949-additions-mg-229-eng/contracts/coverage-table.md.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <functional>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;

namespace {

struct CoverageRow { const char* form; const char* id; const char* proof; };
const CoverageRow kCoverage[] = {
    {"canon at the octave", "canon_at_octave", "test_canon_coverage"},
    {"canon by inversion", "mirror_canon", "test_canon_coverage"},
    {"crab canon", "crab_canon", "test_canon_coverage"},
    {"delayed unison", "cnf_delayed_canon", "test_canonic_forms"},
    {"canon at an interval", "cnf_interval_canon", "test_canonic_forms"},
    {"diminution canon", "cnf_diminution_canon", "test_canonic_forms"},
    {"augmentation canon", "cnf_augmentation_canon", "test_canonic_forms"},
    {"stretto", "cnf_stretto", "test_canonic_forms"},
    {"fugal exposition", "cnf_fugal_exposition", "test_canonic_forms"},
};
const std::vector<std::string> kOlder = {"canon_at_octave", "mirror_canon", "crab_canon"};

using Key = std::tuple<Tick, Tick, int>;  // start, duration, pitch (velocity is not part of the relationship)
Key keyOf(const Note& n) { return {n.start, n.duration, n.pitch}; }

Tick spanStart(const StrategyInput& in) { return in.ctx.barTick(in.startBar); }
Tick spanEnd(const StrategyInput& in) { return in.ctx.barTick(in.startBar + in.bars); }

// The four valid inputs of MG-230 (test_canonic_forms validInputs).
StrategyInput mk(Context c, int low, int high) {
    StrategyInput in;
    in.ctx = std::move(c);
    in.role = TrackRole::Piano;
    in.startBar = 0;
    in.bars = 8;
    in.low = low;
    in.high = high;
    return in;
}
std::vector<NamedInput> inputs() {
    return {{"fixture_dminor_4_4", mk(catalogFixtureContext(), 48, 84)},
            {"emajor_3_4", mk(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}), 50, 86)},
            {"dminor_6_8", mk(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}), 45, 81)},
            {"gmajor_no_harmony", mk(makeContext(7, "major", 4, 4, {}), 48, 84)}};
}

// Candidate follower images of a leader note (more than one only for a mirror pitch tie). Empty: no follower expected.
using Images = std::function<std::vector<Key>(const StrategyInput&, const Note& leader, int axis)>;

std::vector<int> nearestKeyPitches(const StrategyInput& in, int q) {
    if (inScale(in, q)) return {q};
    for (int d = 1; d < 12; ++d) {
        std::vector<int> v;
        if (inScale(in, q - d)) v.push_back(q - d);
        if (inScale(in, q + d)) v.push_back(q + d);
        if (!v.empty()) return v;
    }
    return {};
}

std::vector<Key> shifted(const StrategyInput& in, const Note& n, Tick delay, const std::vector<int>& pitches) {
    const Tick s = n.start + delay, end = spanEnd(in);
    if (s >= end) return {};
    std::vector<Key> out;
    for (int p : pitches) out.push_back({s, n.duration, p});
    if (s + n.duration > end)  // the run may cut a follower to the span end
        for (int p : pitches) out.push_back({s, end - s, p});
    return out;
}

const Images kOctave = [](const StrategyInput& in, const Note& n, int) {
    return shifted(in, n, in.ctx.timeMap.ticksPerBar(in.startBar), {n.pitch - 12});
};
const Images kMirror = [](const StrategyInput& in, const Note& n, int axis) {
    return shifted(in, n, 2 * in.ctx.beatTicks(in.startBar), nearestKeyPitches(in, 2 * axis - n.pitch));
};

// Forward canons: in onset order every note not yet taken is a leader and takes one of its images from the rest.
std::string forwardOracle(const StrategyInput& in, std::vector<Note> notes, const Images& images) {
    if (notes.empty()) return "no notes";
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return keyOf(a) < keyOf(b); });
    const int axis = notes.front().pitch;
    std::vector<bool> taken(notes.size(), false);
    int pairs = 0;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        if (taken[i]) continue;
        taken[i] = true;
        const auto want = images(in, notes[i], axis);
        if (want.empty()) continue;  // the image would start at or after the span end
        bool found = false;
        for (std::size_t j = i + 1; j < notes.size() && !found; ++j)
            if (!taken[j] && std::find(want.begin(), want.end(), keyOf(notes[j])) != want.end()) taken[j] = found = true;
        if (!found) return "note at tick " + std::to_string(notes[i].start) + " pitch " + std::to_string(notes[i].pitch) + " has no follower";
        ++pairs;
    }
    return pairs > 0 ? std::string() : "no leader/follower pair";
}

// Crab canon: every note pairs with a distinct note that is its exact retrograde over the span.
std::string crabOracle(const StrategyInput& in, std::vector<Note> notes) {
    if (notes.empty()) return "no notes";
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return keyOf(a) < keyOf(b); });
    const Tick a = spanStart(in), b = spanEnd(in);
    std::vector<bool> taken(notes.size(), false);
    for (std::size_t i = 0; i < notes.size(); ++i) {
        if (taken[i]) continue;
        taken[i] = true;
        const Key want{a + (b - notes[i].end()), notes[i].duration, notes[i].pitch};
        bool found = false;
        for (std::size_t j = 0; j < notes.size() && !found; ++j)
            if (!taken[j] && keyOf(notes[j]) == want) taken[j] = found = true;
        if (!found) return "note at tick " + std::to_string(notes[i].start) + " has no retrograde";
    }
    return {};
}

std::string oracle(const std::string& form, const StrategyInput& in, const std::vector<Note>& notes) {
    if (form == "canon_at_octave") return forwardOracle(in, notes, kOctave);
    if (form == "mirror_canon") return forwardOracle(in, notes, kMirror);
    return crabOracle(in, notes);
}

std::map<std::tuple<std::string, std::string, std::uint64_t>, std::vector<Note>>& cache() {
    static std::map<std::tuple<std::string, std::string, std::uint64_t>, std::vector<Note>> c;
    return c;
}
const std::vector<Note>& notesOf(const std::string& id, const NamedInput& ni, std::uint64_t seed) {
    auto key = std::make_tuple(id, ni.name, seed);
    auto it = cache().find(key);
    if (it == cache().end()) it = cache().emplace(key, run(id, ni.in, seed)).first;
    return it->second;
}

}  // namespace

class TestCanonCoverage : public QObject {
    Q_OBJECT
private slots:
    // US1, FR-001: the nine forms of AC-1 are registered canon strategies that give notes.
    void coverageTable() {
        const auto& reg = GeneratorRegistry::builtin();
        int rows = 0;
        for (const auto& row : kCoverage) {
            auto info = reg.info(row.id);
            QVERIFY2(info.ok(), (std::string(row.form) + ": " + row.id + " is not registered").c_str());
            QCOMPARE(info.value().category, std::string("canon"));
            auto r = reg.run(row.id, catalogFixtureInput(info.value()), RandomStream(kCatalogFixtureSeed));
            QVERIFY2(r.ok() && !r.value().empty(), (std::string(row.id) + " gives no notes").c_str());
            QVERIFY(std::string(row.proof) == "test_canon_coverage" || std::string(row.proof) == "test_canonic_forms");
            ++rows;
        }
        QCOMPARE(rows, 9);
    }

    // US2, FR-002..FR-005: each older form satisfies its own oracle on 5 seeds x 4 contexts.
    void ownOraclesHold() {
        int runs = 0;
        for (const auto& form : kOlder)
            for (const auto& ni : inputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++runs) {
                    const auto& notes = notesOf(form, ni, seed);
                    const std::string tag = form + " @ " + ni.name + " seed " + std::to_string(seed);
                    QVERIFY2(!notes.empty(), (tag + ": no notes").c_str());
                    const std::string why = oracle(form, ni.in, notes);
                    QVERIFY2(why.empty(), (tag + ": " + why).c_str());
                }
        QCOMPARE(runs, 60);
    }

    // US3, FR-005: each oracle fails for the other two forms on at least one run.
    void oraclesSeparateTheForms() {
        for (const auto& form : kOlder)
            for (const auto& other : kOlder) {
                if (form == other) continue;
                int holds = 0, total = 0;
                for (const auto& ni : inputs())
                    for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += oracle(form, ni.in, notesOf(other, ni, seed)).empty() ? 1 : 0;
                QVERIFY2(holds < total, (form + " oracle also holds for every run of " + other).c_str());
            }
    }

    // US3, FR-005: planted mutations (the last note moved by a semitone; the last note removed) fail every time.
    void plantedMutationsFail() {
        int planted = 0;
        for (const auto& form : kOlder)
            for (const auto& ni : inputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    auto notes = notesOf(form, ni, seed);
                    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return keyOf(a) < keyOf(b); });
                    if (notes.size() < 2) continue;
                    // The mutation is planted on a follower: the latest note (in onset order) whose removal breaks the
                    // oracle. An earlier such note can be a leader, and a mirror leader moved by a semitone may still snap
                    // to the same image in the key, so planting on it would not test the pairing.
                    auto moved = notes;
                    std::size_t at = moved.size();
                    for (std::size_t i = moved.size(); i-- > 1;) {
                        auto probe = notes;
                        probe.erase(probe.begin() + static_cast<std::ptrdiff_t>(i));
                        if (!oracle(form, ni.in, probe).empty()) {
                            at = i;
                            break;
                        }
                    }
                    QVERIFY2(at != moved.size(), (form + " @ " + ni.name + ": no follower to plant on").c_str());
                    moved[at].pitch += 1;
                    QVERIFY2(!oracle(form, ni.in, moved).empty(), (form + " @ " + ni.name + ": a moved follower passes").c_str());
                    auto removed = notes;
                    removed.erase(removed.begin() + static_cast<std::ptrdiff_t>(at));
                    QVERIFY2(!oracle(form, ni.in, removed).empty(), (form + " @ " + ni.name + ": a removed follower passes").c_str());
                    planted += 2;
                }
        QCOMPARE(planted, 120);
    }

    // FR-007: the 118 baseline fingerprints are unchanged.
    void baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }
};

MG_QTEST_GUILESS_MAIN(test_canon_coverage, TestCanonCoverage)
#include "test_canon_coverage.moc"
