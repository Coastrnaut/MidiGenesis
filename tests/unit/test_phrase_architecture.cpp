// MG-224 acceptance: eight phrase structures with plan-table, phrase-length and cadence tests, material
// relations, a predicate matrix against each other and the existing phrase-pair strategies, error paths and
// baseline preservation. Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QtTest>

#include <functional>
#include <map>
#include <set>

#include "midigenesis/generators/phrase_architecture.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace ph = mg::gen::phrase;
using F = ph::Function;
using C = ph::Cadence;

namespace {

struct Expected {
    ph::Structure s;
    std::string id;
    std::function<int(int)> total;
    std::function<std::vector<std::tuple<int, int, C>>(int)> phrases;  // start, bars, cadence
    std::function<std::vector<std::tuple<int, C, bool>>(int)> cadences;  // bar, type, elided
    std::function<std::vector<F>(int)> functions;
};

std::vector<Expected> table() {
    using P = std::vector<std::tuple<int, int, C>>;
    using K = std::vector<std::tuple<int, C, bool>>;
    return {
        {ph::Structure::Sentence, "phrase_sentence", [](int u) { return 4 * u; }, [](int u) { return P{{0, 4 * u, C::Authentic}}; },
         [](int u) { return K{{4 * u - 1, C::Authentic, false}}; }, [](int) { return std::vector<F>{F::BasicIdea, F::Repetition, F::Continuation, F::Cadential}; }},
        {ph::Structure::ContrastingPeriod, "phrase_contrasting_period", [](int u) { return 4 * u; },
         [](int u) { return P{{0, 2 * u, C::Half}, {2 * u, 2 * u, C::Authentic}}; },
         [](int u) { return K{{2 * u - 1, C::Half, false}, {4 * u - 1, C::Authentic, false}}; },
         [](int) { return std::vector<F>{F::BasicIdea, F::ContrastingIdea, F::NewIdea, F::Cadential}; }},
        {ph::Structure::CompoundPeriod, "phrase_compound_period", [](int u) { return 8 * u; },
         [](int u) { return P{{0, 4 * u, C::Half}, {4 * u, 4 * u, C::Authentic}}; },
         [](int u) { return K{{4 * u - 1, C::Half, false}, {8 * u - 1, C::Authentic, false}}; },
         [](int) { return std::vector<F>{F::BasicIdea, F::Repetition, F::Continuation, F::Cadential, F::BasicIdea, F::Repetition, F::Continuation, F::Cadential}; }},
        {ph::Structure::RoundedPhrase, "phrase_rounded", [](int u) { return 3 * u; }, [](int u) { return P{{0, 3 * u, C::Authentic}}; },
         [](int u) { return K{{2 * u - 1, C::Half, false}, {3 * u - 1, C::Authentic, false}}; },
         [](int) { return std::vector<F>{F::BasicIdea, F::ContrastingIdea, F::Return}; }},
        {ph::Structure::SequenceToCadence, "phrase_sequence_to_cadence", [](int u) { return 4 * u; }, [](int u) { return P{{0, 4 * u, C::Authentic}}; },
         [](int u) { return K{{4 * u - 1, C::Authentic, false}}; }, [](int) { return std::vector<F>{F::BasicIdea, F::Sequence, F::Sequence, F::Cadential}; }},
        {ph::Structure::AntecedentExpansion, "phrase_antecedent_expansion", [](int u) { return 5 * u; },
         [](int u) { return P{{0, 3 * u, C::Half}, {3 * u, 2 * u, C::Authentic}}; },
         [](int u) { return K{{3 * u - 1, C::Half, false}, {5 * u - 1, C::Authentic, false}}; },
         [](int) { return std::vector<F>{F::BasicIdea, F::ContrastingIdea, F::Extension, F::BasicIdea, F::Cadential}; }},
        {ph::Structure::Elision, "phrase_elision", [](int u) { return 4 * u - 1; },
         [](int u) { return P{{0, 2 * u, C::Authentic}, {2 * u - 1, 2 * u, C::Authentic}}; },
         [](int u) { return K{{2 * u - 1, C::Authentic, true}, {4 * u - 2, C::Authentic, false}}; },
         [](int u) { return u >= 2 ? std::vector<F>{F::BasicIdea, F::Cadential, F::BasicIdea, F::Cadential} : std::vector<F>{F::BasicIdea, F::BasicIdea, F::Cadential}; }},
        {ph::Structure::Truncation, "phrase_truncation", [](int u) { return 4 * u - 1; },
         [](int u) { return P{{0, 2 * u, C::Half}, {2 * u, 2 * u - 1, C::Authentic}}; },
         [](int u) { return K{{2 * u - 1, C::Half, false}, {4 * u - 2, C::Authentic, false}}; },
         [](int u) { return u >= 2 ? std::vector<F>{F::BasicIdea, F::ContrastingIdea, F::BasicIdea, F::Cadential} : std::vector<F>{F::BasicIdea, F::ContrastingIdea, F::Cadential}; }},
    };
}

int dominantPcOf(const StrategyInput& in) { return theory::pc(in.ctx.key.tonic + in.ctx.scale().intervals[4]); }
const Note* noteAt(const std::vector<Note>& n, Tick t) { for (const auto& x : n) if (x.start == t) return &x; return nullptr; }

// Checks one cadence point (bar relative to startBar 0) on realised notes.
bool cadenceOk(const StrategyInput& in, const std::vector<Note>& n, int bar, C type, bool elided, std::string* why = nullptr, bool afterCadenceBar = false) {
    Tick t = in.ctx.barTick(bar);
    const Note* c = noteAt(n, t);
    auto fail = [&](const std::string& w) { if (why) *why = w + " at bar " + std::to_string(bar); return false; };
    if (!c) return fail("no cadence note");
    int want = type == C::Authentic ? in.ctx.key.tonic : dominantPcOf(in);
    if (theory::pc(c->pitch) != want) return fail("wrong cadence degree");
    if (elided) {
        if (c->duration != in.ctx.beatTicks(bar)) return fail("elided cadence not one beat");
        bool more = false;
        for (const auto& x : n) more = more || (x.start > t && x.start < in.ctx.barTick(bar + 1));
        if (!more) return fail("elided bar does not continue");
    } else if (c->duration != in.ctx.timeMap.ticksPerBar(bar)) {
        return fail("cadence note does not fill the bar");
    }
    if (type == C::Authentic && !afterCadenceBar) {  // a cadence bar directly before (V-I arrival) is exempt
        const Note* prev = nullptr;
        for (const auto& x : n) if (x.start < t && (!prev || x.start > prev->start)) prev = &x;
        if (!prev) return fail("no approach note");
        int d = std::abs(prev->pitch - c->pitch);
        if (d < 1 || d > 2) return fail("authentic cadence not approached by step");
    }
    return true;
}

std::vector<Note> inBars(const StrategyInput& in, const std::vector<Note>& n, int from, int to) {
    std::vector<Note> v;
    for (const auto& x : n) if (x.start >= in.ctx.barTick(from) && x.start < in.ctx.barTick(to)) v.push_back(x);
    return v;
}
// Same onsets (relative), durations and pitches.
bool sameMaterial(const StrategyInput& in, const std::vector<Note>& n, int a, int b, int bars, int dropLast = 0) {
    auto x = inBars(in, n, a, a + bars), y = inBars(in, n, b, b + bars);
    if (x.size() != y.size() || x.size() <= static_cast<std::size_t>(dropLast)) return false;
    Tick off = in.ctx.barTick(b) - in.ctx.barTick(a);
    for (std::size_t i = 0; i + static_cast<std::size_t>(dropLast) < x.size(); ++i)
        if (y[i].start - x[i].start != off || y[i].duration != x[i].duration || y[i].pitch != x[i].pitch) return false;
    return true;
}
// y equals x one scale step lower (pitch-class level, octave-fold invariant).
bool stepLower(const StrategyInput& in, const std::vector<Note>& n, int a, int b, int bars, int dropLast = 0) {
    auto x = inBars(in, n, a, a + bars), y = inBars(in, n, b, b + bars);
    if (x.size() != y.size() || x.size() <= static_cast<std::size_t>(dropLast)) return false;
    auto s = in.ctx.scale();
    int sz = static_cast<int>(s.intervals.size());
    Tick off = in.ctx.barTick(b) - in.ctx.barTick(a);
    for (std::size_t i = 0; i + static_cast<std::size_t>(dropLast) < x.size(); ++i) {
        if (y[i].start - x[i].start != off || y[i].duration != x[i].duration) return false;
        int dx = theory::degreeOf(x[i].pitch, in.ctx.key.tonic, s), dy = theory::degreeOf(y[i].pitch, in.ctx.key.tonic, s);
        if (dy != ((dx - 1) % sz + sz) % sz) return false;
    }
    return true;
}

// Structure predicate: cadence points of the first plan instance (u = 2) plus the structure's material relation.
bool predicate(const Expected& e, const StrategyInput& in, const std::vector<Note>& n) {
    const int u = 2;
    for (auto [bar, type, elided] : e.cadences(u)) if (!cadenceOk(in, n, bar, type, elided)) return false;
    switch (e.s) {
        case ph::Structure::Sentence: return sameMaterial(in, n, 0, u, u);
        case ph::Structure::ContrastingPeriod: return !sameMaterial(in, n, 0, 2 * u, u);
        case ph::Structure::CompoundPeriod: return sameMaterial(in, n, 0, 4 * u, u);
        case ph::Structure::RoundedPhrase: return sameMaterial(in, n, 0, 2 * u, u - 1, 1);
        case ph::Structure::SequenceToCadence: return stepLower(in, n, 0, u, u);
        case ph::Structure::AntecedentExpansion: return stepLower(in, n, u, 2 * u, u - 1, 1);
        default: return true;
    }
}

}  // namespace

