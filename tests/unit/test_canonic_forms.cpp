// MG-230 acceptance: six canonic and fugal forms. The voices are read through the public API and checked by
// rules written here (diatonic ranges, melodic intervals, beat consonance, collisions, parallels) and by an
// interval/time relationship oracle per form computed from the voices alone. Each oracle must fail for the other
// forms and for the existing canon strategies (whose voices are recovered by an independent first-fit separation).
// Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QtTest>

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/generators/canonic_forms.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace cn = mg::gen::canonic;

namespace {

const std::vector<std::string> kIds = {"cnf_delayed_canon", "cnf_interval_canon", "cnf_diminution_canon",
                                       "cnf_augmentation_canon", "cnf_stretto", "cnf_fugal_exposition"};
const std::vector<std::string> kExisting = {"canon_at_octave", "mirror_canon", "crab_canon"};

using VN = std::vector<cn::VoiceNote>;
using Voices = std::vector<VN>;

int ic(int v) { return ((v % 12) + 12) % 12; }
bool consonantIc(int c) { return c == 0 || c == 3 || c == 4 || c == 7 || c == 8 || c == 9; }

Tick barT(const StrategyInput& in, int k) { return in.ctx.barTick(in.startBar + k); }
Tick beatT(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar); }
[[maybe_unused]] int beatsPerBar(const StrategyInput& in) { return in.ctx.timeMap.meterAtBar(in.startBar).numerator; }

// Diatonic index written here: position of the pitch among the key's pitches 0..127 (-1 if chromatic).
int dIdx(const StrategyInput& in, int p) {
    if (!inScale(in, p)) return -1;
    int k = 0;
    for (int q = 0; q < p; ++q) k += inScale(in, q) ? 1 : 0;
    return k;
}

int pitchAt(const VN& v, Tick t) {
    for (const auto& n : v) if (n.start <= t && t < n.start + n.duration) return n.pitch;
    return -1;
}

std::vector<Tick> beatPoints(const StrategyInput& in) {
    std::vector<Tick> v;
    for (int b = 0; b < in.bars; ++b) {
        Tick s = barT(in, b), bt = in.ctx.timeMap.ticksPerBeat(in.startBar + b);
        for (Tick t = s; t < barT(in, b + 1); t += bt) v.push_back(t);
    }
    return v;
}

// FR-001 + FR-002, evaluated on the API voices and the rendered notes.
std::string sharedViolations(const StrategyInput& in, const Voices& vs, const std::vector<Note>& notes) {
    std::multiset<std::tuple<Tick, Tick, int>> a, b;
    for (const auto& n : notes) a.insert({n.start, n.duration, n.pitch});
    for (const auto& v : vs) for (const auto& n : v) b.insert({n.start, n.duration, n.pitch});
    if (a != b) return "notes differ from voices";
    Tick t0 = barT(in, 0), t1 = barT(in, in.bars);
    for (const auto& v : vs) {
        if (v.empty()) return "empty voice";
        int lo = 1000, hi = -1000;
        for (std::size_t i = 0; i < v.size(); ++i) {
            const auto& n = v[i];
            if (n.duration <= 0 || n.start < t0 || n.start + n.duration > t1) return "timing";
            if (n.pitch < in.low || n.pitch > in.high || !inScale(in, n.pitch)) return "outside register or key";
            if (i > 0) {
                if (n.start < v[i - 1].start + v[i - 1].duration) return "voice overlaps itself";
                int d = std::abs(n.pitch - v[i - 1].pitch);
                if (d == 0 || d == 6 || (d > 7 && d != 12)) return "melodic interval " + std::to_string(d);
            }
            lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch);
        }
        if (hi - lo > cn::kMaxAmbitus) return "ambitus " + std::to_string(hi - lo);
    }
    std::set<Tick> onsets;
    for (const auto& v : vs) for (const auto& n : v) onsets.insert(n.start);
    for (Tick t : onsets)
        for (std::size_t i = 0; i < vs.size(); ++i)
            for (std::size_t j = i + 1; j < vs.size(); ++j) {
                int p = pitchAt(vs[i], t), q = pitchAt(vs[j], t);
                if (p >= 0 && p == q) return "same-pitch collision at " + std::to_string(t);
            }
    auto beats = beatPoints(in);
    for (std::size_t k = 0; k < beats.size(); ++k)
        for (std::size_t i = 0; i < vs.size(); ++i)
            for (std::size_t j = i + 1; j < vs.size(); ++j) {
                int p = pitchAt(vs[i], beats[k]), q = pitchAt(vs[j], beats[k]);
                if (p < 0 || q < 0) continue;
                if (!consonantIc(ic(std::abs(p - q)))) return "dissonance on a beat at " + std::to_string(beats[k]);
                if (k == 0) continue;
                int p0 = pitchAt(vs[i], beats[k - 1]), q0 = pitchAt(vs[j], beats[k - 1]);
                if (p0 < 0 || q0 < 0) continue;
                int c0 = ic(std::abs(p0 - q0)), c1 = ic(std::abs(p - q));
                if (p0 != p && q0 != q && c0 == c1 && (c1 == 0 || c1 == 7)) return "parallel perfect interval at " + std::to_string(beats[k]);
            }
    return {};
}

