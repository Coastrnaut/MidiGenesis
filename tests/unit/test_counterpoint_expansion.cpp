// MG-229 acceptance: seven two-voice counterpoint strategies. The voices are read through the public API and
// checked by an independent rule checker (playable range, independence, cadence frame, per-style rhythm and
// dissonance rules); the rendered notes must be exactly the two voices; each style rule must fail for the other
// strategies. Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QtTest>

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/generators/counterpoint_expansion.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace cx = mg::gen::cpx;

namespace {

const std::vector<std::string> kIds = {"cpx_second_species", "cpx_third_species", "cpx_fourth_species", "cpx_florid",
                                       "cpx_invertible_octave", "cpx_contrary_motion", "cpx_rhythmic_imitation"};

int ic(int v) { return ((v % 12) + 12) % 12; }
bool cons(int v) { int c = ic(v); return v >= 0 && (c == 0 || c == 3 || c == 4 || c == 7 || c == 8 || c == 9); }
bool perf(int v) { int c = ic(v); return c == 0 || c == 7; }
int sgn(int x) { return (x > 0) - (x < 0); }
using VN = std::vector<cx::VoiceNote>;

Tick barT(const StrategyInput& in, int k) { return in.ctx.barTick(in.startBar + k); }
int pitchAt(const VN& v, Tick t) { for (const auto& n : v) if (n.start <= t && t < n.start + n.duration) return n.pitch; return -1000; }
[[maybe_unused]] const cx::VoiceNote* noteAt(const VN& v, Tick t) { for (const auto& n : v) if (n.start <= t && t < n.start + n.duration) return &n; return nullptr; }
std::vector<Tick> onsetsIn(const VN& v, Tick a, Tick b) { std::vector<Tick> o; for (const auto& n : v) if (n.start >= a && n.start < b) o.push_back(n.start - a); return o; }

std::vector<int> scalePitchesOf(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}

bool isInv(const std::string& id) { return id == "cpx_invertible_octave"; }

// Statement boundaries (ticks): the invertible strategy has two statements, the others one.
std::vector<std::pair<Tick, Tick>> statements(const std::string& id, const StrategyInput& in) {
    if (!isInv(id)) return {{barT(in, 0), barT(in, in.bars)}};
    int m = in.bars / 2;
    return {{barT(in, 0), barT(in, m)}, {barT(in, m), barT(in, 2 * m)}};
}

// Structural times for parallel and similar-motion checks.
std::vector<Tick> structuralTimes(const std::string& id, const StrategyInput& in, const cx::TwoVoices& t) {
    std::vector<Tick> v;
    if (id == "cpx_fourth_species") { for (const auto& n : t.upper) v.push_back(n.start); return v; }
    for (int k = 0; k < in.bars; ++k) v.push_back(barT(in, k));
    return v;
}

// Shared rules (FR-001..FR-004). Returns an empty string when they hold.
std::string sharedViolations(const std::string& id, const StrategyInput& in, const cx::TwoVoices& t, const std::vector<Note>& notes) {
    // FR-001: notes are exactly the union of the voices
    std::multiset<std::tuple<Tick, Tick, int>> a, b;
    for (const auto& n : notes) a.insert({n.start, n.duration, n.pitch});
    for (const auto* v : {&t.lower, &t.upper}) for (const auto& n : *v) b.insert({n.start, n.duration, n.pitch});
    if (a != b) return "notes differ from voices";
    Tick t0 = barT(in, 0), t1 = barT(in, in.bars);
    int mid = (in.low + in.high) / 2;
    for (const auto* v : {&t.lower, &t.upper}) {
        if (v->empty()) return "empty voice";
        for (std::size_t i = 0; i < v->size(); ++i) {
            const auto& n = (*v)[i];
            if (n.duration <= 0 || n.start < t0 || n.start + n.duration > t1) return "timing";
            if (i > 0 && n.start != (*v)[i - 1].start + (*v)[i - 1].duration) return "voice not contiguous";
            if (n.pitch < in.low || n.pitch > in.high || !inScale(in, n.pitch)) return "outside register or key";
        }
        if (v->back().start + v->back().duration != t1) return "voice does not reach the end";
    }
    if (t.lower.front().start != t0) return "lower voice must start at the beginning";
    if (!isInv(id)) {
        for (const auto& n : t.lower) if (n.pitch > mid + 2) return "lower voice range";
        for (const auto& n : t.upper) if (n.pitch < mid - 2) return "upper voice range";
    }
    for (auto [s, e] : statements(id, in)) {
        for (const auto* v : {&t.lower, &t.upper}) {
            int lo = 1000, hi = -1000, prev = -1;
            for (const auto& n : *v) {
                if (n.start < s || n.start >= e) continue;
                lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch);
                if (prev >= 0) {
                    int d = std::abs(n.pitch - prev);
                    if (d == 0 || d == 6 || (d > 8 && d != 12)) return "melodic interval " + std::to_string(d);
                }
                prev = n.pitch;
            }
            if (hi - lo > cx::kMaxAmbitus) return "ambitus " + std::to_string(hi - lo);
        }
    }
    // FR-003: vertical distance and crossing at every onset
    std::set<Tick> on;
    for (const auto* v : {&t.lower, &t.upper}) for (const auto& n : *v) on.insert(n.start);
    std::set<Tick> unisonOk;
    for (auto [s, e] : statements(id, in)) {
        unisonOk.insert(s);
        for (const auto* v : {&t.lower, &t.upper}) for (const auto& n : *v) if (n.start < e && n.start + n.duration == e) unisonOk.insert(n.start);
    }
    for (Tick x : on) {
        int u = pitchAt(t.upper, x), l = pitchAt(t.lower, x);
        if (u == -1000) continue;  // upper voice not yet entered
        int v = u - l;
        if (v < 0 || v > cx::kMaxVertical) return "crossing or too far apart";
        if (v == 0 && !unisonOk.count(x)) return "unison inside a statement";
    }
    // FR-003: parallels and similar runs at structural sonorities
    auto st = structuralTimes(id, in, t);
    int run = 0;
    for (std::size_t i = 1; i < st.size(); ++i) {
        int u0 = pitchAt(t.upper, st[i - 1]), l0 = pitchAt(t.lower, st[i - 1]), u1 = pitchAt(t.upper, st[i]), l1 = pitchAt(t.lower, st[i]);
        if (u0 == -1000 || u1 == -1000) continue;
        int du = u1 - u0, dl = l1 - l0;
        if (perf(u0 - l0) && perf(u1 - l1) && ic(u0 - l0) == ic(u1 - l1) && du != 0 && dl != 0) return "parallel perfect interval";
        run = (du != 0 && dl != 0 && sgn(du) == sgn(dl)) ? run + 1 : 0;
        if (run > cx::kMaxSimilarRun) return "too much similar motion";
    }
    // FR-004: cadence frame
    const auto& fu = t.upper.front();
    if (!perf(fu.pitch - pitchAt(t.lower, fu.start))) return "first sonority not perfect";
    const auto& lu = t.upper.back();
    if (ic(lu.pitch - pitchAt(t.lower, lu.start)) != 0 || std::abs(lu.pitch - t.upper[t.upper.size() - 2].pitch) > 2) return "final cadence";
    if (theory::pc(t.lower.front().pitch) != theory::pc(in.ctx.key.tonic) || theory::pc(t.lower.back().pitch) != theory::pc(in.ctx.key.tonic)) return "lower line not tonic to tonic";
    if (!isInv(id)) {
        auto sc = scalePitchesOf(in);
        auto it = std::find(sc.begin(), sc.end(), t.lower.back().pitch);
        if (it == sc.end() || it + 1 == sc.end() || t.lower[t.lower.size() - 2].pitch != *(it + 1)) return "lower line not closing from the supertonic";
    }
    // dissonance handling: weak dissonant upper onsets are stepwise passing or neighbour tones
    for (std::size_t i = 0; i < t.upper.size(); ++i) {
        const auto& n = t.upper[i];
        int v = n.pitch - pitchAt(t.lower, n.start);
        if (cons(v)) continue;
        bool downbeat = false;
        for (int k = 0; k < in.bars; ++k) downbeat = downbeat || n.start == barT(in, k);
        if (downbeat || i == 0 || i + 1 == t.upper.size()) return "dissonance on a downbeat or at an end";
        if (std::abs(n.pitch - t.upper[i - 1].pitch) > 2 || std::abs(t.upper[i + 1].pitch - n.pitch) > 2) return "dissonance not approached and left by step";
        if (!cons(t.upper[i + 1].pitch - pitchAt(t.lower, t.upper[i + 1].start))) return "dissonance not resolved to a consonance";
    }
    return {};
}