class TestPhraseArchitecture : public QObject {
    Q_OBJECT
private slots:
    void planTable() {
        QCOMPARE(ph::allStructures().size(), std::size_t(8));
        for (const auto& e : table()) {
            for (int u = 1; u <= 3; ++u) {
                auto p = ph::makePlan(e.s, u);
                QVERIFY2(p.ok(), e.id.c_str());
                const auto& plan = p.value();
                std::string tag = e.id + " u=" + std::to_string(u);
                QVERIFY2(plan.totalBars == e.total(u), tag.c_str());
                QCOMPARE(plan.unitBars, u);
                QVERIFY(plan.cadenceHarmony.find("V-I") != std::string::npos && plan.name == ph::structureId(e.s));
                // units contiguous, covering [0, total)
                int at = 0;
                std::vector<F> fns;
                for (const auto& un : plan.units) { QVERIFY2(un.startBar == at && un.bars >= 1, tag.c_str()); at += un.bars; fns.push_back(un.function); }
                QVERIFY2(at == plan.totalBars, tag.c_str());
                QVERIFY2(fns == e.functions(u), tag.c_str());
                auto wantP = e.phrases(u);
                QVERIFY2(plan.phrases.size() == wantP.size(), tag.c_str());
                for (std::size_t i = 0; i < wantP.size(); ++i) {
                    QVERIFY2(plan.phrases[i].startBar == std::get<0>(wantP[i]) && plan.phrases[i].bars == std::get<1>(wantP[i]) && plan.phrases[i].cadence == std::get<2>(wantP[i]), tag.c_str());
                    if (i > 0) {
                        int prevEnd = plan.phrases[i - 1].startBar + plan.phrases[i - 1].bars;
                        QVERIFY2(prevEnd - plan.phrases[i].startBar == (e.s == ph::Structure::Elision ? 1 : 0), tag.c_str());
                    }
                }
                auto wantK = e.cadences(u);
                QVERIFY2(plan.cadences.size() == wantK.size(), tag.c_str());
                for (std::size_t i = 0; i < wantK.size(); ++i)
                    QVERIFY2(plan.cadences[i].bar == std::get<0>(wantK[i]) && plan.cadences[i].type == std::get<1>(wantK[i]) && plan.cadences[i].elided == std::get<2>(wantK[i]), tag.c_str());
            }
        }
    }

