// MG-235 acceptance: six accompaniment textures. Each texture's stroke layout (which pulse carries a low note, an
// octave, a chord or a contrary pair, in which register zone, with how many notes) is read from the notes and the
// context only, written here independently of the generator, must hold over seeds and metres, and must fail for the
// other five textures and for the existing comp_* styles. Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <functional>
#include <map>
#include <set>

#include "midigenesis/generators/accompaniment_textures.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace at = mg::gen::accomp;

namespace {

const std::vector<std::string> kIds = {"at_stride", "at_ragtime_alternating", "at_waltz", "at_ostinato_development",
                                       "at_broken_contrary", "at_sparse_comping_response"};
const std::vector<std::string> kExisting = {"comp_block", "comp_broken", "comp_ostinato", "comp_comping", "comp_alberti"};

int pcOf(int p) { return ((p % 12) + 12) % 12; }
int sgn(int x) { return (x > 0) - (x < 0); }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
Tick barLen(const StrategyInput& in) { return barStart(in, 1) - barStart(in, 0); }
// Pulse: the beat, or three beats in compound metres (6, 9 or 12 over 8).
Tick pulseOf(const StrategyInput& in) {
    auto m = in.ctx.timeMap.meterAtBar(in.startBar);
    Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
    bool compound = m.denominator == 8 && (m.numerator == 6 || m.numerator == 9 || m.numerator == 12);
    return compound ? 3 * beat : beat;
}
Tick halfPulse(const StrategyInput& in) { return pulseOf(in) / 2; }
int pulsesPerBar(const StrategyInput& in) { return static_cast<int>(barLen(in) / pulseOf(in)); }
int midOf(const StrategyInput& in) { return in.low + (in.high - in.low) / 2; }
int rootAt(const StrategyInput& in, Tick t) { const ChordEvent* c = in.ctx.chordAt(t); return c ? pcOf(c->root) : pcOf(in.ctx.key.tonic); }
// Fifth: the chord pitch class 7 semitones above the root, else 6, else 8, else the root.
int fifthAt(const StrategyInput& in, Tick t) {
    int r = rootAt(in, t);
    auto pcs = chordPcs(in, t);
    for (int iv : {7, 6, 8}) for (int p : pcs) if (pcOf(p - r) == iv) return pcOf(p);
    return r;
}

using Strokes = std::map<Tick, std::vector<int>>;  // onset -> sorted pitches
Strokes strokesOf(const std::vector<Note>& v) {
    Strokes s;
    for (const auto& n : v) s[n.start].push_back(n.pitch);
    for (auto& [t, p] : s) std::sort(p.begin(), p.end());
    return s;
}
bool allAtLeast(const std::vector<int>& p, int m) { return std::all_of(p.begin(), p.end(), [&](int x) { return x >= m; }); }
// FR-002: a chord stroke is consecutive chord tones from the sorted high-zone list.
bool consecutiveHigh(const StrategyInput& in, Tick t, const std::vector<int>& p) {
    std::vector<int> hi;
    for (int x = midOf(in); x <= in.high; ++x) if (chordTone(in, t, x)) hi.push_back(x);
    auto it = std::find(hi.begin(), hi.end(), p.front());
    if (it == hi.end()) return false;
    std::size_t r = static_cast<std::size_t>(it - hi.begin());
    for (std::size_t j = 0; j < p.size(); ++j) if (r + j >= hi.size() || hi[r + j] != p[j]) return false;
    return true;
}
bool durationsAre(const std::vector<Note>& v, Tick t, Tick d) { for (const auto& n : v) if (n.start == t && n.duration != d) return false; return true; }

std::string genericViolation(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars), h = halfPulse(in);
    std::set<std::pair<Tick, int>> seen;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if ((n.start - t0) % h != 0) return "off the half-pulse grid";
        if (!chordTone(in, n.start, n.pitch)) return "non-chord tone " + std::to_string(n.pitch);
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        if (!seen.insert({n.start, n.pitch}).second) return "duplicate pitch in a stroke";
    }
    return {};
}

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;