std::set<std::vector<Tick>> barPatterns(const StrategyInput& in, const VN& v, int fromBar, int toBar) {
    std::set<std::vector<Tick>> s;
    for (int k = fromBar; k < toBar; ++k) s.insert(onsetsIn(v, barT(in, k), barT(in, k + 1)));
    return s;
}
bool equalDivision(const StrategyInput& in, const VN& v, int k, int parts) {
    Tick b = barT(in, k), len = barT(in, k + 1) - b;
    auto o = onsetsIn(v, b, b + len);
    if (static_cast<int>(o.size()) != parts) return false;
    for (int j = 0; j < parts; ++j) if (o[static_cast<std::size_t>(j)] != len / parts * j) return false;
    return true;
}

// Per-style rules (FR-005..FR-011), evaluated on the voices alone.
using Rule = std::function<bool(const StrategyInput&, const cx::TwoVoices&)>;
std::map<std::string, Rule> styleRules() {
    std::map<std::string, Rule> m;
    auto species = [](int parts) {
        return [parts](const StrategyInput& in, const cx::TwoVoices& t) {
            for (int k = 0; k + 1 < in.bars; ++k) if (!equalDivision(in, t.upper, k, parts)) return false;
            return equalDivision(in, t.upper, in.bars - 1, 1) && equalDivision(in, t.lower, 0, 1);
        };
    };
    m["cpx_second_species"] = species(2);
    m["cpx_third_species"] = species(4);
    m["cpx_fourth_species"] = [](const StrategyInput& in, const cx::TwoVoices& t) {
        int n = in.bars;
        if (static_cast<int>(t.upper.size()) != n) return false;
        int suspensions = 0;
        for (int k = 0; k + 1 < n; ++k) {
            Tick b = barT(in, k), len = barT(in, k + 1) - b;
            const auto& u = t.upper[static_cast<std::size_t>(k)];
            if (u.start != b + len / 2) return false;
            if (k + 2 < n) {
                Tick down = barT(in, k + 1);
                if (u.start + u.duration <= down) return false;  // tied over the barline
                int v = u.pitch - pitchAt(t.lower, down);
                if (!cons(v)) {
                    if (ic(v) == 6) return false;
                    const auto& r = t.upper[static_cast<std::size_t>(k + 1)];
                    int d = r.pitch - u.pitch;
                    if (!(d == -1 || d == -2) || !cons(r.pitch - pitchAt(t.lower, r.start))) return false;
                    ++suspensions;
                }
            }
        }
        return t.upper.back().start == barT(in, n - 1) && suspensions >= 1;
    };
    m["cpx_florid"] = [](const StrategyInput& in, const cx::TwoVoices& t) {
        const std::vector<std::vector<int>> allowed = {{4}, {2, 2}, {1, 1, 1, 1}, {2, 1, 1}, {1, 1, 2}};
        std::set<std::vector<int>> used;
        for (int k = 0; k + 1 < in.bars; ++k) {
            Tick b = barT(in, k), q = (barT(in, k + 1) - b) / 4;
            auto o = onsetsIn(t.upper, b, barT(in, k + 1));
            std::vector<int> pat;
            for (std::size_t j = 0; j < o.size(); ++j) pat.push_back(static_cast<int>(((j + 1 < o.size() ? o[j + 1] : 4 * q) - o[j]) / q));
            if (std::find(allowed.begin(), allowed.end(), pat) == allowed.end()) return false;
            used.insert(pat);
        }
        for (int k = 0; k < in.bars; ++k) if (!equalDivision(in, t.lower, k, 1)) return false;
        return used.size() >= 3;
    };
    m["cpx_invertible_octave"] = [](const StrategyInput& in, const cx::TwoVoices& t) {
        int mm = in.bars / 2;
        for (int k = 0; k < 2 * mm; ++k) if (!equalDivision(in, t.upper, k, 1) || !equalDivision(in, t.lower, k, 1)) return false;
        for (int k = 0; k < mm; ++k) {
            int u = t.upper[static_cast<std::size_t>(k)].pitch, l = t.lower[static_cast<std::size_t>(k)].pitch, v = u - l;
            bool edge = k == 0 || k == mm - 1;
            if (edge ? (v != 12 && v != 0) : !(v == 3 || v == 4 || v == 8 || v == 9)) return false;
            int shiftLow = t.lower[static_cast<std::size_t>(mm)].pitch == t.upper[0].pitch - 12 ? -12 : 0;  // counterpoint down, or cantus up
            if (t.lower[static_cast<std::size_t>(mm + k)].pitch != u + shiftLow || t.upper[static_cast<std::size_t>(mm + k)].pitch != l + 12 + shiftLow) return false;
        }
        return true;
    };
    m["cpx_contrary_motion"] = [](const StrategyInput& in, const cx::TwoVoices& t) {
        for (int k = 0; k < in.bars; ++k) if (!equalDivision(in, t.upper, k, 1) || !equalDivision(in, t.lower, k, 1)) return false;
        for (std::size_t k = 1; k < t.upper.size(); ++k) {
            int du = t.upper[k].pitch - t.upper[k - 1].pitch, dl = t.lower[k].pitch - t.lower[k - 1].pitch;
            if (du == 0 || dl == 0 || sgn(du) == sgn(dl)) return false;
        }
        return true;
    };
    m["cpx_rhythmic_imitation"] = [](const StrategyInput& in, const cx::TwoVoices& t) {
        int n = in.bars;
        if (!equalDivision(in, t.upper, 0, 1) || !equalDivision(in, t.upper, n - 1, 1)) return false;
        for (int k = 1; k + 1 < n; ++k)
            if (onsetsIn(t.upper, barT(in, k), barT(in, k + 1)) != onsetsIn(t.lower, barT(in, k - 1), barT(in, k))) return false;
        if (barPatterns(in, t.lower, 0, n - 1).size() < 2) return false;
        for (int k = 0; k < n; ++k) {  // consonance at downbeats and half-bar points
            Tick b = barT(in, k), len = barT(in, k + 1) - b;
            for (Tick x : {b, b + len / 2}) if (!cons(pitchAt(t.upper, x) - pitchAt(t.lower, x))) return false;
        }
        for (std::size_t i = 1; i < t.upper.size(); ++i) {  // notes off the half-bar grid move by step
            Tick s = t.upper[i].start;
            bool half = false;
            for (int k = 0; k < n; ++k) { Tick b = barT(in, k), len = barT(in, k + 1) - b; half = half || s == b || s == b + len / 2; }
            if (!half && std::abs(t.upper[i].pitch - t.upper[i - 1].pitch) > 2) return false;
        }
        return true;
    };
    return m;
}