// Copy relation: `b` equals `a` with onsets mapped by start' = to + (start - from) * num / den, durations scaled
// and pitches moved by `steps` scale steps.
bool isCopy(const StrategyInput& in, const VN& a, const VN& b, Tick from, Tick to, int num, int den, int steps) {
    if (a.size() != b.size() || a.empty()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if ((a[i].start - from) * num % den || a[i].duration * num % den) return false;
        if (b[i].start != to + (a[i].start - from) * num / den || b[i].duration != a[i].duration * num / den) return false;
        int x = dIdx(in, a[i].pitch), y = dIdx(in, b[i].pitch);
        if (x < 0 || y < 0 || y - x != steps) return false;
    }
    return true;
}
VN window(const VN& v, Tick a, Tick b) { VN w; for (const auto& n : v) if (n.start >= a && n.start < b) w.push_back(n); return w; }
VN prefix(const VN& v, std::size_t n) { return VN(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(std::min(n, v.size()))); }
Tick endOf(const VN& v) { return v.back().start + v.back().duration; }

// Interval/time relationship oracles (FR-003..FR-008), on the voices alone.
using Oracle = std::function<bool(const StrategyInput&, const Voices&)>;
std::map<std::string, Oracle> oracles() {
    std::map<std::string, Oracle> m;
    m["cnf_delayed_canon"] = [](const StrategyInput& in, const Voices& v) {
        if (v.size() != 2 || v[0].empty() || v[1].empty() || v[0].front().start != barT(in, 0)) return false;
        Tick D = v[1].front().start - v[0].front().start;
        if (D < beatT(in) || D > barT(in, 2) - barT(in, 0) || D % beatT(in)) return false;
        return v[1].size() <= v[0].size() && isCopy(in, prefix(v[0], v[1].size()), v[1], barT(in, 0), barT(in, 0) + D, 1, 1, 0) && endOf(v[1]) == barT(in, in.bars);
    };
    m["cnf_interval_canon"] = [](const StrategyInput& in, const Voices& v) {
        if (v.size() != 2 || v[0].empty() || v[1].empty() || v[0].front().start != barT(in, 0)) return false;
        Tick D = v[1].front().start - v[0].front().start, bar = barT(in, 1) - barT(in, 0);
        if (D != bar && D != 2 * bar) return false;
        int k = dIdx(in, v[1].front().pitch) - dIdx(in, v[0].front().pitch);
        if (k > -2 || k < -5 || v[1].size() > v[0].size()) return false;
        if (!isCopy(in, prefix(v[0], v[1].size()), v[1], barT(in, 0), barT(in, 0) + D, 1, 1, k) || endOf(v[1]) != barT(in, in.bars)) return false;
        for (Tick t : beatPoints(in)) { int a = pitchAt(v[0], t), b = pitchAt(v[1], t); if (a >= 0 && b >= 0 && b >= a) return false; }
        return true;
    };
    m["cnf_diminution_canon"] = [](const StrategyInput& in, const Voices& v) {
        if (v.size() != 2 || v[0].empty() || v[1].empty() || v[0].front().start != barT(in, 0)) return false;
        Tick t0 = barT(in, 0), t1 = barT(in, in.bars);
        if (v[1].front().start != t0 + (t1 - t0) / 2) return false;
        return isCopy(in, v[0], v[1], t0, t0 + (t1 - t0) / 2, 1, 2, 7) && endOf(v[1]) == t1;
    };
    m["cnf_augmentation_canon"] = [](const StrategyInput& in, const Voices& v) {
        if (v.size() != 2 || v[0].empty() || v[1].empty() || v[0].front().start != barT(in, 0)) return false;
        Tick t0 = barT(in, 0), t1 = barT(in, in.bars), st = barT(in, in.bars / 3);
        VN subject = window(v[0], t0, st);
        if (subject.empty() || endOf(subject) != st) return false;
        Tick T = t1 - 2 * (st - t0);
        return isCopy(in, subject, v[1], t0, T, 2, 1, -7) && endOf(v[1]) == t1 && window(v[0], st, t1).size() > 0;
    };
    m["cnf_stretto"] = [](const StrategyInput& in, const Voices& v) {
        if (v.size() != 3 || v[0].empty() || v[0].front().start != barT(in, 0)) return false;
        Tick t0 = barT(in, 0), st = barT(in, in.bars >= 6 ? 2 : 1) - t0;
        VN subject = window(v[0], t0, t0 + st);
        if (subject.size() < 2) return false;
        const int steps[3] = {0, -3, -6};
        std::vector<Tick> entries;
        for (std::size_t vi = 0; vi < 3; ++vi)
            for (std::size_t j = 0; j < v[vi].size(); ++j) {
                Tick tau = v[vi][j].start;
                if (vi == 0 && tau == t0) { entries.push_back(tau); continue; }
                if (isCopy(in, subject, window(v[vi], tau, tau + st), t0, tau, 1, 1, steps[vi])) entries.push_back(tau);
            }
        std::sort(entries.begin(), entries.end());
        int chain = 1, best = 1;
        for (std::size_t i = 1; i < entries.size(); ++i) {
            Tick gap = entries[i] - entries[i - 1];
            chain = (gap > 0 && 2 * gap <= st) ? chain + 1 : 1;
            best = std::max(best, chain);
        }
        if (best < 3) return false;
        for (Tick t : beatPoints(in)) {  // ordered voices
            int a = pitchAt(v[0], t), b = pitchAt(v[1], t), c = pitchAt(v[2], t);
            if ((a >= 0 && b >= 0 && a <= b) || (b >= 0 && c >= 0 && b <= c) || (a >= 0 && c >= 0 && a <= c)) return false;
        }
        return true;
    };
    m["cnf_fugal_exposition"] = [](const StrategyInput& in, const Voices& v) {
        if (v.size() != 3 || v[0].empty() || v[1].empty() || v[2].empty() || v[0].front().start != barT(in, 0)) return false;
        int L = (in.bars - 1) / 3;
        Tick t0 = barT(in, 0), l1 = barT(in, L), l2 = barT(in, 2 * L), l3 = barT(in, 3 * L);
        if (v[1].front().start != l1 || v[2].front().start != l2) return false;
        VN subject = window(v[0], t0, l1), cs = window(v[0], l1, l2);
        if (!isCopy(in, subject, window(v[1], l1, l2), t0, l1, 1, 1, -3)) return false;
        if (!isCopy(in, subject, window(v[2], l2, l3), t0, l2, 1, 1, -7)) return false;
        if (!isCopy(in, cs, window(v[1], l2, l3), l1, l2, 1, 1, -4)) return false;
        for (int k = -14; k <= 14; ++k) if (isCopy(in, subject, cs, t0, l1, 1, 1, k)) return false;  // new material
        if (theory::pc(v[2].back().pitch) != theory::pc(in.ctx.key.tonic)) return false;
        for (int vi : {0, 1}) {  // free close: upper voices end on tonic-triad tones (degrees 1, 3, 5)
            int rel = ((dIdx(in, v[static_cast<std::size_t>(vi)].back().pitch) - dIdx(in, in.ctx.key.tonic)) % 7 + 7) % 7;
            if (rel != 0 && rel != 2 && rel != 4) return false;
        }
        return true;
    };
    return m;
}

