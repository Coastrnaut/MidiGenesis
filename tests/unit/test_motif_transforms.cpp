// MG-223 acceptance: twelve motivic transforms with hand-computed reference fixtures, lock-aware fixtures,
// semantic identities, a distinctness matrix against all other transforms (including the six existing ones)
// and twelve catalog strategies. Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>

#include "midigenesis/generators/motif_transforms.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace mt = mg::gen::motif;

namespace {

mt::Figure fig(std::vector<int> deg, std::vector<Tick> on, std::vector<Tick> dur, Tick span, std::vector<int> vel = {}, int lockedIndex = -1) {
    mt::Figure f;
    f.span = span;
    for (std::size_t i = 0; i < deg.size(); ++i)
        f.notes.push_back({deg[i], on[i], dur[i], vel.empty() ? 90 : vel[i], static_cast<int>(i) == lockedIndex});
    return f;
}
// Reference motif of the spec clarifications.
mt::Figure ref(int lockedIndex = -1) { return fig({0, 2, 1, 4}, {0, 480, 720, 960}, {480, 240, 240, 960}, 1920, {}, lockedIndex); }
mt::Figure other() { return fig({0, -1, -3, -2}, {0, 240, 480, 1440}, {240, 240, 960, 480}, 1920, {70, 70, 70, 70}); }

std::vector<int> degs(const mt::Figure& f) { std::vector<int> v; for (auto& n : f.notes) v.push_back(n.degree); return v; }
std::vector<Tick> ons(const mt::Figure& f) { std::vector<Tick> v; for (auto& n : f.notes) v.push_back(n.onset); return v; }
std::vector<Tick> durs(const mt::Figure& f) { std::vector<Tick> v; for (auto& n : f.notes) v.push_back(n.duration); return v; }
std::vector<int> vels(const mt::Figure& f) { std::vector<int> v; for (auto& n : f.notes) v.push_back(n.velocity); return v; }
std::vector<int> ivs(const mt::Figure& f) { std::vector<int> v; for (std::size_t i = 1; i < f.notes.size(); ++i) v.push_back(f.notes[i].degree - f.notes[i - 1].degree); return v; }
int motion(const mt::Figure& f) { int m = 0; for (int x : ivs(f)) m += std::abs(x); return m; }
int sgn(int x) { return (x > 0) - (x < 0); }
bool sameTiming(const mt::Figure& a, const mt::Figure& b) { return ons(a) == ons(b) && durs(a) == durs(b) && a.span == b.span; }
// Inter-onset gaps including the cyclic tail (span - last onset + first onset).
std::vector<Tick> cyclicGaps(const mt::Figure& f) {
    std::vector<Tick> g;
    for (std::size_t i = 0; i + 1 < f.notes.size(); ++i) g.push_back(f.notes[i + 1].onset - f.notes[i].onset);
    if (!f.notes.empty()) g.push_back(f.span - f.notes.back().onset + f.notes.front().onset);
    return g;
}
template <class T> bool isNontrivialRotation(const std::vector<T>& a, const std::vector<T>& b) {
    if (a.size() != b.size() || a == b) return false;
    for (std::size_t k = 1; k < a.size(); ++k) {
        std::vector<T> r(a.begin() + static_cast<std::ptrdiff_t>(k), a.end());
        r.insert(r.end(), a.begin(), a.begin() + static_cast<std::ptrdiff_t>(k));
        if (r == b) return true;
    }
    return false;
}
template <class T> bool contiguousSub(const std::vector<T>& sub, const std::vector<T>& v) {
    if (sub.size() > v.size()) return false;
    for (std::size_t s = 0; s + sub.size() <= v.size(); ++s) if (std::equal(sub.begin(), sub.end(), v.begin() + static_cast<std::ptrdiff_t>(s))) return true;
    return false;
}

// Existing MG-032/033 transforms through the Motif type (the reference motif has no rests, so this is exact).
Motif toMotif(const mt::Figure& f) {
    Motif m;
    auto g = cyclicGaps(f);
    for (std::size_t i = 0; i < f.notes.size(); ++i) { m.degrees.push_back(f.notes[i].degree); m.durations.push_back(g[i]); m.velocities.push_back(f.notes[i].velocity); }
    return m;
}

void compareFigure(const mt::Figure& got, std::vector<int> d, std::vector<Tick> o, std::vector<Tick> du, Tick span, const char* what) {
    QVERIFY2(degs(got) == d, what);
    QVERIFY2(ons(got) == o, what);
    QVERIFY2(durs(got) == du, what);
    QVERIFY2(got.span == span, what);
}

mt::Figure randomFigure(std::uint64_t seed) {
    RandomStream r(seed);
    return mt::fromMotif(makeMotif(r, r.range(3, 7), 480));
}

const std::vector<std::string> kIds = {"motif_interval_expansion", "motif_interval_contraction", "motif_pitch_rotation", "motif_rhythm_rotation",
                                       "motif_fragmentation", "motif_recombination", "motif_interpolation", "motif_metric_displacement",
                                       "motif_rational_augmentation", "motif_rational_diminution", "motif_progressive_rhythm", "motif_metric_reinterpretation"};

}  // namespace