StrategyInput mkInput(Context c, int low, int high, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Strings; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext(), 48, 84)},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}), 50, 86)},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}), 45, 81)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}), 48, 84)}};
}
cx::TwoVoices voicesFor(const std::string& id, const StrategyInput& in, std::uint64_t seed) {
    RandomStream rng = RandomStream(seed).substream(id);
    auto r = cx::counterpointVoices(id, in, rng);
    if (!r) { qWarning("%s: %s", id.c_str(), r.error().message.c_str()); return {}; }
    return r.value();
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestCounterpointExpansion : public QObject {
    Q_OBJECT
private slots:
    void registryContracts() {
        for (const auto& id : kIds) {
            auto info = GeneratorRegistry::builtin().info(id);
            QVERIFY2(info.ok(), id.c_str());
            QCOMPARE(info.value().category, std::string("counterpoint"));
            QCOMPARE(info.value().version, 1);
            QVERIFY(info.value().provenance.find("original") != std::string::npos);
            QVERIFY(info.value().roles.front() == TrackRole::Strings);
        }
    }

    void rulesHoldAcrossSeedsAndContexts() {
        auto rs = styleRules();
        for (const auto& ni : validInputs()) {
            for (const auto& id : kIds) {
                std::set<std::string> fps;
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    std::string tag = id + " @ " + ni.name + " seed " + std::to_string(seed);
                    auto notes = run(id, ni.in, seed);
                    QVERIFY2(!notes.empty(), tag.c_str());
                    auto t = voicesFor(id, ni.in, seed);
                    auto bad = sharedViolations(id, ni.in, t, notes);
                    QVERIFY2(bad.empty(), (tag + ": " + bad).c_str());
                    QVERIFY2(rs.at(id)(ni.in, t), (tag + ": style rule fails").c_str());
                    QCOMPARE(run(id, ni.in, seed), notes);
                    fps.insert(catalogFingerprint(notes));
                }
                QVERIFY2(fps.size() >= 3, (id + " @ " + ni.name + " seed variety").c_str());
            }
        }
    }

    void typedErrors() {
        for (const auto& id : kIds) {
            QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 80)), std::string("counterpoint.infeasible"));
            QCOMPARE(err(id, mkInput(catalogFixtureContext(), 48, 84, 3)), std::string("counterpoint.infeasible"));
        }
        QCOMPARE(err("cpx_invertible_octave", mkInput(catalogFixtureContext(), 48, 84, 5)), std::string("counterpoint.infeasible"));
        QCOMPARE(err("cpx_second_species", mkInput(catalogFixtureContext(), 48, 84, 4)), std::string("ok"));
        RandomStream rng(1);
        auto u = cx::counterpointVoices("cpx_unknown", validInputs().front().in, rng);
        QVERIFY(!u.ok() && u.error().code == "counterpoint.unknown_strategy");
    }

    void contextChordsAreOnlyRead() {
        auto in = validInputs().front().in;
        for (auto& c : in.ctx.chords) c.locked = true;
        auto before = in.ctx.chords;
        for (const auto& id : kIds) {
            RandomStream rng(3);
            QVERIFY(cx::counterpointVoices(id, in, rng).ok());
            QCOMPARE(in.ctx.chords, before);
        }
    }

    void styleRuleMatrixIsDiagonal() {
        auto rs = styleRules();
        for (const auto& id : kIds)
            for (const auto& o : kIds) {
                if (o == id) continue;
                int holds = 0, total = 0;
                for (const auto& ni : validInputs())
                    for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += rs.at(id)(ni.in, voicesFor(o, ni.in, seed)) ? 1 : 0;
                QVERIFY2(holds < total, (id + " rule also holds for " + o).c_str());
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

MG_QTEST_GUILESS_MAIN(test_counterpoint_expansion, TestCounterpointExpansion)
#include "test_counterpoint_expansion.moc"
