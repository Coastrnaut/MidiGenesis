// MG-051..MG-058: registry and mathematical engines (written before the implementation).
// Reference values for attractors, maps and automata come from the independent oracle `mg_oracle_stats math`
// (tests/oracles/stats/small.cpp, C++ since MG-863).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>

#include "midigenesis/generators/math.h"

using namespace mg;
using namespace mg::gen;

namespace {
std::string rowStr(const std::vector<int>& r) { std::string s; for (int c : r) s += c ? 'x' : '.'; return s; }
Context dminor() { Context c; c.key = {2, "minor"}; return c; }
}  // namespace

class TestMath : public QObject {
    Q_OBJECT
private slots:
    // MG-051
    void registryContracts() {
        GeneratorRegistry r;
        StrategyInfo info{"test_gen", "Test", 1, "melody", {TrackRole::Lead}, "d", "original", {{"density", 0.0, 1.0, 0.5, "d"}}};
        auto fn = [](const StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> {
            std::vector<Note> v;
            int n = static_cast<int>(in.param("density") * 8) + 1;
            for (int i = 0; i < n; ++i) v.push_back({0, Tick(i * 240), 200, in.low + rng.range(0, 5), 90});
            return v;
        };
        QVERIFY(r.add(info, fn).ok());
        QVERIFY(!r.add(info, fn).ok());  // duplicate id
        StrategyInfo badParam = info; badParam.id = "bad1"; badParam.params = {{"x", 1.0, 0.0, 0.5, ""}};
        QVERIFY(!r.add(badParam, fn).ok());
        StrategyInfo badDef = info; badDef.id = "bad2"; badDef.params = {{"x", 0.0, 1.0, 2.0, ""}};
        QVERIFY(!r.add(badDef, fn).ok());
        StrategyInfo badVer = info; badVer.id = "bad3"; badVer.version = 0;
        QVERIFY(!r.add(badVer, fn).ok());
        StrategyInfo noProv = info; noProv.id = "bad4"; noProv.provenance = "";
        QVERIFY(!r.add(noProv, fn).ok());
        StrategyInput in;
        RandomStream seed(1);
        auto ok = r.run("test_gen", in, seed);
        QVERIFY(ok.ok());
        QCOMPARE(ok.value().size(), std::size_t(5));  // default density 0.5
        in.params["density"] = 2.0;
        QVERIFY(!r.run("test_gen", in, seed).ok());   // out of range
        in.params = {{"bogus", 1.0}};
        QVERIFY(!r.run("test_gen", in, seed).ok());   // unknown parameter
        in.params.clear();
        QVERIFY(r.setEnabled("test_gen", false).ok());
        QVERIFY(!r.run("test_gen", in, seed).ok());   // disabled
        QVERIFY(!r.enabled("test_gen"));
        QCOMPARE(r.list().size(), std::size_t(0));
        QCOMPARE(r.list(true).size(), std::size_t(1));
        QVERIFY(r.setEnabled("test_gen", true).ok());
        auto a = r.run("test_gen", in, RandomStream(7)), b = r.run("test_gen", in, RandomStream(7));
        QCOMPARE(a.value(), b.value());               // seed control
        QVERIFY(!r.run("missing", in, seed).ok());
        QVERIFY(!r.setEnabled("missing", false).ok());
    }
    // MG-052
    void fractal() {
        RandomStream rng(1);
        FractalSpec s; s.depth = 3; s.branching = 2; s.keepProbability = 1.0;
        auto segs = fractalSubdivide(0, 1920, s, rng);
        QVERIFY(segs.ok());
        QCOMPARE(segs.value().size(), std::size_t(8));
        Tick total = 0; for (auto& g : segs.value()) total += g.duration;
        QCOMPARE(total, Tick(1920));                                   // measure total preserved
        FractalSpec cap = s; cap.depth = 12; cap.maxEvents = 100;
        QVERIFY(!fractalSubdivide(0, 1920 * 4, cap, rng).ok());         // event budget enforced
        FractalSpec uneven = s; uneven.branching = 7;
        QVERIFY(!fractalSubdivide(0, 1920, uneven, rng).ok());          // inexact subdivision refused
        FractalSpec sparse = s; sparse.keepProbability = 0.5; sparse.depth = 4;
        auto sp = fractalSubdivide(0, 1920 * 2, sparse, rng).value();
        Tick t2 = 0; for (auto& g : sp) t2 += g.duration;
        QCOMPARE(t2, Tick(3840));                                       // unsplit branches keep their length
        QCOMPARE(patternFromCantor(), std::string("x.x...x.x"));
    }
    // MG-053
    void integerSequences() {
        using namespace seq;
        QCOMPARE(fibonacci(10), (std::vector<std::int64_t>{0, 1, 1, 2, 3, 5, 8, 13, 21, 34}));
        QCOMPARE(lucas(8), (std::vector<std::int64_t>{2, 1, 3, 4, 7, 11, 18, 29}));
        QCOMPARE(tribonacci(8), (std::vector<std::int64_t>{0, 0, 1, 1, 2, 4, 7, 13}));
        QCOMPARE(pell(7), (std::vector<std::int64_t>{0, 1, 2, 5, 12, 29, 70}));
        QCOMPARE(padovan(10), (std::vector<std::int64_t>{1, 1, 1, 2, 2, 3, 4, 5, 7, 9}));
        QCOMPARE(catalan(7), (std::vector<std::int64_t>{1, 1, 2, 5, 14, 42, 132}));
        QCOMPARE(primes(8), (std::vector<std::int64_t>{2, 3, 5, 7, 11, 13, 17, 19}));
        QCOMPARE(collatz(6, 100), (std::vector<std::int64_t>{6, 3, 10, 5, 16, 8, 4, 2, 1}));
        QCOMPARE(thueMorse(8), (std::vector<int>{0, 1, 1, 0, 1, 0, 0, 1}));
        QCOMPARE(rudinShapiro(8), (std::vector<int>{1, 1, 1, -1, 1, 1, -1, 1}));
        QCOMPARE(kolakoski(10), (std::vector<int>{1, 2, 2, 1, 1, 2, 1, 2, 2, 1}));
        QCOMPARE(golomb(10), (std::vector<std::int64_t>{1, 2, 2, 3, 3, 4, 4, 4, 5, 5}));
        QCOMPARE(recaman(10), (std::vector<std::int64_t>{0, 1, 3, 6, 2, 7, 13, 20, 12, 21}));
        auto vdc = vanDerCorput(4, 2);
        QCOMPARE(vdc[1], 0.5); QCOMPARE(vdc[2], 0.25); QCOMPARE(vdc[3], 0.75);
        QCOMPARE(fibonacciWord(8), (std::vector<int>{0, 1, 0, 0, 1, 0, 1, 0}));
        QCOMPARE(sternDiatomic(10), (std::vector<std::int64_t>{0, 1, 1, 2, 1, 3, 2, 3, 1, 4}));
        QCOMPARE(norgard(8), (std::vector<std::int64_t>{0, 1, -1, 2, 1, 0, -2, 3}));
        QCOMPARE(lookAndSayLengths(6), (std::vector<std::int64_t>{1, 2, 2, 4, 6, 6}));
        auto deg = mapToDegrees({0, 7, 14, -3}, 7);
        for (int d : deg) QVERIFY(d >= -3 && d <= 3);
        auto durs = mapToDurations({0, 1, 2, 3, 4}, {120, 240, 480});
        QCOMPARE(durs, (std::vector<Tick>{120, 240, 480, 120, 240}));
        auto acc = mapToAccents({1, 0, 1}, 60, 110);
        QCOMPARE(acc, (std::vector<int>{110, 60, 110}));
    }
    // MG-054
    void cellularAutomata() {
        auto r30 = elementaryCA(30, 11, 5);
        const char* ref30[] = {".....x.....", "....xxx....", "...xx..x...", "..xx.xxxx..", ".xx..x...x.", "xx.xxxx.xxx"};
        for (int i = 0; i < 6; ++i) QCOMPARE(rowStr(r30[static_cast<std::size_t>(i)]), std::string(ref30[i]));
        auto r90 = elementaryCA(90, 11, 5);
        QCOMPARE(rowStr(r90[3]), std::string("..x.x.x.x.."));
        QCOMPARE(rowStr(r90[5]), std::string("x.x.....x.x"));
        auto r110 = elementaryCA(110, 11, 5);
        QCOMPARE(rowStr(r110[4]), std::string(".xxxxx....."));
        std::vector<std::vector<int>> g(6, std::vector<int>(6, 0));
        g[1][2] = g[2][3] = g[3][1] = g[3][2] = g[3][3] = 1;
        auto after = lifeSteps(g, 4);
        std::vector<std::vector<int>> expect(6, std::vector<int>(6, 0));
        expect[2][3] = expect[3][4] = expect[4][2] = expect[4][3] = expect[4][4] = 1;
        QCOMPARE(after, expect);
        QVERIFY(!boundedGrid(1000, 1000, 65536).ok());
        QVERIFY(boundedGrid(64, 64).ok());
        QVERIFY(elementaryCA(300, 11, 2).empty());  // invalid rule
    }
    // MG-055
    void attractorsMatchOracle() {
        AttractorSpec lz;
        auto t = attractor(lz);
        QVERIFY(t.ok());
        auto end = t.value().back();
        QVERIFY(std::abs(end.x - -4.902819483749) < 1e-6 && std::abs(end.y - -3.743407675272) < 1e-6 && std::abs(end.z - 24.691885987964) < 1e-6);
        AttractorSpec ro; ro.system = "rossler"; ro.a = 0.2; ro.b = 0.2; ro.c = 5.7; ro.steps = 2000;
        auto r = attractor(ro).value().back();
        QVERIFY(std::abs(r.x - -4.369046504826) < 1e-6 && std::abs(r.y - 7.304384828468) < 1e-6 && std::abs(r.z - 0.024542606088) < 1e-6);
        for (auto& p : t.value()) QVERIFY(std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z));
        AttractorSpec bad = lz; bad.dt = 0.5;
        QVERIFY(!attractor(bad).ok());          // unstable step size refused
        AttractorSpec huge = lz; huge.steps = 10'000'000;
        QVERIFY(!attractor(huge).ok());         // step budget
        AttractorSpec unknown = lz; unknown.system = "chua2";
        QVERIFY(!attractor(unknown).ok());
        auto lg = discreteMap("logistic", 3.7, 0.4, 100);
        QVERIFY(std::abs(lg.value().back() - 0.924979846390796) < 1e-9);
        auto hn = discreteMap("henon", 1.4, 0.1, 50, 0.1);
        QVERIFY(std::abs(hn.value().back() - -0.377786101789587) < 1e-9);
        QVERIFY(!discreteMap("logistic", 4.5, 0.4, 10).ok());  // parameter outside bounded region
        auto ctx = dminor();
        std::vector<double> xs; for (auto& p : t.value()) xs.push_back(p.x);
        auto pitches = mapToPitches(xs, 50, 80, ctx);
        for (int p : pitches) { QVERIFY(p >= 50 && p <= 80); QVERIFY(theory::inScale(p, 2, ctx.scale())); }
    }
    // MG-056
    void lsystems() {
        LSystem algae{"A", {{'A', "AB"}, {'B', "A"}}};
        QCOMPARE(expandLSystem(algae, 0).value(), std::string("A"));
        QCOMPARE(expandLSystem(algae, 3).value(), std::string("ABAAB"));
        QCOMPARE(expandLSystem(algae, 5).value(), std::string("ABAABABAABAAB"));
        QVERIFY(!expandLSystem(algae, 40, 1000).ok());   // length cap
        QVERIFY(!expandLSystem(algae, -1).ok());
        auto ctx = dminor();
        auto notes = interpretLSystem("F+F+F-F[+F]F", 0, 240, 1920 * 4, ctx, 62);
        QVERIFY(notes.ok());
        QCOMPARE(notes.value().size(), std::size_t(6));
        QVERIFY(notes.value()[1].pitch > notes.value()[0].pitch);
        QCOMPARE(notes.value()[5].pitch, notes.value()[3].pitch);       // ']' restored state
        QVERIFY(!interpretLSystem("F]", 0, 240, 1920, ctx, 62).ok());   // unbalanced
        auto capped = interpretLSystem(std::string(10000, 'F'), 0, 1, 1'000'000, ctx, 62, 100);
        QVERIFY(!capped.ok());
    }
    // MG-057
    void probability() {
        RandomStream rng(77);
        QVERIFY(!weightedIndex({0, 0}, rng).ok());
        QVERIFY(!weightedIndex({}, rng).ok());
        QVERIFY(!weightedIndex({1, std::nan("")}, rng).ok());
        int counts[3] = {};
        for (int i = 0; i < 30000; ++i) counts[weightedIndex({1, 2, 3}, rng).value()]++;
        QVERIFY(std::abs(counts[0] / 30000.0 - 1 / 6.0) < 0.015);
        QVERIFY(std::abs(counts[2] / 30000.0 - 0.5) < 0.015);
        double sum = 0, sq = 0;
        for (int i = 0; i < 20000; ++i) { double x = sampleDistribution("gaussian", 5, 2, rng); sum += x; sq += x * x; }
        double mean = sum / 20000, var = sq / 20000 - mean * mean;
        QVERIFY(std::abs(mean - 5) < 0.05 && std::abs(std::sqrt(var) - 2) < 0.05);
        double esum = 0; for (int i = 0; i < 20000; ++i) esum += sampleDistribution("exponential", 2.0, 0, rng);
        QVERIFY(std::abs(esum / 20000 - 0.5) < 0.02);
        double psum = 0; for (int i = 0; i < 20000; ++i) psum += sampleDistribution("poisson", 3.0, 0, rng);
        QVERIFY(std::abs(psum / 20000 - 3.0) < 0.06);
        int z1 = 0; for (int i = 0; i < 10000; ++i) if (zipf(10, 1.0, rng) == 1) ++z1;
        QVERIFY(z1 > 3000 && z1 < 3800);  // H(10)=2.929 -> P(1)=0.341
        auto walk = constrainedWalk(60, 200, 55, 67, 2, 2, rng);
        QCOMPARE(walk.size(), std::size_t(201));
        int repeats = 0;
        for (std::size_t i = 1; i < walk.size(); ++i) {
            QVERIFY(walk[i] >= 55 && walk[i] <= 67);
            QVERIFY(std::abs(walk[i] - walk[i - 1]) <= 2);
            repeats = walk[i] == walk[i - 1] ? repeats + 1 : 0;
            QVERIFY(repeats < 2);
        }
        auto pn = pinkNoise(256, 8, rng);
        QCOMPARE(pn.size(), std::size_t(256));
        for (double x : pn) QVERIFY(x >= 0.0 && x <= 1.0);
    }
    // MG-058
    void ambience() {
        auto ctx = dminor();
        RandomStream rng(5);
        AmbienceSpec s; s.bars = 64;
        auto a = generateAmbience(s, ctx, rng);
        QVERIFY(a.ok());
        Tick end = ctx.barTick(64);
        for (auto& n : a.value()) { QVERIFY(n.end() <= end); QVERIFY(n.pitch >= s.low && n.pitch <= s.high); }
        for (int b = 0; b < 64; ++b) {
            int onsets = int(std::count_if(a.value().begin(), a.value().end(), [&](const Note& n) { return n.start >= ctx.barTick(b) && n.start < ctx.barTick(b + 1); }));
            QVERIFY(onsets <= int(s.maxNotesPerBar));
        }
        bool droneCoversEnd = std::any_of(a.value().begin(), a.value().end(), [&](const Note& n) { return n.end() == end; });
        QVERIFY(droneCoversEnd);
        AmbienceSpec bad = s; bad.bars = 0;
        QVERIFY(!generateAmbience(bad, ctx, rng).ok());
    }
    // MG-1108 (FB-028): the swell third follows the sounding chord, else the key scale, else is omitted; a major chord
    // or major key keeps the major tenth (0, 7, 16) of the earlier rule.
    void ambienceKeepsMode() {
        // Swells are the notes that start on a bar and last exactly four bars (drones last eight); grouped by start,
        // each group lists its intervals above the lowest note.
        auto swells = [](const Context& ctx, const std::vector<Note>& notes) {
            std::map<Tick, std::vector<int>> g;
            for (const auto& n : notes)
                if (n.duration == ctx.barTick(4) - ctx.barTick(0) && ctx.timeMap.tickToBar(n.start).tickInBar == 0) g[n.start].push_back(n.pitch);
            std::vector<std::vector<int>> out;
            for (auto& [t, ps] : g) {
                std::sort(ps.begin(), ps.end());
                std::vector<int> iv;
                for (int p : ps) iv.push_back(p - ps.front());
                out.push_back(iv);
            }
            return out;
        };
        auto run = [&](Context ctx, std::uint64_t seed) {
            RandomStream rng(seed);
            AmbienceSpec s; s.bars = 64; s.swells = 1.0;
            auto a = generateAmbience(s, ctx, rng);
            if (!a.ok()) qFatal("generateAmbience failed");
            return std::make_pair(a.value(), swells(ctx, a.value()));
        };
        const auto withChord = [](Context ctx, int root, std::vector<int> pcs, const std::string& sym) {
            ChordEvent ch; ch.start = 0; ch.duration = ctx.barTick(64); ch.symbol = sym; ch.root = root; ch.pitchClasses = std::move(pcs);
            ctx.chords = {ch};
            return ctx;
        };
        // 1. D minor without chords: no F#, every swell third is F (15 semitones above the root).
        {
            const auto [notes, sw] = run(dminor(), 11);
            QVERIFY(!sw.empty());
            for (const auto& n : notes) QVERIFY2(n.pitch % 12 != 6, "F# in a D minor ambience without chords");
            for (const auto& iv : sw) QCOMPARE(iv, (std::vector<int>{0, 7, 15}));
        }
        // 2. C major without chords: the earlier rule, root, fifth and major tenth.
        {
            Context c; c.key = {0, "major"};
            const auto [notes, sw] = run(c, 11);
            QVERIFY(!sw.empty());
            for (const auto& iv : sw) QCOMPARE(iv, (std::vector<int>{0, 7, 16}));
        }
        // 3. D minor with a D major chord sounding: the plan asked for the raised third, so F# is kept.
        {
            const auto [notes, sw] = run(withChord(dminor(), 2, {2, 6, 9}, "D"), 11);
            QVERIFY(!sw.empty());
            for (const auto& iv : sw) QCOMPARE(iv, (std::vector<int>{0, 7, 16}));
        }
        // 4. A D5 power chord in D in_sen (no third above D in the scale): root and fifth only.
        {
            Context c; c.key = {2, "in_sen"};
            const auto [notes, sw] = run(withChord(c, 2, {2, 9}, "D5"), 11);
            QVERIFY(!sw.empty());
            for (const auto& iv : sw) QCOMPARE(iv, (std::vector<int>{0, 7}));
        }
        // 5. D blues without chords (the scale has only the minor third above D): F.
        {
            Context c; c.key = {2, "blues"};
            const auto [notes, sw] = run(c, 11);
            QVERIFY(!sw.empty());
            for (const auto& iv : sw) QCOMPARE(iv, (std::vector<int>{0, 7, 15}));
        }
        // Determinism: the same seed gives the same notes.
        QVERIFY(run(dminor(), 5).first == run(dminor(), 5).first);
    }

private:
    static std::string patternFromCantor() { std::string s; for (bool b : cantorRhythm(2)) s += b ? 'x' : '.'; return s; }
};

MG_QTEST_GUILESS_MAIN(test_math, TestMath)
#include "test_math.moc"