class TestMotifTransforms : public QObject {
    Q_OBJECT
private slots:
    void referenceFixtures() {
        auto r = ref();
        compareFigure(mt::expandIntervals(r, 2.0).value(), {0, 4, 2, 8}, {0, 480, 720, 960}, {480, 240, 240, 960}, 1920, "expand");
        compareFigure(mt::contractIntervals(r, 0.5).value(), {0, 1, 0, 2}, {0, 480, 720, 960}, {480, 240, 240, 960}, 1920, "contract");
        compareFigure(mt::rotatePitches(r, 1).value(), {2, 1, 4, 0}, {0, 480, 720, 960}, {480, 240, 240, 960}, 1920, "rotatePitches");
        compareFigure(mt::rotateRhythm(r, 1).value(), {0, 2, 1, 4}, {0, 240, 480, 1440}, {240, 240, 960, 480}, 1920, "rotateRhythm");
        compareFigure(mt::fragment(r, 1, 2).value(), {2, 1}, {0, 240}, {240, 240}, 480, "fragment");
        auto rc = mt::recombine(r, other(), 2, 2).value();
        compareFigure(rc, {0, 2, 0, 1}, {0, 480, 720, 1680}, {480, 240, 960, 480}, 2160, "recombine");
        QCOMPARE(vels(rc), (std::vector<int>{90, 90, 70, 70}));
        auto ip = mt::interpolate(r, 3).value();
        compareFigure(ip, {0, 1, 2, 1, 2, 3, 4}, {0, 240, 480, 720, 800, 880, 960}, {240, 240, 240, 80, 80, 80, 960}, 1920, "interpolate");
        QCOMPARE(vels(ip), (std::vector<int>{90, 80, 90, 90, 80, 80, 90}));
        compareFigure(mt::displace(r, 240).value(), {0, 2, 1, 4}, {240, 720, 960, 1200}, {480, 240, 240, 720}, 1920, "displace");
        compareFigure(mt::augmentRational(r, 3, 2).value(), {0, 2, 1, 4}, {0, 720, 1080, 1440}, {720, 360, 360, 1440}, 2880, "augment");
        compareFigure(mt::diminishRational(r, 3, 4).value(), {0, 2, 1, 4}, {0, 360, 540, 720}, {360, 180, 180, 720}, 1440, "diminish");
        compareFigure(mt::progressiveRhythm(r, 2.0).value(), {0, 2, 1, 4}, {0, 480, 800, 1200}, {480, 320, 400, 1920}, 3120, "progressive");
        auto mr = mt::reinterpretMeter(r, {3, 3, 2}, 240).value();
        QVERIFY(sameTiming(mr, r) && degs(mr) == degs(r));
        QCOMPARE(vels(mr), (std::vector<int>{105, 75, 105, 75}));
        QCOMPARE(mt::transformCatalog().size(), std::size_t(12));
    }

