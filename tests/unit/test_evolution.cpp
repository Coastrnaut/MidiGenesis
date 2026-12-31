// MG-087..MG-091 batch candidates and evolutionary refinement (written before implementation).
#include "mg_test_main.h"
#include <QtTest>

#include <set>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::evo;

namespace {
gen::ComposeRequest shortRequest() {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:4,verse:8,chorus:8,outro:4";
    r.seed = 1;
    return r;
}
// Deterministic test landscape: prefers notes near pitch 72 on the lead track.
double landscape(const Composition& c) {
    double s = 0; int n = 0;
    for (auto& t : c.tracks) if (t.role == TrackRole::Lead) for (auto& x : t.notes) { s += 1.0 - std::min(1.0, std::abs(x.pitch - 72) / 24.0); ++n; }
    return n ? s / n : 0.0;
}
}  // namespace

class TestEvolution : public QObject {
    Q_OBJECT
private slots:
    // MG-087
    void batchOf100DeterministicAndCancellable() {
        BatchConfig cfg; cfg.count = 100; cfg.baseSeed = 7;
        auto a = generateBatch(shortRequest(), cfg, landscape);
        QCOMPARE(a.candidates.size(), std::size_t(100));
        std::set<std::uint64_t> seeds;
        for (auto& c : a.candidates) { seeds.insert(c.seed); QVERIFY(!hasErrors(validateComposition(c.comp))); }
        QCOMPARE(seeds.size(), std::size_t(100));
        BatchConfig small = cfg; small.count = 5;
        auto b1 = generateBatch(shortRequest(), small, landscape), b2 = generateBatch(shortRequest(), small, landscape);
        for (int i = 0; i < 5; ++i)
            QCOMPARE(midi::writeSmf(midi::compositionToSmf(b1.candidates[static_cast<std::size_t>(i)].comp)), midi::writeSmf(midi::compositionToSmf(b2.candidates[static_cast<std::size_t>(i)].comp)));
        std::atomic<bool> cancel{true};
        auto c = generateBatch(shortRequest(), cfg, landscape, &cancel);
        QVERIFY(c.cancelled);
        QVERIFY(c.candidates.size() < 100);
        for (auto& cand : c.candidates) QVERIFY(!hasErrors(validateComposition(cand.comp)));  // partial outputs valid
        BatchConfig budget = cfg; budget.maxTotalNotes = 3000;
        auto bb = generateBatch(shortRequest(), budget, landscape);
        QVERIFY(bb.budgetExhausted);
        QVERIFY(bb.candidates.size() < 100);
    }
    // MG-088
    void selectionPreservesElitesAndDiversity() {
        BatchConfig cfg; cfg.count = 30; cfg.baseSeed = 11;
        auto pop = generateBatch(shortRequest(), cfg, landscape).candidates;
        SelectionConfig sel; sel.survivors = 10; sel.elites = 3; sel.diversityWeight = 0.5;
        auto idx = select(pop, sel);
        QCOMPARE(idx.size(), std::size_t(10));
        std::vector<std::size_t> order(pop.size());
        std::iota(order.begin(), order.end(), 0);
        std::stable_sort(order.begin(), order.end(), [&](auto x, auto y) { return pop[x].score > pop[y].score; });
        for (int e = 0; e < 3; ++e) QVERIFY(std::find(idx.begin(), idx.end(), order[static_cast<std::size_t>(e)]) != idx.end());  // elites kept
        QCOMPARE(std::set<std::size_t>(idx.begin(), idx.end()).size(), idx.size());
        QCOMPARE(genomeDistance(pop[0].comp, pop[0].comp), 0.0);
        QVERIFY(genomeDistance(pop[0].comp, pop[1].comp) > 0.0);
        SelectionConfig pure = sel; pure.diversityWeight = 0.0;
        auto top = select(pop, pure);
        for (std::size_t i = 0; i < top.size(); ++i) QCOMPARE(top[i], order[i]);  // without diversity = pure ranking
    }
    // MG-089
    void mutationsRespectLocks() {
        auto c = gen::composeSong(shortRequest()).value();
        for (auto m : {Mutation::Phrase, Mutation::Rhythm, Mutation::Chord, Mutation::Octave, Mutation::Arrangement, Mutation::Instrumentation}) {
            auto copy = c;
            RandomStream rng(3);
            auto r = mutate(copy, m, rng);
            QVERIFY2(r.applied, mutationName(m).c_str());
            QVERIFY(!r.description.empty());
            QVERIFY2(!hasErrors(validateComposition(copy)), mutationName(m).c_str());
            auto locked = c;
            for (auto& t : locked.tracks) t.locked = true;
            for (auto& ch : locked.chords) ch.locked = true;
            auto before = locked;
            RandomStream rng2(3);
            auto rl = mutate(locked, m, rng2);
            QVERIFY2(!rl.applied, mutationName(m).c_str());   // nothing eligible -> rejected
            for (std::size_t i = 0; i < before.tracks.size(); ++i) QCOMPARE(locked.tracks[i].notes, before.tracks[i].notes);
        }
    }
    // MG-090
    void crossoverAlignsSectionsAndLogsLineage() {
        auto a = gen::composeSong(shortRequest()).value();
        auto rb = shortRequest(); rb.seed = 2;
        auto b = gen::composeSong(rb).value();
        RandomStream rng(5);
        auto x = crossover(a, b, rng);
        QVERIFY(x.ok());
        const auto& child = x.value().child;
        QVERIFY(!hasErrors(validateComposition(child)));
        QCOMPARE(child.totalBars(), a.totalBars());
        QVERIFY(!x.value().log.empty());
        // every child note belongs to one section and ends in it (no boundary corruption); an early first note starts just before its section (MG-5404)
        for (auto& t : child.tracks)
            for (auto& n : t.notes) {
                bool inside = false;
                for (auto& s : child.sections) {
                    Tick s0 = child.timeMap.barToTick(s.startBar), s1 = child.timeMap.barToTick(s.startBar + s.bars);
                    if (ownedBars(child, s0, s1).contains(n) && n.end() <= s1) inside = true;
                }
                QVERIFY(inside);
            }
        auto other = gen::composeSong([] { auto r = shortRequest(); r.preset = "ambient"; return r; }()).value();
        QVERIFY(!crossover(a, other, rng).ok());  // incompatible track roles / form refused
    }
    // MG-091
    void evolutionConvergesAndReportsStagnation() {
        EvolutionConfig cfg; cfg.population = 12; cfg.generations = 6; cfg.seed = 3;
        auto rep = evolve(shortRequest(), cfg, landscape);
        QVERIFY(rep.generationsRun >= 1);
        QVERIFY(!rep.bestPerGeneration.empty());
        for (std::size_t i = 1; i < rep.bestPerGeneration.size(); ++i) QVERIFY(rep.bestPerGeneration[i] >= rep.bestPerGeneration[i - 1] - 1e-12);  // elitism: monotone
        QVERIFY(rep.bestPerGeneration.back() >= rep.bestPerGeneration.front());
        QVERIFY(!rep.best.lineage.empty() || rep.best.generation == 0);
        auto flat = evolve(shortRequest(), cfg, [](const Composition&) { return 0.5; });
        QCOMPARE(flat.stopReason, std::string("stagnation"));   // no-improvement case reported
        QVERIFY(!flat.improved);
        std::atomic<bool> cancel{true};
        auto cancelled = evolve(shortRequest(), cfg, landscape, &cancel);
        QCOMPARE(cancelled.stopReason, std::string("cancelled"));
    }
};

MG_QTEST_GUILESS_MAIN(test_evolution, TestEvolution)
#include "test_evolution.moc"
