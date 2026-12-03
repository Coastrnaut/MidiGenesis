// MG-242 acceptance: five spectral and acoustic mapping strategies with controlled pitch quantization. The acoustic
// computations are checked against reference formulas and constants written independently here (equal temperament
// with A4 = 440 Hz, the 1901.955-cent third harmonic, stiff-string partials, ideal-string mode shapes, beats), and each
// strategy's notes must satisfy an exact rule recomputed here from those formulas over seeds and metres; each rule
// fails for the other strategies and for existing spectral, rhythm and contour strategies. Written before the
// implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <functional>
#include <map>
#include <numeric>
#include <set>

#include "midigenesis/generators/spectral_mappings.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace sac = mg::gen::sac;

namespace {

const double kPi = 3.14159265358979323846;
const std::vector<std::string> kIds = {"sa_partial_ranking", "sa_inharmonic_partials", "sa_modal_contour",
                                       "sa_interference_rhythm", "sa_beat_accents"};
const std::vector<std::string> kExisting = {"harmonic_series_melody", "shepard_ascent", "rg_cross_rhythm",
                                            "polyrhythm_layers", "fourier_contour", "contour_wave"};

// ---- independent reference computations ----
double refHz(double m) { return 440.0 * std::exp2((m - 69.0) / 12.0); }
double refNoteReal(double hz) { return 69.0 + 12.0 * std::log2(hz / 440.0); }
struct RefPartial { int n; int note; };
// Partials 1..64 of f0 (stiffness B), nearest note in [low, high] within 30 cents, first partial per note.
std::vector<RefPartial> refAdmissible(double f0, double B, int low, int high) {
    std::vector<RefPartial> v;
    std::set<int> seen;
    for (int n = 1; n <= 64; ++n) {
        double hz = n * f0 * std::sqrt(1.0 + B * n * n);
        double m = refNoteReal(hz);
        int note = static_cast<int>(std::floor(m + 0.5));
        if (note < low || note > high || std::abs(100.0 * (m - note)) > 30.0 || seen.count(note)) continue;
        seen.insert(note);
        v.push_back({n, note});
    }
    return v;
}

Tick halfBeat(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar) / 2; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
int perBar(const StrategyInput& in) { return static_cast<int>((barStart(in, 1) - barStart(in, 0)) / halfBeat(in)); }
std::vector<int> scaleIn(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
int rankOf(const std::vector<int>& sp, int p) { auto it = std::find(sp.begin(), sp.end(), p); return it == sp.end() ? -1 : static_cast<int>(it - sp.begin()); }
int rootPcAt(const StrategyInput& in, Tick t) { return chordPcs(in, t)[0]; }
// In-register note with pitch class pc nearest (low + high) / 2, ties lower.
int nearMiddle(const StrategyInput& in, int pcl) {
    int best = -1;
    double mid = (in.low + in.high) / 2.0;
    for (int p = in.low; p <= in.high; ++p)
        if (theory::pc(p) == pcl && (best < 0 || std::abs(p - mid) < std::abs(best - mid))) best = p;
    return best;
}
int fundamental(int rootPc, int low) {
    int best = -1;
    for (int p = 0; p <= low - 24; ++p) if (theory::pc(p) == rootPc) best = p;
    return best;
}
// One note per half beat, contiguous; returns false otherwise.
bool oneEachHalfBeat(const StrategyInput& in, const std::vector<Note>& v) {
    Tick h = halfBeat(in);
    int S = perBar(in) * in.bars;
    if (static_cast<int>(v.size()) != S) return false;
    for (int k = 0; k < S; ++k) if (v[static_cast<std::size_t>(k)].start != barStart(in, 0) + k * h || v[static_cast<std::size_t>(k)].duration != h) return false;
    return true;
}
bool legatoCover(const StrategyInput& in, const std::vector<Note>& v) {
    Tick t = barStart(in, 0);
    for (const auto& n : v) { if (n.start != t || n.duration <= 0) return false; t = n.end(); }
    return t == barStart(in, in.bars);
}

std::string genericViolation(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars), h = halfBeat(in);
    Tick prevEnd = t0;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if ((n.start - t0) % h != 0) return "off the half-beat grid";
        if (n.start < prevEnd) return "overlap (not monophonic)";
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        prevEnd = n.end();
    }
    return {};
}

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["sa_partial_ranking"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        if (!oneEachHalfBeat(in, v)) return false;
        int N = perBar(in);
        for (int b = 0; b < in.bars; ++b) {
            int p0 = fundamental(rootPcAt(in, barStart(in, b)), in.low);
            if (p0 < 0) return false;
            auto A = refAdmissible(refHz(p0), 0.0, in.low, in.high);
            bool any = false;
            for (int c = 3; c <= std::min<int>(8, static_cast<int>(A.size())) && !any; ++c) {
                bool ok = true;
                for (int j = 0; j < N && ok; ++j) {
                    const Note& n = v[static_cast<std::size_t>(b * N + j)];
                    const auto& a = A[static_cast<std::size_t>(j % c)];
                    int vel = 40 + static_cast<int>(std::lround(80.0 * A[0].n / a.n));
                    ok = n.pitch == a.note && n.velocity == vel;
                }
                any = ok;
            }
            if (!any) return false;
        }
        return true;
    };
    m["sa_inharmonic_partials"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        if (!oneEachHalfBeat(in, v)) return false;
        int N = perBar(in);
        for (double B : {0.0004, 0.0008, 0.0016}) {
            bool all = true;
            for (int b = 0; b < in.bars && all; ++b) {
                int p0 = fundamental(rootPcAt(in, barStart(in, b)), in.low);
                auto A = refAdmissible(refHz(p0), B, in.low, in.high);
                int L = static_cast<int>(A.size());
                if (L < 2) { all = false; break; }
                bool any = false;
                for (int o = 0; o < L && !any; ++o) {
                    bool ok = true;
                    for (int j = 0; j < N && ok; ++j) {
                        const Note& n = v[static_cast<std::size_t>(b * N + j)];
                        int idx = (o + j) % L;
                        ok = n.pitch == A[static_cast<std::size_t>(idx)].note && n.velocity == (idx == 0 ? 84 : 70);
                    }
                    any = ok;
                }
                all = any;
            }
            if (all) return true;
        }
        return false;
    };
    m["sa_modal_contour"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        if (!oneEachHalfBeat(in, v)) return false;
        auto sp = scaleIn(in);
        int P = static_cast<int>(sp.size()), N = perBar(in), mid = (P - 1) / 2, A = std::min(mid, P - 1 - mid);
        for (int b = 0; b < in.bars; ++b) {
            double tf = std::cos(2.0 * kPi * (b + 0.5) / 8.0);
            bool any = false;
            for (int n = 1; n <= 3 && !any; ++n) {
                bool ok = true;
                for (int j = 0; j < N && ok; ++j) {
                    double u = std::sin(n * kPi * ((j + 0.5) / N)) * tf;
                    int r = mid + static_cast<int>(std::lround(A * u));
                    int vel = 50 + static_cast<int>(std::lround(60.0 * std::abs(u)));
                    const Note& x = v[static_cast<std::size_t>(b * N + j)];
                    ok = rankOf(sp, x.pitch) == r && x.velocity == vel;
                }
                any = ok;
            }
            if (!any) return false;
        }
        return true;
    };
    m["sa_interference_rhythm"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        if (!legatoCover(in, v)) return false;
        Tick h = halfBeat(in), t0 = barStart(in, 0);
        int S = perBar(in) * in.bars;
        for (auto [a, b] : std::vector<std::pair<int, int>>{{2, 3}, {3, 4}, {3, 5}, {2, 5}, {4, 5}}) {
            std::vector<int> on;
            for (int k = 0; k < S; ++k) if (k % a == 0 || k % b == 0) on.push_back(k);
            if (on.size() != v.size()) continue;
            bool ok = true;
            for (std::size_t i = 0; i < on.size() && ok; ++i) {
                const Note& n = v[i];
                int k = on[i];
                if (n.start != t0 + k * h) { ok = false; break; }
                auto pcs = chordPcs(in, n.start);
                bool A = k % a == 0, Bq = k % b == 0;
                int want = A && Bq ? nearMiddle(in, pcs[0]) : (A ? nearMiddle(in, pcs[1]) : nearMiddle(in, pcs[2]));
                int vel = A && Bq ? 110 : (A ? 80 : 72);
                ok = n.pitch == want && n.velocity == vel;
            }
            if (ok) return true;
        }
        return false;
    };
    m["sa_beat_accents"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        if (!oneEachHalfBeat(in, v)) return false;
        Tick h = halfBeat(in);
        for (int c : {3, 5, 8})
            for (double phi0 : {0.0, 0.25, 0.5, 0.75}) {
                double phi = phi0;
                bool ok = true;
                for (const auto& n : v) {
                    int want = nearMiddle(in, rootPcAt(in, n.start));
                    int vel = 30 + static_cast<int>(std::lround(90.0 * std::abs(std::cos(kPi * phi))));
                    if (n.pitch != want || n.velocity != vel) { ok = false; break; }
                    double f = refHz(want);
                    double df = std::abs(f * std::exp2(c / 1200.0) - f);
                    double secs = static_cast<double>(h) / in.ctx.timeMap.ppq() * 60.0 / in.ctx.timeMap.bpmAt(n.start);
                    phi += df * secs;
                }
                if (ok) return true;
            }
        return false;
    };
    return m;
}