// Stride / ragtime layout: strokes only on pulses; even pulses bass, odd pulses chords.
bool bassChordLayout(const StrategyInput& in, const std::vector<Note>& v, bool stride) {
    auto s = strokesOf(v);
    int np = pulsesPerBar(in), mid = midOf(in);
    Tick P = pulseOf(in);
    if (s.size() != static_cast<std::size_t>(in.bars * np)) return false;
    int bassIndex = 0;
    for (int b = 0; b < in.bars; ++b)
        for (int i = 0; i < np; ++i) {
            Tick t = barStart(in, b) + i * P;
            auto it = s.find(t);
            if (it == s.end() || !durationsAre(v, t, P / 2)) return false;
            const auto& p = it->second;
            if (i % 2 == 0) {
                if (stride) {
                    if (p.size() != 2 || p[1] - p[0] != 12 || p[0] >= mid) return false;
                    if (i == 0 && pcOf(p[0]) != rootAt(in, t)) return false;
                    if (i > 0 && pcOf(p[0]) != rootAt(in, t) && pcOf(p[0]) != fifthAt(in, t)) return false;
                } else {
                    if (p.size() != 1 || p[0] >= mid) return false;
                    if (pcOf(p[0]) != (bassIndex % 2 == 0 ? rootAt(in, t) : fifthAt(in, t))) return false;
                    ++bassIndex;
                }
            } else {
                if (!allAtLeast(p, mid) || (stride ? p.size() < 3 : p.size() != 3) || !consecutiveHigh(in, t, p)) return false;
            }
        }
    return true;
}

