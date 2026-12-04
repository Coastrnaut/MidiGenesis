// MG-236 acceptance: six arpeggio extensions with exact order and duration properties. The round-1 audit found 40
// near-duplicate arpeggio pairs because its profiles ignore note order (docs/lab/engineering/benchmarks/round1-audit.md), so this
// suite demonstrates semantic distinctness two ways: (1) each strategy's order/duration property, read from notes and
// context and written here independently, holds for it and fails for the other five and for all eight arp_*
// strategies; (2) an order-aware descriptor (signed interval classes, direction-run lengths, inter-onset steps,
// notes per onset) separates every new strategy from every arp_* strategy and from each other on the catalog fixture.
// Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>

#include "midigenesis/generators/arpeggio_extensions.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace ax = mg::gen::arpx;

namespace {

const std::vector<std::string> kIds = {"ax_pendulum_skip", "ax_alternating_inversion", "ax_rhythmic_mask",
                                       "ax_register_exchange", "ax_interleaved_sets", "ax_phase_shift"};
const std::vector<std::string> kExisting = {"arp_up", "arp_down", "arp_updown", "arp_downup", "arp_converge", "arp_diverge", "arp_random", "arp_evolving"};

int pcOf(int p) { return ((p % 12) + 12) % 12; }
int sgn(int x) { return (x > 0) - (x < 0); }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
Tick barLen(const StrategyInput& in) { return barStart(in, 1) - barStart(in, 0); }
// Step: a sixteenth (beat / 4), or beat / 2 in compound metres (6, 9 or 12 over 8).
Tick stepOf(const StrategyInput& in) {
    auto m = in.ctx.timeMap.meterAtBar(in.startBar);
    Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
    bool compound = m.denominator == 8 && (m.numerator == 6 || m.numerator == 9 || m.numerator == 12);
    return compound ? beat / 2 : beat / 4;
}
int stepsPerBar(const StrategyInput& in) { return static_cast<int>(barLen(in) / stepOf(in)); }
int totalSteps(const StrategyInput& in) { return stepsPerBar(in) * in.bars; }
int rootAt(const StrategyInput& in, Tick t) { const ChordEvent* c = in.ctx.chordAt(t); return c ? pcOf(c->root) : pcOf(in.ctx.key.tonic); }
std::vector<int> tones(const StrategyInput& in, Tick t, int lo, int hi) {
    std::vector<int> v;
    for (int p = lo; p <= hi; ++p) if (chordTone(in, t, p)) v.push_back(p);
    return v;
}
std::vector<int> ladderAt(const StrategyInput& in, Tick t) { return tones(in, t, in.low, in.low + 23); }
std::vector<int> lowZoneAt(const StrategyInput& in, Tick t) { return tones(in, t, in.low, in.low + 11); }
std::vector<int> highZoneAt(const StrategyInput& in, Tick t) { return tones(in, t, in.low + 12, in.low + 23); }
int rankIn(const std::vector<int>& v, int p) { auto it = std::find(v.begin(), v.end(), p); return it == v.end() ? -1 : static_cast<int>(it - v.begin()); }

// step index -> notes (sorted by pitch); -1 key collects off-grid notes
std::map<int, std::vector<Note>> byStep(const StrategyInput& in, const std::vector<Note>& v) {
    std::map<int, std::vector<Note>> m;
    Tick t0 = barStart(in, 0), s = stepOf(in);
    for (const auto& n : v) m[(n.start - t0) % s == 0 ? static_cast<int>((n.start - t0) / s) : -1].push_back(n);
    for (auto& [k, ns] : m) std::sort(ns.begin(), ns.end(), [](const Note& a, const Note& b) { return a.pitch < b.pitch; });
    return m;
}
// Monophonic: one note on every step k in [0, total), returns pitches or empty on mismatch.
std::vector<Note> everyStepMono(const StrategyInput& in, const std::vector<Note>& v) {
    auto m = byStep(in, v);
    std::vector<Note> out;
    if (m.count(-1) || m.size() != static_cast<std::size_t>(totalSteps(in))) return {};
    for (int k = 0; k < totalSteps(in); ++k) {
        auto it = m.find(k);
        if (it == m.end() || it->second.size() != 1) return {};
        out.push_back(it->second[0]);
    }
    return out;
}

std::string genericViolation(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars), s = stepOf(in);
    std::set<std::pair<Tick, int>> seen;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if ((n.start - t0) % s != 0) return "off the step grid";
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        if (!seen.insert({n.start, n.pitch}).second) return "duplicate pitch at an onset";
    }
    return {};
}

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["ax_pendulum_skip"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto mono = everyStepMono(in, v);
        if (mono.empty()) return false;
        std::vector<int> idx;
        int n = 0;
        for (const auto& x : mono) {
            auto L = ladderAt(in, x.start);
            n = static_cast<int>(L.size());
            int r = rankIn(L, x.pitch);
            if (r < 0 || x.duration != 3 * stepOf(in) / 4) return false;
            idx.push_back(r);
        }
        std::vector<int> tops, bottoms;
        for (std::size_t j = 1; j < idx.size(); ++j) if (std::abs(idx[j] - idx[j - 1]) != 1) return false;
        for (std::size_t j = 1; j + 1 < idx.size(); ++j) {
            if (idx[j] > idx[j - 1] && idx[j] > idx[j + 1]) tops.push_back(idx[j]);
            if (idx[j] < idx[j - 1] && idx[j] < idx[j + 1]) bottoms.push_back(idx[j]);
        }
        if (tops.size() < 2 || bottoms.size() < 2) return false;
        for (std::size_t j = 0; j < tops.size(); ++j) if ((tops[j] != n - 1 && tops[j] != n - 2) || (j && tops[j] == tops[j - 1])) return false;
        for (std::size_t j = 0; j < bottoms.size(); ++j) if ((bottoms[j] != 0 && bottoms[j] != 1) || (j && bottoms[j] == bottoms[j - 1])) return false;
        return true;
    };
    m["ax_alternating_inversion"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto mono = everyStepMono(in, v);
        if (mono.empty()) return false;
        int N = stepsPerBar(in), oddBass = -1;
        for (int b = 0; b < in.bars; ++b) {
            Tick bs = barStart(in, b);
            int m = static_cast<int>(chordPcs(in, bs).size()), r = rootAt(in, bs);
            for (int c = 0; c * m < N; ++c) {
                int len = std::min(m, N - c * m);
                std::set<int> pcs;
                const Note& first = mono[static_cast<std::size_t>(b * N + c * m)];
                for (int x = 0; x < len; ++x) {
                    const Note& nt = mono[static_cast<std::size_t>(b * N + c * m + x)];
                    if (!chordTone(in, bs, nt.pitch) || nt.duration != stepOf(in)) return false;
                    if (x > 0 && nt.pitch <= mono[static_cast<std::size_t>(b * N + c * m + x - 1)].pitch) return false;
                    if (nt.pitch - first.pitch >= 12) return false;
                    pcs.insert(pcOf(nt.pitch));
                }
                if (static_cast<int>(pcs.size()) != len) return false;
                std::vector<int> fromRoot;  // chord pitch classes ordered upward from the root
                for (int pcl : chordPcs(in, bs)) fromRoot.push_back(pcOf(pcl - r));
                std::sort(fromRoot.begin(), fromRoot.end());
                int bassRank = rankIn(fromRoot, pcOf(first.pitch - r));  // 0 root position, 1 first inversion, ...
                if (c % 2 == 0 ? bassRank != 0 : bassRank <= 0) return false;
                if (c % 2 == 1) {  // odd cycles keep one inversion for the whole span
                    if (oddBass >= 0 && bassRank != oddBass) return false;
                    oddBass = bassRank;
                }
            }
        }
        return oddBass > 0;
    };
    m["ax_rhythmic_mask"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto st = byStep(in, v);
        if (st.count(-1)) return false;
        std::vector<int> on;
        for (const auto& [k, ns] : st) { if (ns.size() != 1) return false; on.push_back(k); }
        std::set<int> mask;
        for (int k : on) if (k < 8) mask.insert(k);
        if (!mask.count(0) || mask.size() < 4 || mask.size() > 6) return false;
        for (int k = 0; k < totalSteps(in); ++k) if (static_cast<bool>(st.count(k)) != static_cast<bool>(mask.count(k % 8))) return false;
        int prevIdx = -1;
        for (std::size_t j = 0; j < on.size(); ++j) {
            const Note& nt = st[on[j]][0];
            Tick end = j + 1 < on.size() ? barStart(in, 0) + on[j + 1] * stepOf(in) : barStart(in, in.bars);
            if (nt.end() != end) return false;
            auto L = ladderAt(in, nt.start);
            int r = rankIn(L, nt.pitch);
            if (r < 0 || (prevIdx >= 0 && r != (prevIdx + 1) % static_cast<int>(L.size()))) return false;
            prevIdx = r;
        }
        return true;
    };
    m["ax_register_exchange"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto mono = everyStepMono(in, v);
        if (mono.empty() || mono.size() % 4 != 0) return false;
        int split = in.low + 12;
        for (std::size_t k = 0; k < mono.size(); k += 4) {
            const Note *a = &mono[k], *b = &mono[k + 1], *c = &mono[k + 2], *d = &mono[k + 3];
            if (a->pitch >= split || c->pitch >= split || b->pitch < split || d->pitch < split) return false;
            if (pcOf(c->pitch) != pcOf(b->pitch) || pcOf(d->pitch) != pcOf(a->pitch) || pcOf(a->pitch) == pcOf(b->pitch)) return false;
            for (const Note* x : {a, b, c, d}) if (!chordTone(in, x->start, x->pitch) || x->duration != stepOf(in)) return false;
        }
        return true;
    };
    m["ax_interleaved_sets"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto mono = everyStepMono(in, v);
        if (mono.empty()) return false;
        int N = stepsPerBar(in), prevA = -1, prevB = -1;
        for (int k = 0; k < static_cast<int>(mono.size()); ++k) {
            const Note& nt = mono[static_cast<std::size_t>(k)];
            int b = k / N;
            if (nt.duration != stepOf(in)) return false;
            if (k % 2 == 0) {
                auto A = lowZoneAt(in, nt.start);
                int r = rankIn(A, nt.pitch);
                if (r < 0 || (prevA >= 0 && r != (prevA + 1) % static_cast<int>(A.size()))) return false;
                prevA = r;
            } else {
                auto B = highZoneAt(in, barStart(in, (b + 1) % in.bars));
                int r = rankIn(B, nt.pitch);
                if (r < 0 || (prevB >= 0 && r != (prevB + 1) % static_cast<int>(B.size()))) return false;
                prevB = r;
            }
        }
        return true;
    };
    m["ax_phase_shift"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto st = byStep(in, v);
        if (st.count(-1) || st.size() != static_cast<std::size_t>(totalSteps(in))) return false;
        std::vector<int> lo, hi;
        for (int k = 0; k < totalSteps(in); ++k) {
            auto it = st.find(k);
            if (it == st.end() || it->second.size() != 2) return false;
            const auto& ns = it->second;
            int rl = rankIn(lowZoneAt(in, ns[0].start), ns[0].pitch), rh = rankIn(highZoneAt(in, ns[1].start), ns[1].pitch);
            if (rl < 0 || rh < 0 || ns[0].duration != stepOf(in) / 2 || ns[1].duration != stepOf(in) / 2) return false;
            lo.push_back(rl);
            hi.push_back(rh);
        }
        int m = static_cast<int>(lowZoneAt(in, barStart(in, 0)).size()), N = stepsPerBar(in);
        std::set<int> distinct(lo.begin(), lo.begin() + m);
        if (static_cast<int>(distinct.size()) != m) return false;  // a permutation of the m ranks
        for (int k = 0; k < static_cast<int>(lo.size()); ++k) {
            if (lo[static_cast<std::size_t>(k)] != lo[static_cast<std::size_t>(k % m)]) return false;  // period m
            int b = k / N;
            if (hi[static_cast<std::size_t>(k)] != lo[static_cast<std::size_t>((k + b) % m)]) return false;  // shifted by bar index
        }
        return true;
    };
    return m;
}