StrategyInput mkInput(Context c, int low = 60, int high = 91, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Lead; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext())},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}))},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}))},
            {"narrow_60_72", mkInput(catalogFixtureContext(), 60, 72)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}))}};
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestSpectralMappings : public QObject {
    Q_OBJECT
private slots:
    void referenceFrequencies();
    void quantizationIsControlled();
    void partialsAndModes();
    void admissibleListsMatchReference();
    void registryContracts();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestSpectralMappings::referenceFrequencies() {
    QCOMPARE(sac::noteFrequency(69), 440.0);
    QVERIFY(std::abs(sac::noteFrequency(60) - 261.6256) < 5e-5);
    QVERIFY(std::abs(sac::noteFrequency(81) - 880.0) < 1e-9);
    for (int m = 0; m < 127; ++m) {
        QVERIFY(std::abs(sac::noteFrequency(m + 1) / sac::noteFrequency(m) - std::pow(2.0, 1.0 / 12.0)) < 1e-12);
        QVERIFY(std::abs(sac::noteFrequency(m) / refHz(m) - 1.0) < 1e-12);
    }
    QCOMPARE(sac::beatFrequency(440.0, 441.0), 1.0);
    QCOMPARE(sac::beatFrequency(441.0, 440.0), 1.0);
}

void TestSpectralMappings::quantizationIsControlled() {
    // third harmonic: 1200 log2 3 = 1901.955 cents = 19 semitones + 1.955 cents
    for (int m = 24; m <= 60; ++m) {
        auto q = sac::quantize(3.0 * sac::noteFrequency(m));
        QCOMPARE(q.note, m + 19);
        QVERIFY(std::abs(q.cents - 1.955) < 1e-3);
    }
    auto fifth = sac::quantize(5.0 * sac::noteFrequency(36));  // fifth harmonic: 2786.314 cents = 28 st - 13.686
    QCOMPARE(fifth.note, 64);
    QVERIFY(std::abs(fifth.cents + 13.686) < 1e-3);
    for (int i = 0; i < 2000; ++i) {  // sweep 30 Hz .. 4 kHz
        double hz = 30.0 * std::pow(4000.0 / 30.0, i / 1999.0);
        auto q = sac::quantize(hz);
        QVERIFY(q.cents >= -50.0 && q.cents < 50.0 + 1e-9);
        QCOMPARE(q.note, static_cast<int>(std::floor(refNoteReal(hz) + 0.5)));
    }
}

void TestSpectralMappings::partialsAndModes() {
    double f0 = sac::noteFrequency(33);
    for (int n = 1; n <= 64; ++n) {
        QCOMPARE(sac::partialFrequency(f0, n, 0.0), n * f0);
        for (double B : sac::stiffnessFixture()) {
            double ref = n * f0 * std::sqrt(1.0 + B * n * n);
            QVERIFY(std::abs(sac::partialFrequency(f0, n, B) / ref - 1.0) < 1e-12);
            QVERIFY(sac::partialFrequency(f0, n, B) > n * f0);  // stiffness stretches every partial upward
        }
    }
    QCOMPARE(sac::stiffnessFixture(), (std::vector<double>{0.0004, 0.0008, 0.0016}));
    QCOMPARE(sac::detuningCents(), (std::vector<int>{3, 5, 8}));
    QCOMPARE(sac::initialPhases(), (std::vector<double>{0.0, 0.25, 0.5, 0.75}));
    QCOMPARE(sac::periodPairs().size(), std::size_t(5));
    for (auto [a, b] : sac::periodPairs()) QCOMPARE(std::gcd(a, b), 1);  // coprime: coincidences every a b steps
    for (int n = 1; n <= 3; ++n) {
        QVERIFY(std::abs(sac::modeShape(n, 0.0)) < 1e-12);  // fixed ends
        QVERIFY(std::abs(sac::modeShape(n, 1.0)) < 1e-12);
        for (int j = 0; j <= 20; ++j) QVERIFY(std::abs(sac::modeShape(n, j / 20.0) - std::sin(n * kPi * j / 20.0)) < 1e-12);
    }
    QCOMPARE(sac::virtualFundamental(2, 60), 26);  // D below 36
    QCOMPARE(sac::virtualFundamental(0, 60), 36);
    QCOMPARE(sac::virtualFundamental(11, 30), -1);  // no B at or below 6
}

void TestSpectralMappings::admissibleListsMatchReference() {
    for (int low : {55, 60})
        for (int high : {low + 12, low + 31})
            for (int r = 0; r < 12; ++r)
                for (double B : {0.0, 0.0004, 0.0008, 0.0016}) {
                    double f0 = sac::noteFrequency(sac::virtualFundamental(r, low));
                    auto a = sac::admissiblePartials(f0, B, low, high);
                    auto ref = refAdmissible(f0, B, low, high);
                    QCOMPARE(a.size(), ref.size());
                    for (std::size_t i = 0; i < a.size(); ++i) {
                        QCOMPARE(a[i].n, ref[i].n);
                        QCOMPARE(a[i].note, ref[i].note);
                        QVERIFY(std::abs(a[i].cents) <= 30.0);
                    }
                    if (B == 0.0) QVERIFY(a.size() >= 3);  // even a 12-semitone register holds three partials
                    else QVERIFY(a.size() >= 2);
                }
    // Convergence T015: the lower bound holds for every valid 12-semitone register, so "too few admissible partials"
    // is a defensive branch that valid inputs never reach.
    for (int low = 35; low <= 115; ++low)
        for (int r = 0; r < 12; ++r) {
            double f0 = sac::noteFrequency(sac::virtualFundamental(r, low));
            QVERIFY(refAdmissible(f0, 0.0, low, low + 12).size() >= 3);
            for (double B : sac::stiffnessFixture()) QVERIFY(refAdmissible(f0, B, low, low + 12).size() >= 2);
        }
}

void TestSpectralMappings::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("spectral"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Lead);
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
}