std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["at_stride"] = [](const StrategyInput& in, const std::vector<Note>& v) { return bassChordLayout(in, v, true); };
    m["at_ragtime_alternating"] = [](const StrategyInput& in, const std::vector<Note>& v) { return bassChordLayout(in, v, false); };
    m["at_waltz"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto s = strokesOf(v);
        int np = pulsesPerBar(in), mid = midOf(in);
        Tick P = pulseOf(in);
        if (s.size() != static_cast<std::size_t>(in.bars * np)) return false;
        for (int b = 0; b < in.bars; ++b) {
            Tick bs = barStart(in, b);
            auto d = s.find(bs);
            if (d == s.end() || d->second.size() != 1 || d->second[0] >= mid || pcOf(d->second[0]) != rootAt(in, bs) || !durationsAre(v, bs, barLen(in))) return false;
            for (int i = 1; i < np; ++i) {
                auto it = s.find(bs + i * P);
                if (it == s.end() || it->second.size() < 3 || !allAtLeast(it->second, mid) || !durationsAre(v, bs + i * P, P / 2)) return false;
                if (!consecutiveHigh(in, bs + i * P, it->second)) return false;
            }
        }
        return true;
    };
    m["at_ostinato_development"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto s = strokesOf(v);
        Tick H = halfPulse(in);
        int mid = midOf(in);
        std::vector<std::set<Tick>> offs(static_cast<std::size_t>(in.bars));
        std::map<std::pair<Tick, std::vector<int>>, int> slotPitch;  // (offset, chord pcs) -> pitch: fixed slot index
        for (const auto& [t, p] : s) {
            if (p.size() != 1 || p[0] < mid || !durationsAre(v, t, H)) return false;
            int b = static_cast<int>((t - barStart(in, 0)) / barLen(in));
            offs[static_cast<std::size_t>(b)].insert(t - barStart(in, b));
            auto pcs = chordPcs(in, t);
            std::sort(pcs.begin(), pcs.end());
            auto [it, fresh] = slotPitch.emplace(std::make_pair(t - barStart(in, b), pcs), p[0]);
            if (!fresh && it->second != p[0]) return false;
        }
        if (!offs[0].count(0) || offs[0].size() < 3 || offs[0].size() > 4) return false;
        for (std::size_t b = 1; b < offs.size(); ++b)
            if (!std::includes(offs[b].begin(), offs[b].end(), offs[b - 1].begin(), offs[b - 1].end())) return false;
        return offs.back().size() > offs.front().size();
    };
    m["at_broken_contrary"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto s = strokesOf(v);
        int np = pulsesPerBar(in), mid = midOf(in);
        Tick P = pulseOf(in);
        if (s.size() != static_cast<std::size_t>(in.bars * np)) return false;
        for (int b = 0; b < in.bars; ++b) {
            int pl = 0, pu = 0;
            for (int i = 0; i < np; ++i) {
                Tick t = barStart(in, b) + i * P;
                auto it = s.find(t);
                if (it == s.end() || it->second.size() != 2 || !durationsAre(v, t, P)) return false;
                int lo = it->second[0], up = it->second[1];
                if (lo >= mid || up < mid) return false;
                if (i > 0) { int du = sgn(up - pu), dl = sgn(lo - pl); if (du == 0 || dl != -du) return false; }
                if (i == 1 && up < pu) {  // FR-007: each bar restarts upward unless a line has no room in its zone
                    bool room = false;
                    for (int x = pu + 1; x <= in.high; ++x) room = room || chordTone(in, t, x);
                    bool roomLow = false;
                    for (int x = in.low; x < pl; ++x) roomLow = roomLow || chordTone(in, t, x);
                    if (room && roomLow) return false;
                }
                pl = lo; pu = up;
            }
        }
        return true;
    };
    m["at_sparse_comping_response"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto s = strokesOf(v);
        Tick H = halfPulse(in), L = barLen(in);
        int mid = midOf(in);
        std::vector<int> count(static_cast<std::size_t>(in.bars), 0);
        for (const auto& [t, p] : s) {
            int b = static_cast<int>((t - barStart(in, 0)) / L);
            Tick off = t - barStart(in, b);
            if (off * 2 < L || (off / H) % 2 != 1 || off % H != 0) return false;
            if (p.size() < 3 || !allAtLeast(p, mid) || !durationsAre(v, t, H) || !consecutiveHigh(in, t, p)) return false;
            ++count[static_cast<std::size_t>(b)];
        }
        int freeSlots = 0;
        for (Tick k = 1; k * H < L; k += 2) if (2 * k * H >= L) ++freeSlots;
        for (int c : count) if (c < 1 || c > std::min(2, freeSlots)) return false;
        return true;
    };
    return m;
}

StrategyInput mkInput(Context c, int low = 48, int high = 84, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Piano; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext())},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}))},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}))},
            {"narrow_48_72", mkInput(catalogFixtureContext(), 48, 72)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}))}};
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestAccompanimentTextures : public QObject {
    Q_OBJECT
private slots:
    void registryContracts();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestAccompanimentTextures::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

void TestAccompanimentTextures::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("accompaniment"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Piano);
        QVERIFY(std::find(info.value().roles.begin(), info.value().roles.end(), TrackRole::Chords) != info.value().roles.end());
        QVERIFY(info.value().provenance.find("original") != std::string::npos);
    }
}

void TestAccompanimentTextures::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto e = genericViolation(ni.in, run(id, ni.in, seed));
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestAccompanimentTextures::propertiesHoldAcrossSeedsAndContexts() {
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

void TestAccompanimentTextures::propertyMatrixSeparatesStrategies() {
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

void TestAccompanimentTextures::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 48, 84, 1)), std::string("accompaniment.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 48, 71)), std::string("accompaniment.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 48, 72, 2)), std::string("ok"));
    }
    RandomStream rng(1);
    auto u = at::accompanimentTexture("at_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "accompaniment.unknown_strategy");
}

void TestAccompanimentTextures::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(at::accompanimentTexture(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

MG_QTEST_GUILESS_MAIN(test_accompaniment_textures, TestAccompanimentTextures)
#include "test_accompaniment_textures.moc"