    void lockAwareFixtures() {
        auto r = ref(2);  // third note (degree 1, onset 720) locked
        QCOMPARE(degs(mt::expandIntervals(r, 2.0).value()), (std::vector<int>{0, 4, 1, 7}));
        QCOMPARE(degs(mt::contractIntervals(r, 0.5).value()), (std::vector<int>{0, 1, 1, 3}));
        QCOMPARE(degs(mt::rotatePitches(r, 1).value()), (std::vector<int>{2, 4, 1, 0}));
        auto ip = mt::interpolate(r, 3).value();
        compareFigure(ip, {0, 1, 2, 1, 4}, {0, 240, 480, 720, 960}, {240, 240, 240, 240, 960}, 1920, "interpolate locked");
        QCOMPARE(vels(mt::reinterpretMeter(r, {3, 3, 2}, 240).value()), (std::vector<int>{105, 75, 90, 75}));
        auto locked = [](const Result<mt::Figure>& x) { return !x.ok() && x.error().code == "motif.locked"; };
        QVERIFY(locked(mt::rotateRhythm(r, 1)));
        QVERIFY(locked(mt::fragment(r, 1, 2)));
        QVERIFY(locked(mt::recombine(r, other(), 2, 2)));
        QVERIFY(locked(mt::displace(r, 240)));
        QVERIFY(locked(mt::augmentRational(r, 3, 2)));
        QVERIFY(locked(mt::diminishRational(r, 3, 4)));
        QVERIFY(locked(mt::progressiveRhythm(r, 2.0)));
        // transforms that reproduce the locked note are allowed
        QVERIFY(mt::fragment(r, 0, 4).ok());
        QVERIFY(mt::displace(r, 0).ok());
        // every successful result keeps the locked note identical
        for (const auto& res : {mt::expandIntervals(r, 3.0), mt::contractIntervals(r, 0.25), mt::rotatePitches(r, 2), mt::interpolate(r, 6),
                                mt::reinterpretMeter(r, {2, 2}, 240)}) {
            QVERIFY(res.ok());
            bool found = false;
            for (const auto& n : res.value().notes) found = found || (n.locked && n.degree == 1 && n.onset == 720 && n.duration == 240 && n.velocity == 90);
            QVERIFY(found);
        }
    }

    void errorPaths() {
        auto code = [](const Result<mt::Figure>& x) { return x.ok() ? std::string("ok") : x.error().code; };
        mt::Figure bad = ref(); bad.notes[1].onset = 100;  // overlaps note 0
        QCOMPARE(code(mt::expandIntervals(bad, 2.0)), std::string("motif.invalid"));
        mt::Figure empty; empty.span = 480;
        QCOMPARE(code(mt::rotateRhythm(empty, 1)), std::string("motif.invalid"));
        QCOMPARE(code(mt::expandIntervals(ref(), 0.5)), std::string("motif.bad_param"));
        QCOMPARE(code(mt::contractIntervals(ref(), 1.5)), std::string("motif.bad_param"));
        QCOMPARE(code(mt::fragment(ref(), 3, 2)), std::string("motif.bad_param"));
        QCOMPARE(code(mt::recombine(ref(), other(), 0, 2)), std::string("motif.bad_param"));
        QCOMPARE(code(mt::displace(ref(), 5000)), std::string("motif.bad_param"));
        QCOMPARE(code(mt::augmentRational(ref(), 2, 3)), std::string("motif.bad_param"));
        QCOMPARE(code(mt::augmentRational(ref(), 8, 7)), std::string("motif.inexact"));
        QCOMPARE(code(mt::diminishRational(fig({0, 1}, {0, 40}, {40, 40}, 80), 1, 2)), std::string("motif.too_short"));
        QCOMPARE(code(mt::progressiveRhythm(ref(), 3.0)), std::string("motif.bad_param"));
        QCOMPARE(code(mt::reinterpretMeter(ref(), {}, 240)), std::string("motif.bad_param"));
        // single-note motifs: rotations, interpolation and progressive rhythm are identities; impossible splits refuse
        auto one = fig({3}, {0}, {480}, 960);
        QCOMPARE(mt::rotatePitches(one, 1).value(), one);
        QCOMPARE(mt::rotateRhythm(one, 1).value(), one);
        QCOMPARE(mt::interpolate(one, 3).value(), one);
        QCOMPARE(mt::progressiveRhythm(one, 2.0).value(), one);
        QCOMPARE(mt::expandIntervals(one, 2.0).value(), one);
        QCOMPARE(code(mt::recombine(ref(), one, 1, 1)), std::string("motif.bad_param"));
        QCOMPARE(code(mt::fragment(one, 0, 2)), std::string("motif.bad_param"));
        QVERIFY(degs(mt::reinterpretMeter(one, {3}, 240).value()) == degs(one));
    }

