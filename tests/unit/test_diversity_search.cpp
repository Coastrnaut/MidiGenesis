// MG-279 diversity search (written before the implementation). Hand-computed oracles for the novelty archive,
// the quality-diversity grid and deterministic crowding; a toy search problem with an exactly known
// quality-diversity optimum; and the Composition wrapper (validity, locks, determinism, report).
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <set>

#include "midigenesis/core/validate.h"
#include "midigenesis/evolution/diversity_search.h"
#include "midigenesis/generators/song.h"

using namespace mg;
using namespace mg::evo;

namespace {
using Toy = std::pair<int, int>;  // genome on the 10 x 10 integer grid 0..9
double toyFitness(const Toy& g) { return -double((g.first - 7) * (g.first - 7) + (g.second - 7) * (g.second - 7)); }
Descriptor toyDescriptor(const Toy& g) { return {g.first / 9.0, g.second / 9.0}; }
Result<Toy> toyVary(const Toy& g, RandomStream& rng) {
    Toy c = g;
    int step = rng.chance(0.5) ? 1 : -1;
    if (rng.chance(0.5)) c.first += step; else c.second += step;
    if (c.first < 0 || c.first > 9 || c.second < 0 || c.second > 9) return Result<Toy>::fail("toy.out_of_bounds", "left the toy grid");
    return c;
}
SearchProblem<Toy> toyProblem(std::function<double(const Toy&)> f = toyFitness) { return {toyVary, std::move(f), toyDescriptor}; }
DiversityConfig toyConfig(DiversityMethod m, int evals) {
    DiversityConfig c;
    c.method = m; c.evaluations = evals; c.seed = 7;
    c.gridLow = {0, 0}; c.gridHigh = {1, 1}; c.gridBins = {10, 10};
    return c;
}

gen::ComposeRequest shortRequest() {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:4,verse:8,chorus:8,outro:4";
    r.seed = 1;
    return r;
}
double landscape(const Composition& c) {
    double s = 0; int n = 0;
    for (auto& t : c.tracks) if (t.role == TrackRole::Lead) for (auto& x : t.notes) { s += 1.0 - std::min(1.0, std::abs(x.pitch - 72) / 24.0); ++n; }
    return n ? s / n : 0.0;
}
}  // namespace

class TestDiversitySearch : public QObject {
    Q_OBJECT
private slots:
    void noveltyArchiveOracle() {
        NoveltyConfig cfg; cfg.k = 2; cfg.addThreshold = 1.0; cfg.capacity = 3;
        NoveltyArchive a(cfg);
        QVERIFY(std::isinf(a.novelty({0.0})));                      // no neighbours
        QVERIFY(a.consider({0.0}, a.novelty({0.0})));
        QVERIFY(a.consider({1.0}, 1.0));                             // novelty == threshold joins
        QVERIFY(!a.consider({1.5}, 0.99));                           // below threshold
        QVERIFY(a.consider({3.0}, 2.0));
        QVERIFY(!a.consider({10.0}, 50.0));                          // capacity reached
        QCOMPARE(a.entries().size(), std::size_t(3));
        // archive {0,1,3}: novelty of 2 = mean(1,1) = 1; of 0 with others {0.5} = mean(0, 0.5) ... nearest two of {0,1,3,0.5}
        QCOMPARE(a.novelty({2.0}), 1.0);
        QCOMPARE(a.novelty({0.0}, {{0.5}}), 0.25);                    // distances 0 (archive 0) and 0.5
        QCOMPARE(a.novelty({0.5}, {{0.5}, {9.0}}, 0), 0.5);           // self skipped: distances 0.5, 0.5
        QCOMPARE(descriptorDistance({0, 0}, {3, 4}), 5.0);
        QVERIFY(std::isinf(descriptorDistance({0}, {0, 1})));
    }

    void gridOracle() {
        QVERIFY(!QdGrid::make({0}, {1, 2}, {2}).ok());
        QVERIFY(!QdGrid::make({1}, {1}, {2}).ok());
        QVERIFY(!QdGrid::make({0}, {1}, {0}).ok());
        QVERIFY(!QdGrid::make({0, 0}, {1, 1}, {2000, 2000}).ok());
        QCOMPARE(QdGrid::make({}, {}, {}).error().code, std::string("diversity.bad_grid"));
        auto g = QdGrid::make({0, 0}, {1, 1}, {4, 4}).take();
        QCOMPARE(g.cells(), std::size_t(16));
        QCOMPARE(g.cellOf({0.0, 0.0}).value(), std::size_t(0));
        QCOMPARE(g.cellOf({0.3, 0.6}).value(), std::size_t(1 * 4 + 2));
        QCOMPARE(g.cellOf({1.0, 1.0}).value(), std::size_t(15));       // upper bound clamps into the last bin
        QCOMPARE(g.cellOf({-5.0, 7.0}).value(), std::size_t(3));       // outside values clamp
        QCOMPARE(g.cellOf({0.5}).error().code, std::string("diversity.bad_descriptor"));
        QVERIFY(!g.cellOf({std::nan(""), 0.0}).ok());
        QVERIFY(g.coordsOf(6) == (std::vector<int>{1, 2}));
        QVERIFY(g.insert({0.3, 0.6}, 1.0, "a").value());
        QVERIFY(!g.insert({0.31, 0.61}, 1.0, "b").value());            // tie keeps incumbent
        QVERIFY(g.insert({0.32, 0.62}, 2.0, "c").value());             // better replaces
        QVERIFY(!g.insert({0.33, 0.63}, 0.5, "d").value());
        QVERIFY(g.insert({0.9, 0.1}, -1.0, "e").value());
        QCOMPARE(g.filled(), std::size_t(2));
        QCOMPARE(g.coverage(), 2.0 / 16.0);
        QCOMPARE(g.qdScore(), 1.0);
        QCOMPARE(g.elites().at(6).id, std::string("c"));
        QVERIFY(!g.insert({0.1, 0.1}, std::nan(""), "f").ok());
    }