// Order-aware descriptor: signed interval classes and direction runs of the pitch sequence ordered by (onset, pitch),
// inter-onset distances in steps, notes per onset. Each block is normalised; similarity is the cosine of the blocks.
std::vector<double> orderProfile(const StrategyInput& in, const std::vector<Note>& v) {
    std::vector<Note> s = v;
    std::sort(s.begin(), s.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    auto bucket = [](int d) { int a = std::abs(d); return a == 0 ? 0 : a <= 2 ? 1 : a <= 4 ? 2 : a <= 7 ? 3 : a <= 12 ? 4 : 5; };
    std::vector<double> iv(11, 0), runs(8, 0), ioi(5, 0), poly(3, 0);
    int run = 0, dir = 0;
    for (std::size_t i = 1; i < s.size(); ++i) {
        int d = s[i].pitch - s[i - 1].pitch, b = bucket(d);
        iv[static_cast<std::size_t>(d == 0 ? 0 : (d > 0 ? b : 5 + b))] += 1;
        if (sgn(d) == dir && dir != 0) ++run;
        else { if (run) runs[static_cast<std::size_t>(std::min(run, 8) - 1)] += 1; run = 1; dir = sgn(d); }
    }
    if (run) runs[static_cast<std::size_t>(std::min(run, 8) - 1)] += 1;
    std::map<Tick, int> onsets;
    for (const auto& n : s) ++onsets[n.start];
    Tick prev = -1;
    for (const auto& [t, c] : onsets) {
        poly[static_cast<std::size_t>(std::min(c, 3) - 1)] += 1;
        if (prev >= 0) ioi[static_cast<std::size_t>(std::min<Tick>((t - prev) / stepOf(in), 5) - 1)] += 1;
        prev = t;
    }
    std::vector<double> out;
    for (auto* blk : {&iv, &runs, &ioi, &poly}) {
        double sum = 0;
        for (double x : *blk) sum += x;
        for (double x : *blk) out.push_back(sum > 0 ? x / sum : 0);
    }
    return out;
}
double cosine(const std::vector<double>& a, const std::vector<double>& b) {
    double ab = 0, aa = 0, bb = 0;
    for (std::size_t i = 0; i < a.size(); ++i) { ab += a[i] * b[i]; aa += a[i] * a[i]; bb += b[i] * b[i]; }
    return ab / std::sqrt(aa * bb);
}

StrategyInput mkInput(Context c, int low = 55, int high = 91, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Arpeggio; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext())},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}))},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}))},
            {"narrow_55_79", mkInput(catalogFixtureContext(), 55, 79)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}))}};
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestArpeggioExtensions : public QObject {
    Q_OBJECT
private slots:
    void registryContracts();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void orderAwareProfilesSeparateStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void mixedChordSizes();
    void baselineFingerprintsUnchanged();
};