    void signaturesDistinct() {
        for (int u = 1; u <= 3; ++u) {
            std::set<std::string> sigs;
            for (auto s : ph::allStructures()) {
                auto p = ph::makePlan(s, u).value();
                std::string sig = std::to_string(p.totalBars) + "|";
                for (auto& x : p.phrases) sig += std::to_string(x.startBar) + "," + std::to_string(x.bars) + "," + std::to_string(int(x.cadence)) + ";";
                sig += "|";
                for (auto& x : p.units) sig += std::to_string(int(x.function)) + "," + std::to_string(x.material) + "," + std::to_string(x.transpose) + ";";
                QVERIFY2(sigs.insert(sig).second, ph::structureId(s).c_str());
            }
        }
    }

    void errorPaths() {
        QCOMPARE(ph::makePlan(ph::Structure::Sentence, 0).error().code, std::string("phrase.bad_param"));
        QCOMPARE(ph::makePlan(ph::Structure::Elision, 5).error().code, std::string("phrase.bad_param"));
        StrategyInput in; in.ctx = catalogFixtureContext(); in.low = 60; in.high = 61; in.bars = 8;
        for (const auto& e : table()) {
            auto r = GeneratorRegistry::builtin().run(e.id, in, RandomStream(3));
            QVERIFY2(!r.ok() && r.error().code == "phrase.infeasible", e.id.c_str());
        }
    }