    void crowdingOracle() {
        // straight pairing: d(p1,c1)+d(p2,c2) = 0.1+0.1 < d(p1,c2)+d(p2,c1) = 0.9+0.9
        auto d = deterministicCrowding({0.0}, {1.0}, {0.1}, {0.9}, 1.0, 1.0, 2.0, 0.5);
        QCOMPARE(d.childFor[0], 0); QCOMPARE(d.childFor[1], 1);
        QVERIFY(d.replace[0]); QVERIFY(!d.replace[1]);
        // crossed pairing
        auto e = deterministicCrowding({0.0}, {1.0}, {0.9}, {0.1}, 1.0, 1.0, 3.0, 1.0);
        QCOMPARE(e.childFor[0], 1); QCOMPARE(e.childFor[1], 0);
        QVERIFY(!e.replace[0]);                                         // equal fitness keeps the parent
        QVERIFY(e.replace[1]);
    }

    void toyQualityDiversityExactOptimum() {
        // Every one of the 100 genomes owns its own cell, so a complete search has an exactly known QD score.
        double optimum = 0.0;
        for (int x = 0; x < 10; ++x) for (int y = 0; y < 10; ++y) optimum += toyFitness({x, y});
        auto r = runDiversitySearch<Toy>({0, 0}, toyProblem(), toyConfig(DiversityMethod::QualityDiversity, 4000));
        QVERIFY(r.ok());
        const auto& rep = r.value().report;
        QCOMPARE(rep.gridFilled, std::size_t(100));
        QCOMPARE(rep.gridCoverage, 1.0);
        QCOMPARE(rep.qdScore, optimum);
        QCOMPARE(rep.bestFitness, 0.0);
        QCOMPARE(rep.evaluations, 4000);
        QVERIFY(rep.rejected > 0);
        QCOMPARE(r.value().finalSet.size(), std::size_t(100));
        QCOMPARE(rep.distinctDescriptors, std::size_t(100));
        for (const auto& e : r.value().finalSet) QCOMPARE(e.fitness, toyFitness(e.genome));
        auto again = runDiversitySearch<Toy>({0, 0}, toyProblem(), toyConfig(DiversityMethod::QualityDiversity, 4000));
        QCOMPARE(again.value().report.toJson().dump(), rep.toJson().dump());   // deterministic per seed
    }

    void toyNoveltyExploresWithoutObjective() {
        // Deceptive objective: fitness ignores the plane (constant); novelty search still spreads out.
        auto flat = [](const Toy&) { return 0.0; };
        DiversityConfig cfg = toyConfig(DiversityMethod::Novelty, 1500);
        cfg.populationSize = 10; cfg.novelty.k = 3; cfg.novelty.addThreshold = 0.12;
        auto r = runDiversitySearch<Toy>({0, 0}, toyProblem(flat), cfg);
        QVERIFY(r.ok());
        const auto& rep = r.value().report;
        QVERIFY2(rep.gridFilled >= 60, std::to_string(rep.gridFilled).c_str());
        QVERIFY(rep.archiveSize >= 10);
        QCOMPARE(rep.finalSetSize, rep.archiveSize);
        QVERIFY(rep.meanNearestDistance > 0.0);
        // archive members are pairwise at least... each was novel when added: no exact duplicates
        QCOMPARE(rep.distinctDescriptors, rep.finalSetSize);
    }