// Independent first-fit separation of a single-part output into monophonic voices.
Voices firstFit(std::vector<Note> notes) {
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch > b.pitch; });
    Voices vs;
    for (const auto& n : notes) {
        bool placed = false;
        for (auto& v : vs)
            if (endOf(v) <= n.start) { v.push_back({n.start, n.duration, n.pitch}); placed = true; break; }
        if (!placed) vs.push_back({{n.start, n.duration, n.pitch}});
    }
    return vs;
}

StrategyInput mkInput(Context c, int low, int high, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Piano; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext(), 48, 84)},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}), 50, 86)},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}), 45, 81)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}), 48, 84)}};
}

std::map<std::tuple<std::string, std::string, std::uint64_t>, Voices>& cache() { static std::map<std::tuple<std::string, std::string, std::uint64_t>, Voices> c; return c; }
Voices voicesFor(const std::string& id, const NamedInput& ni, std::uint64_t seed) {
    auto key = std::make_tuple(id, ni.name, seed);
    auto it = cache().find(key);
    if (it != cache().end()) return it->second;
    Voices v;
    if (std::find(kIds.begin(), kIds.end(), id) != kIds.end()) {
        RandomStream rng = RandomStream(seed).substream(id);
        auto r = cn::canonicVoices(id, ni.in, rng);
        if (!r) qWarning("%s: %s", id.c_str(), r.error().message.c_str());
        else v = r.value().voices;
    } else {
        v = firstFit(run(id, ni.in, seed));
    }
    cache()[key] = v;
    return v;
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestCanonicForms : public QObject {
    Q_OBJECT
private slots:
    void registryContracts() {
        for (const auto& id : kIds) {
            auto info = GeneratorRegistry::builtin().info(id);
            QVERIFY2(info.ok(), id.c_str());
            QCOMPARE(info.value().category, std::string("canon"));
            QCOMPARE(info.value().version, 1);
            QVERIFY(info.value().provenance.find("original") != std::string::npos);
            QVERIFY(info.value().roles.front() == TrackRole::Piano);
        }
    }

    void diatonicIndexOracleSelfCheck() {
        auto in = validInputs().front().in;  // D minor: D E F G A Bb C
        QCOMPARE(dIdx(in, 62) - dIdx(in, 50), 7);  // an octave is seven steps
        QCOMPARE(dIdx(in, 69) - dIdx(in, 62), 4);  // D -> A: a fifth
        QCOMPARE(dIdx(in, 61), -1);                // C# is chromatic in natural minor
        auto vs = firstFit({{0, 0, 480, 60, 80}, {0, 240, 480, 64, 80}, {0, 480, 480, 62, 80}});
        QCOMPARE(vs.size(), std::size_t(2));
    }

    void formsHoldAcrossSeedsAndContexts() {
        auto os = oracles();
        for (const auto& ni : validInputs()) {
            for (const auto& id : kIds) {
                std::set<std::string> fps;
                QElapsedTimer clock;
                clock.start();
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    std::string tag = id + " @ " + ni.name + " seed " + std::to_string(seed);
                    auto notes = run(id, ni.in, seed);
                    QVERIFY2(!notes.empty(), tag.c_str());
                    auto v = voicesFor(id, ni, seed);
                    auto bad = sharedViolations(ni.in, v, notes);
                    QVERIFY2(bad.empty(), (tag + ": " + bad).c_str());
                    QVERIFY2(os.at(id)(ni.in, v), (tag + ": relationship oracle fails").c_str());
                    QCOMPARE(run(id, ni.in, seed), notes);
                    fps.insert(catalogFingerprint(notes));
                }
                qInfo("%s @ %s: %lld ms for 5 seeds", id.c_str(), ni.name.c_str(), static_cast<long long>(clock.elapsed()));
                QVERIFY2(fps.size() >= 3, (id + " @ " + ni.name + " seed variety").c_str());
            }
        }
    }

    void oracleMatrixSeparatesFormsAndExistingCanons() {
        auto os = oracles();
        std::vector<std::string> others = kIds;
        others.insert(others.end(), kExisting.begin(), kExisting.end());
        for (const auto& id : kIds)
            for (const auto& o : others) {
                if (o == id) continue;
                int holds = 0, total = 0;
                for (const auto& ni : validInputs())
                    for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += os.at(id)(ni.in, voicesFor(o, ni, seed)) ? 1 : 0;
                QVERIFY2(holds < total, (id + " oracle also holds for " + o).c_str());
            }
    }

    void typedErrors() {
        for (const auto& id : kIds) {
            QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 80)), std::string("canon.infeasible"));
            QCOMPARE(err(id, mkInput(catalogFixtureContext(), 48, 84, 3)), std::string("canon.infeasible"));
            QCOMPARE(err(id, mkInput(catalogFixtureContext(), 48, 84, 4)), std::string("ok"));
        }
        RandomStream rng(1);
        auto u = cn::canonicVoices("cnf_unknown", validInputs().front().in, rng);
        QVERIFY(!u.ok() && u.error().code == "canon.unknown_strategy");
    }

    void contextChordsAreOnlyRead() {
        auto in = validInputs().front().in;
        for (auto& c : in.ctx.chords) c.locked = true;
        auto before = in.ctx.chords;
        for (const auto& id : kIds) {
            RandomStream rng(3);
            QVERIFY(cn::canonicVoices(id, in, rng).ok());
            QCOMPARE(in.ctx.chords, before);
        }
    }

    void timingOnCatalogFixture() {
        const auto& reg = GeneratorRegistry::builtin();
        for (const auto& id : kIds) {
            auto in = catalogFixtureInput(reg.info(id).value());
            QElapsedTimer t;
            t.start();
            QVERIFY(reg.run(id, in, RandomStream(kCatalogFixtureSeed)).ok());
            qint64 ms = t.elapsed();
            qInfo("timing %s: %lld ms", id.c_str(), static_cast<long long>(ms));
            QVERIFY2(ms < 5000, id.c_str());
        }
    }

    void baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }
};

MG_QTEST_GUILESS_MAIN(test_canonic_forms, TestCanonicForms)
#include "test_canonic_forms.moc"