    void identitiesOnRandomMotifs() {
        for (std::uint64_t s = 1; s <= 50; ++s) {
            auto m = randomFigure(s);
            QVERIFY(mt::validate(m).ok());
            std::size_t n = m.notes.size();
            QCOMPARE(mt::expandIntervals(m, 1.0).value(), m);
            QCOMPARE(mt::contractIntervals(m, 1.0).value(), m);
            for (double f : {1.5, 2.0, 3.0}) {
                auto e = mt::expandIntervals(m, f).value();
                auto a = ivs(m), b = ivs(e);
                for (std::size_t i = 0; i < a.size(); ++i) { QCOMPARE(sgn(b[i]), sgn(a[i])); QVERIFY(std::abs(b[i]) >= std::abs(a[i])); }
                QVERIFY(sameTiming(e, m));
            }
            auto c = mt::contractIntervals(m, 0.5).value();
            for (std::size_t i = 0; i < ivs(m).size(); ++i) { QCOMPARE(sgn(ivs(c)[i]), sgn(ivs(m)[i])); QVERIFY(std::abs(ivs(c)[i]) <= std::abs(ivs(m)[i])); }
            QCOMPARE(mt::rotatePitches(m, static_cast<int>(n)).value(), m);
            auto rp = mt::rotatePitches(m, 1).value();
            auto d1 = degs(m), d2 = degs(rp); std::sort(d1.begin(), d1.end()); std::sort(d2.begin(), d2.end());
            QVERIFY(d1 == d2 && sameTiming(rp, m));
            QCOMPARE(mt::rotateRhythm(m, static_cast<int>(n)).value(), m);
            auto rr = mt::rotateRhythm(m, 1).value();
            QVERIFY(degs(rr) == degs(m) && rr.span == m.span);
            auto g1 = durs(m), g2 = durs(rr); std::sort(g1.begin(), g1.end()); std::sort(g2.begin(), g2.end());
            QVERIFY(g1 == g2);
            QCOMPARE(mt::fragment(m, 0, n).value(), m);
            for (std::size_t k = 1; k < n; ++k) QCOMPARE(mt::recombine(m, m, k, k).value(), m);
            auto ip = mt::interpolate(m, 6).value();
            QVERIFY(ip.span == m.span && ip.notes.size() >= n);
            for (const auto& x : m.notes) {
                bool kept = false;
                for (const auto& y : ip.notes) kept = kept || (y.onset == x.onset && y.degree == x.degree);
                QVERIFY(kept);
            }
            QCOMPARE(mt::displace(m, 0).value(), m);
            QCOMPARE(mt::displace(m, m.span).value(), m);
            QCOMPARE(mt::augmentRational(m, 1, 1).value(), m);
            QCOMPARE(mt::diminishRational(mt::augmentRational(m, 3, 2).value(), 2, 3).value(), m);
            QCOMPARE(mt::progressiveRhythm(m, 1.0).value(), m);
            auto once = mt::reinterpretMeter(m, {3, 3, 2}, 240).value();
            QCOMPARE(mt::reinterpretMeter(once, {3, 3, 2}, 240).value(), once);
            QVERIFY(sameTiming(once, m) && degs(once) == degs(m));
        }
        auto step = fig({0, 1, 2, 1}, {0, 480, 960, 1440}, {480, 480, 480, 480}, 1920);
        QCOMPARE(mt::interpolate(step, 3).value(), step);
    }