// Edge case: triads and seventh chords mixed (ladder sizes change between bars). Generic rules and chord tones at
// each onset (the next bar's chord on odd interleaved steps) must hold; the order properties assume a constant size.
void TestArpeggioExtensions::mixedChordSizes() {
    auto in = mkInput(makeContext(0, "major", 4, 4, {"I", "IV", "V7", "vi7"}));
    int N = stepsPerBar(in);
    for (const auto& id : kIds)
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            auto v = run(id, in, seed);
            auto e = genericViolation(in, v);
            QVERIFY2(e.empty(), (id + " sevenths seed " + std::to_string(seed) + ": " + e).c_str());
            for (const auto& n : v) {
                int k = static_cast<int>((n.start - barStart(in, 0)) / stepOf(in));
                Tick ref = (id == "ax_interleaved_sets" && k % 2 == 1) ? barStart(in, (k / N + 1) % in.bars) : n.start;
                QVERIFY2(chordTone(in, ref, n.pitch), (id + " non-chord tone " + std::to_string(n.pitch)).c_str());
            }
        }
}

void TestArpeggioExtensions::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

void TestArpeggioExtensions::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("arpeggio"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Arpeggio);
        QVERIFY(info.value().provenance.find("original") != std::string::npos);
    }
}

void TestArpeggioExtensions::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto e = genericViolation(ni.in, run(id, ni.in, seed));
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestArpeggioExtensions::propertiesHoldAcrossSeedsAndContexts() {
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

void TestArpeggioExtensions::propertyMatrixSeparatesStrategies() {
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

// On the shared catalog fixture input (seed 2026), every new strategy's order-aware profile has cosine similarity
// below the round-1 audit's near-duplicate threshold (0.98) to every arp_* strategy and to every other new strategy.
void TestArpeggioExtensions::orderAwareProfilesSeparateStrategies() {
    const auto& reg = GeneratorRegistry::builtin();
    std::map<std::string, std::vector<double>> prof;
    std::vector<std::string> all = kIds;
    all.insert(all.end(), kExisting.begin(), kExisting.end());
    for (const auto& id : all) {
        auto info = reg.info(id).value();
        auto in = catalogFixtureInput(info);
        auto out = reg.run(id, in, RandomStream(kCatalogFixtureSeed));
        QVERIFY2(out.ok(), id.c_str());
        prof[id] = orderProfile(in, out.value());
    }
    for (const auto& id : kIds) {
        double worst = 0;
        std::string worstWith;
        for (const auto& o : all) {
            if (o == id) continue;
            double c = cosine(prof[id], prof[o]);
            if (c > worst) { worst = c; worstWith = o; }
        }
        qInfo("order-aware max cosine %s: %.4f (vs %s)", id.c_str(), worst, worstWith.c_str());
    }
    for (const auto& id : kIds)
        for (const auto& o : all) {
            if (o == id) continue;
            double c = cosine(prof[id], prof[o]);
            QVERIFY2(c < 0.98, (id + " vs " + o + " order-aware cosine " + std::to_string(c)).c_str());
        }
}

void TestArpeggioExtensions::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 55, 91, 1)), std::string("arpeggio_ext.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 55, 78)), std::string("arpeggio_ext.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 55, 79, 2)), std::string("ok"));
    }
    RandomStream rng(1);
    auto u = ax::arpeggioExtension("ax_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "arpeggio_ext.unknown_strategy");
}

void TestArpeggioExtensions::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(ax::arpeggioExtension(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

MG_QTEST_GUILESS_MAIN(test_arpeggio_extensions, TestArpeggioExtensions)
#include "test_arpeggio_extensions.moc"