    void toyCrowdingKeepsTwoNiches() {
        // Two equal peaks at (1,1) and (8,8); start between them.
        auto twoPeaks = [](const Toy& g) {
            double a = (g.first - 1) * (g.first - 1) + (g.second - 1) * (g.second - 1);
            double b = (g.first - 8) * (g.first - 8) + (g.second - 8) * (g.second - 8);
            return -std::min(a, b);
        };
        DiversityConfig cfg = toyConfig(DiversityMethod::Crowding, 3000);
        cfg.populationSize = 20;
        auto r = runDiversitySearch<Toy>({4, 4}, toyProblem(twoPeaks), cfg);
        QVERIFY(r.ok());
        bool nearA = false, nearB = false;
        for (const auto& m : r.value().finalSet) {
            if (std::abs(m.genome.first - 1) + std::abs(m.genome.second - 1) <= 1) nearA = true;
            if (std::abs(m.genome.first - 8) + std::abs(m.genome.second - 8) <= 1) nearB = true;
        }
        QVERIFY(nearA && nearB);
        QCOMPARE(r.value().finalSet.size(), std::size_t(20));
        QCOMPARE(r.value().report.bestFitness, 0.0);
    }

    void configErrors() {
        auto bad = [](DiversityConfig c, const std::string& code) {
            auto r = runDiversitySearch<Toy>({0, 0}, toyProblem(), c);
            QVERIFY(!r.ok());
            QCOMPARE(r.error().code, code);
        };
        DiversityConfig qd = toyConfig(DiversityMethod::QualityDiversity, 10);
        { auto c = qd; c.evaluations = 0; bad(c, "diversity.bad_config"); }
        { auto c = qd; c.gridBins.clear(); c.gridLow.clear(); c.gridHigh.clear(); bad(c, "diversity.bad_config"); }
        { auto c = qd; c.gridBins = {0, 3}; bad(c, "diversity.bad_grid"); }
        { auto c = toyConfig(DiversityMethod::Crowding, 10); c.populationSize = 1; bad(c, "diversity.bad_config"); }
        { auto c = toyConfig(DiversityMethod::Novelty, 10); c.novelty.k = 0; bad(c, "diversity.bad_config"); }
        QVERIFY(diversityMethodFromName("quality_diversity").ok());
        QVERIFY(!diversityMethodFromName("map").ok());
        std::atomic<bool> cancel{true};
        auto r = runDiversitySearch<Toy>({0, 0}, toyProblem(), qd, &cancel);
        QVERIFY(r.ok());
        QCOMPARE(r.value().report.stopReason, std::string("cancelled"));
    }

    void compositionSearchValidLockedDeterministic() {
        auto seed = gen::composeSong(shortRequest()).value();
        int lead = -1;
        for (std::size_t i = 0; i < seed.tracks.size(); ++i) if (seed.tracks[i].role == TrackRole::Lead) lead = static_cast<int>(i);
        QVERIFY(lead >= 0);
        seed.tracks[static_cast<std::size_t>(lead)].locked = true;   // the locked lead must never change
        DiversityConfig cfg;
        cfg.method = DiversityMethod::QualityDiversity;
        cfg.evaluations = 40; cfg.seed = 3;
        cfg.gridLow = {0, 0}; cfg.gridHigh = {1, 1}; cfg.gridBins = {5, 5};
        CompositionSearchOptions opt;
        opt.descriptorMetrics = {"melody.range_usage", "rhythm.diversity"};
        auto r = diversitySearchCompositions(seed, cfg, landscape, opt);
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        const auto& res = r.value();
        QVERIFY(!res.finalSet.empty());
        QCOMPARE(res.report.evaluations, 40);
        QVERIFY(res.report.gridFilled >= 1 && res.report.gridFilled <= 25);
        QCOMPARE(res.report.gridCoverage, double(res.report.gridFilled) / 25.0);
        QVERIFY(res.report.fingerprintKnown || res.finalSet.size() < 2);
        for (const auto& m : res.finalSet) {
            QVERIFY(!hasErrors(validateComposition(m.genome)));
            QVERIFY(m.genome.tracks[static_cast<std::size_t>(lead)] == seed.tracks[static_cast<std::size_t>(lead)]);
            QCOMPARE(m.descriptor.size(), std::size_t(2));
            for (double v : m.descriptor) QVERIFY(v >= 0.0 && v <= 1.0);
        }
        auto again = diversitySearchCompositions(seed, cfg, landscape, opt);
        QCOMPARE(again.value().report.toJson().dump(), res.report.toJson().dump());
        QCOMPARE(toJson(again.value().finalSet.front().genome).dump(), toJson(res.finalSet.front().genome).dump());
        auto j = res.report.toJson();
        QCOMPARE(j["method"].asString(), std::string("quality_diversity"));
        // errors
        CompositionSearchOptions badMetric = opt; badMetric.descriptorMetrics = {"melody.nope"};
        QCOMPARE(diversitySearchCompositions(seed, cfg, landscape, badMetric).error().code, std::string("diversity.unknown_metric"));
        CompositionSearchOptions badOp = opt; badOp.mutationOps = {"motif.nope"};
        QCOMPARE(diversitySearchCompositions(seed, cfg, landscape, badOp).error().code, std::string("mutation.unknown_op"));
    }
};

MG_QTEST_GUILESS_MAIN(test_diversity_search, TestDiversitySearch)
#include "test_diversity_search.moc"