    void distinctnessMatrix() {
        auto p = ref();
        std::vector<std::pair<std::string, mt::Figure>> outs = {
            {"expand", mt::expandIntervals(p, 2.0).value()}, {"contract", mt::contractIntervals(p, 0.5).value()},
            {"rotate_pitch", mt::rotatePitches(p, 1).value()}, {"rotate_rhythm", mt::rotateRhythm(p, 1).value()},
            {"fragment", mt::fragment(p, 1, 2).value()}, {"recombine", mt::recombine(p, other(), 2, 2).value()},
            {"interpolate", mt::interpolate(p, 3).value()}, {"displace", mt::displace(p, 240).value()},
            {"augment", mt::augmentRational(p, 3, 2).value()}, {"diminish", mt::diminishRational(p, 3, 4).value()},
            {"progressive", mt::progressiveRhythm(p, 2.0).value()}, {"reinterpret", mt::reinterpretMeter(p, {3, 3, 2}, 240).value()},
        };
        Motif pm = toMotif(p);
        for (auto [name, m] : std::vector<std::pair<std::string, Motif>>{{"old_invert", invert(pm)}, {"old_retrograde", retrograde(pm)}, {"old_augment2", augment(pm, 2)},
                                                                        {"old_diminish2", diminish(pm, 2).value()}, {"old_transpose", transpose(pm, 1)}, {"old_sequence", sequence(pm, 1, 2)}})
            outs.push_back({name, mt::fromMotif(m)});
        QCOMPARE(outs.size(), std::size_t(18));
        auto uniformScale = [&](const mt::Figure& o, bool up) {
            if (o.notes.size() != p.notes.size() || degs(o) != degs(p)) return false;
            double r = double(o.span) / double(p.span);
            if (up ? !(r > 1.0) : !(r < 1.0)) return false;
            double inv = up ? r : 1.0 / r;
            if (std::abs(inv - std::round(inv)) < 1e-9) return false;  // integer factors are the existing transforms
            for (std::size_t i = 0; i < o.notes.size(); ++i)
                if (std::abs(double(o.notes[i].onset) - r * double(p.notes[i].onset)) > 1e-9 || std::abs(double(o.notes[i].duration) - r * double(p.notes[i].duration)) > 1e-9) return false;
            return true;
        };
        std::map<std::string, std::function<bool(const mt::Figure&)>> inv = {
            {"expand", [&](const mt::Figure& o) { if (!sameTiming(o, p)) return false; auto a = ivs(p), b = ivs(o); for (std::size_t i = 0; i < a.size(); ++i) if (sgn(a[i]) != sgn(b[i])) return false; return motion(o) > motion(p) && o.notes[0].degree == p.notes[0].degree; }},
            {"contract", [&](const mt::Figure& o) { if (!sameTiming(o, p)) return false; auto a = ivs(p), b = ivs(o); for (std::size_t i = 0; i < a.size(); ++i) if (sgn(a[i]) != sgn(b[i])) return false; return motion(o) < motion(p); }},
            {"rotate_pitch", [&](const mt::Figure& o) { return sameTiming(o, p) && isNontrivialRotation(degs(p), degs(o)); }},
            {"rotate_rhythm", [&](const mt::Figure& o) { return degs(o) == degs(p) && o.span == p.span && isNontrivialRotation(cyclicGaps(p), cyclicGaps(o)); }},
            {"fragment", [&](const mt::Figure& o) { return o.notes.size() < p.notes.size() && o.notes.size() >= 2 && o.notes[0].onset == 0 && contiguousSub(ivs(o), ivs(p)) && contiguousSub(durs(o), durs(p)); }},
            {"recombine", [&](const mt::Figure& o) {
                 if (o.notes.size() != p.notes.size() || degs(o) == degs(p)) return false;
                 for (std::size_t i = 0; i < 2; ++i) if (o.notes[i].degree != p.notes[i].degree || o.notes[i].onset != p.notes[i].onset || o.notes[i].duration != p.notes[i].duration) return false;
                 return true; }},
            {"interpolate", [&](const mt::Figure& o) {
                 if (o.notes.size() <= p.notes.size() || o.span != p.span) return false;
                 for (const auto& x : p.notes) { bool k = false; for (const auto& y : o.notes) k = k || (y.onset == x.onset && y.degree == x.degree); if (!k) return false; }
                 return true; }},
            {"displace", [&](const mt::Figure& o) {
                 if (o.span != p.span || o.notes.size() != p.notes.size()) return false;
                 // every probe note reappears with its own degree at (onset + c) mod span for one common shift c != 0
                 for (Tick c = 1; c < p.span; ++c) {
                     bool all = true;
                     for (const auto& x : p.notes) {
                         bool k = false;
                         for (const auto& y : o.notes) k = k || (y.onset == (x.onset + c) % p.span && y.degree == x.degree);
                         all = all && k;
                     }
                     if (all) return true;
                 }
                 return false; }},
            {"augment", [&](const mt::Figure& o) { return uniformScale(o, true); }},
            {"diminish", [&](const mt::Figure& o) { return uniformScale(o, false); }},
            {"progressive", [&](const mt::Figure& o) {
                 if (degs(o) != degs(p)) return false;
                 auto a = cyclicGaps(p), b = cyclicGaps(o);
                 std::vector<double> q; for (std::size_t i = 0; i + 1 < a.size(); ++i) q.push_back(double(b[i]) / double(a[i]));
                 q.push_back(double(o.span - o.notes.back().onset) / double(p.span - p.notes.back().onset));
                 bool inc = true; for (std::size_t i = 1; i < q.size(); ++i) inc = inc && q[i] > q[i - 1];
                 return inc; }},
            {"reinterpret", [&](const mt::Figure& o) {
                 if (!sameTiming(o, p) || degs(o) != degs(p) || vels(o) == vels(p)) return false;
                 for (int v : vels(o)) if (v != 75 && v != 105) return false;
                 return true; }},
        };
        for (const auto& [name, pred] : inv) {
            for (const auto& [oname, o] : outs) {
                bool holds = pred(o);
                QVERIFY2(holds == (oname == name), (name + " invariant vs " + oname + (holds ? " holds" : " fails")).c_str());
            }
        }
    }