    void registryContracts() {
        for (const auto& e : table()) {
            auto info = GeneratorRegistry::builtin().info(e.id);
            QVERIFY2(info.ok(), e.id.c_str());
            QCOMPARE(info.value().category, std::string("phrase"));
            QCOMPARE(info.value().version, 1);
            QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
            QCOMPARE(info.value().params.size(), std::size_t(2));  // MG-621 added the opt-in chord_snap
            QCOMPARE(info.value().params[0].name, std::string("unit_bars"));
            QCOMPARE(info.value().params[1].name, std::string("chord_snap"));
            QVERIFY(info.value().params[1].optIn && info.value().params[1].def == 0.0);
            QCOMPARE(e.id, "phrase_" + ph::structureId(e.s));
        }
    }

    void cadencesAndMaterialAcrossSeedsKeysMeters() {
        for (const auto& ni : standardInputs()) {
            for (const auto& e : table()) {
                auto in = ni.in;
                in.bars = e.total(2);
                std::set<std::string> fps;
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    auto n = run(e.id, in, seed, {{"unit_bars", 2}});
                    std::string tag = e.id + " @ " + ni.name + " seed " + std::to_string(seed);
                    auto bad = basicViolations(in, n);
                    QVERIFY2(bad.empty(), (tag + ": " + bad).c_str());
                    for (auto [bar, type, elided] : e.cadences(2)) {
                        std::string why;
                        QVERIFY2(cadenceOk(in, n, bar, type, elided, &why), (tag + ": " + why).c_str());
                    }
                    QVERIFY2(predicate(e, in, n), (tag + ": material relation").c_str());
                    QCOMPARE(run(e.id, in, seed, {{"unit_bars", 2}}), n);
                    fps.insert(catalogFingerprint(n));
                }
                QVERIFY2(fps.size() >= 4, (e.id + " @ " + ni.name).c_str());
            }
        }
    }

    void unitSizesOneAndThreeKeepCadences() {
        auto base = standardInputs().front().in;
        for (const auto& e : table()) {
            for (int u : {1, 3}) {
                auto in = base;
                in.bars = e.total(u);
                auto n = run(e.id, in, 7, {{"unit_bars", double(u)}});
                QVERIFY2(basicViolations(in, n).empty(), e.id.c_str());
                auto ks = e.cadences(u);
                for (auto [bar, type, elided] : ks) {
                    std::string why;
                    bool after = std::any_of(ks.begin(), ks.end(), [&](const auto& k) { return std::get<0>(k) == bar - 1 && !std::get<2>(k); });
                    QVERIFY2(cadenceOk(in, n, bar, type, elided, &why, after), (e.id + " u=" + std::to_string(u) + ": " + why).c_str());
                }
            }
        }
    }

    void predicateMatrixIsDiagonal() {
        auto in = standardInputs().front().in;
        in.bars = 16;
        auto tb = table();
        std::vector<std::string> outsIds;
        for (const auto& e : tb) outsIds.push_back(e.id);
        for (const char* old : {"antecedent_consequent", "call_response", "question_answer"}) outsIds.push_back(old);
        for (const auto& e : tb) {
            for (const auto& oid : outsIds) {
                int holds = 0;
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    std::map<std::string, double> params;
                    if (oid.rfind("phrase_", 0) == 0) params["unit_bars"] = 2;
                    holds += predicate(e, in, run(oid, in, seed, params)) ? 1 : 0;
                }
                if (oid == e.id) QVERIFY2(holds == 5, (e.id + " predicate fails on own output").c_str());
                else QVERIFY2(holds < 5, (e.id + " predicate also holds for " + oid).c_str());
            }
        }
    }

    void baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }
};

MG_QTEST_GUILESS_MAIN(test_phrase_architecture, TestPhraseArchitecture)
#include "test_phrase_architecture.moc"