void TestSpectralMappings::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto e = genericViolation(ni.in, run(id, ni.in, seed));
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestSpectralMappings::propertiesHoldAcrossSeedsAndContexts() {
    auto props = properties();
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto v = run(id, ni.in, seed);
                QVERIFY2(props.at(id)(ni.in, v), (id + " property fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                QCOMPARE(run(id, ni.in, seed), v);
                fps.insert(catalogFingerprint(v));
            }
            QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
}

void TestSpectralMappings::propertyMatrixSeparatesStrategies() {
    auto props = properties();
    std::vector<std::string> others = kIds;
    others.insert(others.end(), kExisting.begin(), kExisting.end());
    for (const auto& id : kIds)
        for (const auto& o : others) {
            if (o == id) continue;
            int holds = 0, total = 0;
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += props.at(id)(ni.in, run(o, ni.in, seed)) ? 1 : 0;
            QVERIFY2(holds < total, (id + " property also holds for " + o).c_str());
        }
}

void TestSpectralMappings::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1)), std::string("spectral.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("spectral.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1025)), std::string("spectral.budget"));  // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 2)), std::string("ok"));
    }
    // register 20..40: no virtual fundamental two octaves below 20 for the partial strategies
    auto low = mkInput(catalogFixtureContext(), 20, 40);
    for (const auto& id : kIds) {
        bool partial = id == "sa_partial_ranking" || id == "sa_inharmonic_partials";
        QCOMPARE(err(id, low), std::string(partial ? "spectral.infeasible" : "ok"));
    }
    RandomStream rng(1);
    auto u = sac::spectralMappingStrategy("sa_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "spectral.unknown_strategy");
}

void TestSpectralMappings::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(sac::spectralMappingStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestSpectralMappings::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_spectral_mappings, TestSpectralMappings)
#include "test_spectral_mappings.moc"