    void strategiesValidDeterministicAndDocumented() {
        const auto& reg = GeneratorRegistry::builtin();
        for (const auto& id : kIds) {
            auto info = reg.info(id);
            QVERIFY2(info.ok(), id.c_str());
            QCOMPARE(info.value().category, std::string("motif"));
            QCOMPARE(info.value().version, 1);
            QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
        }
        for (const auto& ni : standardInputs()) {
            for (const auto& id : kIds) {
                std::set<std::string> fps;
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    auto n = run(id, ni.in, seed);
                    std::string tag = id + " @ " + ni.name + " seed " + std::to_string(seed);
                    QVERIFY2(!n.empty(), tag.c_str());
                    auto bad = basicViolations(ni.in, n);
                    QVERIFY2(bad.empty(), (tag + ": " + bad).c_str());
                    QCOMPARE(run(id, ni.in, seed), n);
                    fps.insert(catalogFingerprint(n));
                }
                QVERIFY2(fps.size() >= 4, (id + " @ " + ni.name).c_str());
            }
        }
    }

    // The first statement is the seed motif and the second is its documented transform (pitch classes and timing).
    void secondStatementIsTheTransformOfTheSeed() {
        auto in = standardInputs().front().in;
        Tick bar = in.ctx.timeMap.ticksPerBar(0), beat = in.ctx.beatTicks(0);
        for (const auto& id : kIds) {
            for (std::uint64_t seed = 1; seed <= 3; ++seed) {
                RandomStream rng = RandomStream(seed).substream(id);
                auto s = mt::fromMotif(makeMotif(rng, 5, beat));
                Result<mt::Figure> t = mt::Figure{};
                std::size_t n = s.notes.size();
                if (id == "motif_interval_expansion") t = mt::expandIntervals(s, 1.5);
                else if (id == "motif_interval_contraction") t = mt::contractIntervals(s, 0.5);
                else if (id == "motif_pitch_rotation") t = mt::rotatePitches(s, 1);
                else if (id == "motif_rhythm_rotation") t = mt::rotateRhythm(s, 1);
                else if (id == "motif_fragmentation") t = mt::fragment(s, 0, n - 1);
                else if (id == "motif_recombination") { auto o = mt::fromMotif(makeMotif(rng, 5, beat)); t = mt::recombine(s, o, n / 2, o.notes.size() / 2); }
                else if (id == "motif_interpolation") t = mt::interpolate(s, 3);
                else if (id == "motif_metric_displacement") t = mt::displace(s, (beat / 2) % s.span);
                else if (id == "motif_rational_augmentation") t = mt::augmentRational(s, 3, 2);
                else if (id == "motif_rational_diminution") t = mt::diminishRational(s, 3, 4);
                else if (id == "motif_progressive_rhythm") t = mt::progressiveRhythm(s, 2.0);
                else t = mt::reinterpretMeter(s, {3, 3, 2}, beat / 2);
                QVERIFY2(t.ok(), id.c_str());
                auto out = run(id, in, seed);
                Tick bStart = ((s.span + bar - 1) / bar) * bar;
                auto check = [&](const mt::Figure& f, Tick start, const char* which) {
                    auto expected = mt::place(f, start, in.ctx, 72);
                    for (const auto& e : expected) {
                        if (e.start >= in.ctx.barTick(in.bars)) continue;
                        bool found = false;
                        for (const auto& x : out) found = found || (x.start == e.start && theory::pc(x.pitch) == theory::pc(e.pitch) && x.velocity == e.velocity &&
                                                                    (x.duration == e.duration || x.end() == in.ctx.barTick(in.bars)));
                        QVERIFY2(found, (id + " " + which + " statement note missing at " + std::to_string(e.start)).c_str());
                    }
                };
                check(s, 0, "seed");
                check(t.value(), bStart, "transformed");
            }
        }
    }

    void catalogCountsTowardTransformTarget() {
        // 6 existing (invert, retrograde, augment, diminish, transpose, sequence) + 12 new
        QCOMPARE(6 + mt::transformCatalog().size(), std::size_t(18));
        std::set<std::string> ids;
        for (const auto& t : mt::transformCatalog()) { QVERIFY(ids.insert(t.id).second); QVERIFY(!t.identity.empty()); }
    }

    void baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }
};

MG_QTEST_GUILESS_MAIN(test_motif_transforms, TestMotifTransforms)
#include "test_motif_transforms.moc"
