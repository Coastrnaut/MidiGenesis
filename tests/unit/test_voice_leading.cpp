// MG-226 acceptance: six voice-leading strategies checked against an exhaustive small-problem oracle and an
// independent dynamic program written here (never the library optimiser), signature properties with a
// distinctness matrix, typed infeasibility, pins (locks) and baseline preservation. Written before the
// implementation (red phase).
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <set>

#include "midigenesis/generators/voice_leading.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace vl = mg::gen::voicelead;

namespace {

using VV = std::vector<int>;
constexpr double kInf = std::numeric_limits<double>::infinity();

const std::vector<std::string> kIds = {"vl_shortest_path", "vl_assignment_motion", "vl_common_tone",
                                       "vl_contrary_outer", "vl_register_aware", "vl_spacing_targets"};

int pcOf(int p) { return ((p % 12) + 12) % 12; }
int sgn(int x) { return (x > 0) - (x < 0); }

struct Slot { std::vector<int> pcs; int root; Tick start; Tick end; };

std::vector<Slot> slotsOf(const StrategyInput& in) {
    Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
    std::vector<Slot> v;
    for (const auto& c : in.ctx.chords) {
        Tick s = std::max(t0, c.start), e = std::min(t1, c.start + c.duration);
        if (e > s) v.push_back({c.pitchClasses, c.root, s, e});
    }
    return v;
}

// Effective register (spec clarification): wider than 36 semitones -> the centred 36-semitone window.
std::pair<int, int> effRegister(int low, int high) {
    if (high - low <= 36) return {low, high};
    int lo = low + (high - low - 36) / 2;
    return {lo, lo + 36};
}

// ---- independent voicing rules (FR-001) ----
bool validVoicing(const VV& v, const Slot& s, int n, int low, int high, bool rootBass) {
    if (static_cast<int>(v.size()) != n) return false;
    std::set<int> pcs;
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (v[i] < low || v[i] > high) return false;
        if (std::find(s.pcs.begin(), s.pcs.end(), pcOf(v[i])) == s.pcs.end()) return false;
        if (i > 0 && v[i] <= v[i - 1]) return false;
        if (i > 0 && v[i] - v[i - 1] > (i == 1 ? 19 : 12)) return false;
        pcs.insert(pcOf(v[i]));
    }
    if (!pcs.count(pcOf(s.root))) return false;
    if (static_cast<int>(pcs.size()) != std::min(n, static_cast<int>(s.pcs.size()))) return false;
    if (rootBass && pcOf(v[0]) != pcOf(s.root)) return false;
    return true;
}

std::vector<VV> allVoicings(const Slot& s, int n, int low, int high, bool rootBass) {
    std::vector<int> tones;
    for (int p = low; p <= high; ++p) if (std::find(s.pcs.begin(), s.pcs.end(), pcOf(p)) != s.pcs.end()) tones.push_back(p);
    std::vector<VV> out;
    VV cur;
    std::function<void(std::size_t)> rec = [&](std::size_t from) {
        if (static_cast<int>(cur.size()) == n) { if (validVoicing(cur, s, n, low, high, rootBass)) out.push_back(cur); return; }
        for (std::size_t i = from; i < tones.size(); ++i) { cur.push_back(tones[i]); rec(i + 1); cur.pop_back(); }
    };
    rec(0);
    return out;
}

int mv(const VV& a, const VV& b) {
    if (a.size() != b.size()) return 1000000;
    int s = 0;
    for (std::size_t i = 0; i < a.size(); ++i) s += std::abs(a[i] - b[i]);
    return s;
}
int permMin(const VV& a, VV b) {
    std::sort(b.begin(), b.end());
    int best = 1000000;
    do {
        int s = 0;
        for (std::size_t i = 0; i < a.size(); ++i) s += std::abs(a[i] - b[i]);
        best = std::min(best, s);
    } while (std::next_permutation(b.begin(), b.end()));
    return best;
}
// Bottleneck-then-total key over every matching: (largest single-voice move, total move), lexicographic minimum.
std::pair<int, int> permKey(const VV& a, VV b) {
    std::sort(b.begin(), b.end());
    std::pair<int, int> best = {1000000, 1000000};
    do {
        int s = 0, mx = 0;
        for (std::size_t i = 0; i < a.size(); ++i) { s += std::abs(a[i] - b[i]); mx = std::max(mx, std::abs(a[i] - b[i])); }
        best = std::min(best, std::make_pair(mx, s));
    } while (std::next_permutation(b.begin(), b.end()));
    return best;
}
double meanOf(const VV& v) { double s = 0; for (int p : v) s += p; return s / double(v.size()); }

// ---- test-side objectives (spec FR-002..FR-007, clarifications) ----
struct TObj {
    std::function<bool(std::size_t, const VV&)> nodeOk = [](std::size_t, const VV&) { return true; };
    std::function<double(std::size_t, const VV&)> nodePen = [](std::size_t, const VV&) { return 0.0; };
    std::function<bool(std::size_t, const VV&, const VV&)> edgeOk = [](std::size_t, const VV&, const VV&) { return true; };
    std::function<double(std::size_t, const VV&, const VV&)> edgePen = [](std::size_t, const VV&, const VV&) { return 0.0; };
    bool rootBass = false;
};

double seqCost(const std::vector<VV>& seq, const TObj& o) {
    double c = 0;
    for (std::size_t k = 0; k < seq.size(); ++k) {
        if (!o.nodeOk(k, seq[k])) return kInf;
        c += o.nodePen(k, seq[k]);
        if (k > 0) {
            if (!o.edgeOk(k, seq[k - 1], seq[k])) return kInf;
            c += mv(seq[k - 1], seq[k]) + o.edgePen(k, seq[k - 1], seq[k]);
        }
    }
    return c;
}

// Exhaustive search over every sequence with the given first voicing.
double bruteMin(const std::vector<std::vector<VV>>& cands, const TObj& o, const VV& first) {
    double best = kInf;
    std::vector<VV> seq = {first};
    std::function<void()> rec = [&]() {
        if (seq.size() == cands.size()) { best = std::min(best, seqCost(seq, o)); return; }
        for (const auto& c : cands[seq.size()]) { seq.push_back(c); rec(); seq.pop_back(); }
    };
    rec();
    return best;
}

// Independent forward dynamic program (for full-size problems).
double dpMin(const std::vector<std::vector<VV>>& cands, const TObj& o, const VV& first) {
    if (!o.nodeOk(0, first)) return kInf;
    std::vector<VV> prev = {first};
    std::vector<double> cost = {o.nodePen(0, first)};
    for (std::size_t k = 1; k < cands.size(); ++k) {
        std::vector<double> nc(cands[k].size(), kInf);
        for (std::size_t j = 0; j < cands[k].size(); ++j) {
            if (!o.nodeOk(k, cands[k][j])) continue;
            for (std::size_t i = 0; i < prev.size(); ++i) {
                if (cost[i] == kInf || !o.edgeOk(k, prev[i], cands[k][j])) continue;
                nc[j] = std::min(nc[j], cost[i] + mv(prev[i], cands[k][j]) + o.edgePen(k, prev[i], cands[k][j]) + o.nodePen(k, cands[k][j]));
            }
        }
        prev = cands[k];
        cost = nc;
    }
    double best = kInf;
    for (double c : cost) best = std::min(best, c);
    return best;
}

double paramOr(const StrategyInput& in, const std::string& name, double def) {
    auto it = in.params.find(name);
    return it == in.params.end() ? def : it->second;
}
int voicesOf(const StrategyInput& in) { return static_cast<int>(paramOr(in, "voices", 4)); }

TObj objectiveFor(const std::string& id, const StrategyInput& in) {
    TObj o;
    auto [lo, hi] = effRegister(in.low, in.high);
    auto chs = slotsOf(in);
    if (id == "vl_shortest_path") o.rootBass = true;
    if (id == "vl_common_tone")
        o.edgeOk = [chs](std::size_t k, const VV& a, const VV& b) {
            for (std::size_t i = 0; i < a.size(); ++i)
                if (std::find(chs[k].pcs.begin(), chs[k].pcs.end(), pcOf(a[i])) != chs[k].pcs.end() && b[i] != a[i]) return false;
            return true;
        };
    if (id == "vl_contrary_outer") {
        o.edgeOk = [](std::size_t, const VV& a, const VV& b) {
            int lo2 = sgn(b.front() - a.front()), hi2 = sgn(b.back() - a.back());
            return !(lo2 != 0 && lo2 == hi2);
        };
        o.edgePen = [](std::size_t, const VV& a, const VV& b) {
            bool l = b.front() != a.front(), h = b.back() != a.back();
            return l != h ? 3.0 : 0.0;
        };
    }
    if (id == "vl_register_aware") {
        double T = lo + paramOr(in, "register", 0.3) * (hi - lo);
        o.nodeOk = [T](std::size_t, const VV& v) {
            if (std::abs(meanOf(v) - T) > 4.0) return false;
            for (std::size_t i = 1; i < v.size(); ++i) if (v[i - 1] < 52 && v[i] - v[i - 1] < 7) return false;
            return true;
        };
        o.nodePen = [T](std::size_t, const VV& v) { return 2.0 * std::abs(meanOf(v) - T); };
    }
    if (id == "vl_spacing_targets") {
        int n = voicesOf(in);
        int S = static_cast<int>(std::lround((n - 1) * (4.0 + 3.0 * paramOr(in, "spacing", 0.7))));
        o.nodeOk = [S](std::size_t, const VV& v) { return std::abs(v.back() - v.front() - S) <= 2; };
        o.nodePen = [S](std::size_t, const VV& v) { return 2.0 * std::abs(v.back() - v.front() - S); };
    }
    return o;
}

std::vector<std::vector<VV>> candidatesFor(const StrategyInput& in, bool rootBass) {
    auto [lo, hi] = effRegister(in.low, in.high);
    std::vector<std::vector<VV>> c;
    for (const auto& s : slotsOf(in)) c.push_back(allVoicings(s, voicesOf(in), lo, hi, rootBass));
    return c;
}

// Pitches sounding at each chord onset, ascending.
std::vector<VV> voicingsOf(const StrategyInput& in, const std::vector<Note>& notes) {
    std::vector<VV> out;
    for (const auto& s : slotsOf(in)) {
        VV v;
        for (const auto& n : notes) if (n.start <= s.start && n.end() > s.start) v.push_back(n.pitch);
        std::sort(v.begin(), v.end());
        out.push_back(v);
    }
    return out;
}
// Every voice attacks at every chord onset.
bool allRestruck(const StrategyInput& in, const std::vector<Note>& notes) {
    for (const auto& s : slotsOf(in))
        for (const auto& n : notes) if (n.start < s.start && n.end() > s.start) return false;
    return true;
}

bool allValid(const StrategyInput& in, const std::vector<VV>& vs, bool rootBass) {
    auto [lo, hi] = effRegister(in.low, in.high);
    auto chs = slotsOf(in);
    if (vs.size() != chs.size() || vs.empty()) return false;
    for (std::size_t k = 0; k < vs.size(); ++k) if (!validVoicing(vs[k], chs[k], voicesOf(in), lo, hi, rootBass)) return false;
    return true;
}

bool hardRulesHold(const std::vector<VV>& vs, const TObj& o) { return seqCost(vs, o) < kInf; }

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> signatures() {
    std::map<std::string, Prop> m;
    auto optimalUnder = [](const std::string& id) {
        return [id](const StrategyInput& in, const std::vector<Note>& n) {
            auto o = objectiveFor(id, in);
            auto vs = voicingsOf(in, n);
            if (!allValid(in, vs, o.rootBass) || !hardRulesHold(vs, o)) return false;
            return std::abs(seqCost(vs, o) - dpMin(candidatesFor(in, o.rootBass), o, vs.front())) < 1e-9;
        };
    };
    m["vl_shortest_path"] = [optimalUnder](const StrategyInput& in, const std::vector<Note>& n) { return allRestruck(in, n) && optimalUnder("vl_shortest_path")(in, n); };
    m["vl_assignment_motion"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        auto vs = voicingsOf(in, n);
        if (!allValid(in, vs, false) || !allRestruck(in, n)) return false;
        auto cands = candidatesFor(in, false);
        for (std::size_t k = 1; k < vs.size(); ++k) {
            std::pair<int, int> best = {1000000, 1000000};
            for (const auto& c : cands[k]) best = std::min(best, permKey(vs[k - 1], c));
            if (permKey(vs[k - 1], vs[k]) != best) return false;
        }
        return true;
    };
    m["vl_common_tone"] = [optimalUnder](const StrategyInput& in, const std::vector<Note>& n) {
        if (!optimalUnder("vl_common_tone")(in, n)) return false;
        auto chs = slotsOf(in);
        auto vs = voicingsOf(in, n);
        int held = 0;
        for (std::size_t k = 1; k < chs.size(); ++k)
            for (int p : vs[k - 1]) {
                if (std::find(chs[k].pcs.begin(), chs[k].pcs.end(), pcOf(p)) == chs[k].pcs.end()) continue;
                bool tied = false, restruck = false;
                for (const auto& x : n) {
                    if (x.pitch != p) continue;
                    if (x.start < chs[k].start && x.end() > chs[k].start) tied = true;
                    if (x.start == chs[k].start) restruck = true;
                }
                if (!tied || restruck) return false;
                ++held;
            }
        return held > 0;
    };
    m["vl_contrary_outer"] = [optimalUnder](const StrategyInput& in, const std::vector<Note>& n) {
        if (!allRestruck(in, n) || !optimalUnder("vl_contrary_outer")(in, n)) return false;
        auto vs = voicingsOf(in, n);
        for (std::size_t k = 1; k < vs.size(); ++k)
            if (sgn(vs[k].front() - vs[k - 1].front()) * sgn(vs[k].back() - vs[k - 1].back()) == -1) return true;
        return vs.size() < 2;
    };
    m["vl_register_aware"] = [optimalUnder](const StrategyInput& in, const std::vector<Note>& n) { return allRestruck(in, n) && optimalUnder("vl_register_aware")(in, n); };
    m["vl_spacing_targets"] = [optimalUnder](const StrategyInput& in, const std::vector<Note>& n) { return allRestruck(in, n) && optimalUnder("vl_spacing_targets")(in, n); };
    return m;
}

StrategyInput mkInput(Context c, int low, int high, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Piano; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}

std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext(), 48, 84)},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}), 50, 86)},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}), 45, 81)},
            {"gmajor_sevenths", mkInput(makeContext(7, "major", 4, 4, {"Imaj7", "vi7", "ii7", "V7"}), 48, 84)}};
}

// Small problems for the exhaustive oracle: 4 chords, a 24-semitone register.
std::vector<NamedInput> smallInputs() {
    return {{"small_dminor", mkInput(makeContext(2, "minor", 4, 4, {"i", "VI", "III", "VII"}, 4), 55, 79, 4)},
            {"small_cmajor", mkInput(makeContext(0, "major", 4, 4, {"I", "vi", "IV", "V"}, 4), 52, 76, 4)},
            {"small_sevenths", mkInput(makeContext(5, "major", 3, 4, {"I", "ii7", "V7", "I"}, 4), 53, 77, 4)},
            {"small_aminor", mkInput(makeContext(9, "minor", 4, 4, {"i", "iv", "V", "i"}, 4), 50, 74, 4)}};
}

}  // namespace

class TestVoiceLeading : public QObject {
    Q_OBJECT
private slots:
    void enumerationMatchesIndependentRules() {
        for (const auto& ni : validInputs()) {
            auto chs = slotsOf(ni.in);
            QVERIFY(!chs.empty());
            for (int n : {3, 4, 5})
                for (bool rb : {false, true}) {
                    const auto& s = chs[1];
                    auto lib = vl::enumerateVoicings(s.pcs, s.root, n, ni.in.low, ni.in.high, rb);
                    QVERIFY2(lib.ok(), ni.name.c_str());
                    QCOMPARE(lib.value(), allVoicings(s, n, ni.in.low, ni.in.high, rb));
                }
        }
        auto big = vl::enumerateVoicings({0, 2, 4, 5, 7, 9, 11}, 0, 5, 0, 127, false);  // diatonic cluster chord, full MIDI range
        QVERIFY(!big.ok() && big.error().code == "voicelead.too_large");
    }

    void movementIsMinimumMatching() {
        RandomStream r(226);
        for (int k = 0; k < 500; ++k) {
            int n = r.range(3, 5);
            std::set<int> a, b;
            while (static_cast<int>(a.size()) < n) a.insert(r.range(40, 90));
            while (static_cast<int>(b.size()) < n) b.insert(r.range(40, 90));
            VV va(a.begin(), a.end()), vb(b.begin(), b.end());
            QCOMPARE(vl::movement(va, vb), permMin(va, vb));
            QCOMPARE(vl::movement(va, vb), mv(va, vb));
            QCOMPARE(vl::bottleneck(va, vb), permKey(va, vb).first);  // the sorted matching is also bottleneck-optimal
        }
    }

    void registryContracts() {
        for (const auto& id : kIds) {
            auto info = GeneratorRegistry::builtin().info(id);
            QVERIFY2(info.ok(), id.c_str());
            QCOMPARE(info.value().category, std::string("voice_leading"));
            QCOMPARE(info.value().version, 1);
            QVERIFY(info.value().provenance.find("original") != std::string::npos);
            QVERIFY(info.value().roles.front() == TrackRole::Piano);
        }
    }

    void typedInfeasibility() {
        for (const auto& id : kIds) {
            StrategyInput narrow = mkInput(catalogFixtureContext(), 60, 72);
            auto r = GeneratorRegistry::builtin().run(id, narrow, RandomStream(4));
            QVERIFY2(!r.ok() && r.error().code == "voicelead.infeasible", (id + " narrow").c_str());
            StrategyInput none = mkInput(makeContext(7, "major", 4, 4, {}), 48, 84);
            auto r2 = GeneratorRegistry::builtin().run(id, none, RandomStream(4));
            QVERIFY2(!r2.ok() && r2.error().code == "voicelead.no_harmony", (id + " no harmony").c_str());
            // a very wide register is narrowed to the centred 36-semitone window
            StrategyInput wide = mkInput(catalogFixtureContext(), 21, 108);
            auto w = run(id, wide, 3);
            QVERIFY2(!w.empty(), (id + " wide").c_str());
            auto [lo, hi] = effRegister(21, 108);
            for (const auto& n : w) QVERIFY(n.pitch >= lo && n.pitch <= hi);
        }
    }

    void validAcrossSeedsAndContexts() {
        for (const auto& ni : validInputs()) {
            for (const auto& id : kIds) {
                std::set<std::string> fps;
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    auto n = run(id, ni.in, seed);
                    std::string tag = id + " @ " + ni.name + " seed " + std::to_string(seed);
                    QVERIFY2(!n.empty(), tag.c_str());
                    Tick t0 = ni.in.ctx.barTick(0), t1 = ni.in.ctx.barTick(ni.in.bars);
                    for (const auto& x : n) {
                        QVERIFY2(x.start >= t0 && x.end() <= t1 && x.duration > 0, tag.c_str());
                        QVERIFY2(x.pitch >= ni.in.low && x.pitch <= ni.in.high, tag.c_str());
                        QVERIFY2(x.velocity == 84 || x.velocity == 76, tag.c_str());
                    }
                    auto o = objectiveFor(id, ni.in);
                    auto vs = voicingsOf(ni.in, n);
                    QVERIFY2(allValid(ni.in, vs, o.rootBass), (tag + ": invalid voicing").c_str());
                    QCOMPARE(run(id, ni.in, seed), n);
                    fps.insert(catalogFingerprint(n));
                }
                QVERIFY2(fps.size() >= 3, (id + " @ " + ni.name + " seed variety").c_str());
            }
        }
    }

    void signaturesHoldInAllContexts() {
        auto props = signatures();
        for (const auto& ni : validInputs())
            for (const auto& id : kIds)
                for (std::uint64_t seed = 1; seed <= 5; ++seed)
                    QVERIFY2(props.at(id)(ni.in, run(id, ni.in, seed)), (id + " signature fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
    }

    void exhaustiveOracleOnSmallProblems() {
        std::map<std::string, int> checked;
        for (const auto& ni : smallInputs()) {
            for (const auto& id : kIds) {
                std::vector<int> voiceCounts = {4};
                if (id != "vl_register_aware" && id != "vl_spacing_targets") voiceCounts = {3, 4};
                for (int n : voiceCounts) {
                    for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                        auto in = ni.in;
                        if (voiceCounts.size() > 1) in.params["voices"] = n;
                        std::string tag = id + " @ " + ni.name + " v" + std::to_string(n) + " seed " + std::to_string(seed);
                        auto res = GeneratorRegistry::builtin().run(id, in, RandomStream(seed));
                        auto o = objectiveFor(id, in);
                        auto cands = candidatesFor(in, o.rootBass);
                        if (!res.ok()) {
                            QVERIFY2(res.error().code == "voicelead.infeasible", tag.c_str());
                            continue;
                        }
                        auto vs = voicingsOf(in, res.value());
                        QVERIFY2(allValid(in, vs, o.rootBass), tag.c_str());
                        if (id == "vl_assignment_motion") {
                            for (std::size_t k = 1; k < vs.size(); ++k) {
                                std::pair<int, int> best = {1000000, 1000000};
                                for (const auto& c : cands[k]) best = std::min(best, permKey(vs[k - 1], c));
                                QVERIFY2(permKey(vs[k - 1], vs[k]) == best, tag.c_str());
                            }
                        } else {
                            double brute = bruteMin(cands, o, vs.front());
                            QVERIFY2(brute < kInf, tag.c_str());
                            QVERIFY2(std::abs(seqCost(vs, o) - brute) < 1e-9, (tag + ": not the exhaustive minimum").c_str());
                        }
                        ++checked[id];
                    }
                }
            }
        }
        for (const auto& id : kIds) {
            qInfo("oracle cases %s: %d", id.c_str(), checked[id]);
            QVERIFY2(checked[id] >= 20, (id + " oracle cases " + std::to_string(checked[id])).c_str());
        }
    }

    void signatureMatrixIsDiagonal() {
        auto props = signatures();
        std::vector<std::string> outs = kIds;
        for (const char* old : {"comp_block", "pad_voice_led"}) outs.push_back(old);
        for (const auto& id : kIds) {
            for (const auto& o : outs) {
                if (o == id) continue;
                // The property must fail on at least one seed in at least one of the four valid contexts. (Local
                // bottleneck optimality also holds for the deterministic pad_voice_led on triad progressions; the
                // E major context separates them. Recorded in .autonomy/evidence/MG-226/notes.txt.)
                int holds = 0, total = 0;
                for (const auto& ni : validInputs())
                    for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += props.at(id)(ni.in, run(o, ni.in, seed)) ? 1 : 0;
                QVERIFY2(holds < total, (id + " signature also holds for " + o).c_str());
            }
        }
    }

    void pinsAreLocks() {
        auto in = validInputs().front().in;
        auto chs = slotsOf(in);
        std::vector<std::vector<vl::Voicing>> cands;
        std::vector<std::vector<VV>> testCands;
        for (const auto& s : chs) {
            cands.push_back(vl::enumerateVoicings(s.pcs, s.root, 4, 48, 84, false).value());
            testCands.push_back(allVoicings(s, 4, 48, 84, false));
        }
        vl::Objective obj;
        TObj tobj;
        VV first = cands[0][cands[0].size() / 2];
        VV pin = cands[3][cands[3].size() - 1];
        auto r = vl::optimise(cands, obj, first, {{3, pin}});
        QVERIFY(r.ok());
        QCOMPARE(r.value()[0], first);
        QCOMPARE(r.value()[3], pin);
        auto pinned = testCands;
        pinned[3] = {pin};
        QVERIFY(std::abs(vl::sequenceCost(r.value(), obj) - dpMin(pinned, tobj, first)) < 1e-9);
        // without pins the optimum is the unconstrained minimum and no worse than the pinned one
        auto free = vl::optimise(cands, obj, first);
        QVERIFY(free.ok());
        QVERIFY(std::abs(vl::sequenceCost(free.value(), obj) - dpMin(testCands, tobj, first)) < 1e-9);
        // a pin that is not a valid voicing, or that breaks a hard rule, is refused
        auto bad = vl::optimise(cands, obj, first, {{2, VV{49, 50, 51, 52}}});
        QVERIFY(!bad.ok() && bad.error().code == "voicelead.locked");
        vl::Objective strict;
        strict.nodeOk = [pin](std::size_t k, const vl::Voicing& v) { return k != 3 || v != pin; };
        auto broken = vl::optimise(cands, strict, first, {{3, pin}});
        QVERIFY(!broken.ok() && broken.error().code == "voicelead.locked");
        // chords (locked or not) are only read
        for (auto& c : in.ctx.chords) c.locked = true;
        auto before = in.ctx.chords;
        QVERIFY(!run("vl_shortest_path", in, 2).empty());
        QCOMPARE(in.ctx.chords, before);
    }

    // Plan performance goal: the catalog fixture runs well under 100 ms per strategy (Release); Debug is only
    // bounded loosely here and the measured values are logged as evidence.
    void timingOnCatalogFixture() {
        const auto& reg = GeneratorRegistry::builtin();
        for (const auto& id : kIds) {
            auto in = catalogFixtureInput(reg.info(id).value());
            QElapsedTimer t;
            t.start();
            QVERIFY(reg.run(id, in, RandomStream(kCatalogFixtureSeed)).ok());
            qint64 ms = t.elapsed();
            qInfo("timing %s: %lld ms", id.c_str(), static_cast<long long>(ms));
            QVERIFY2(ms < 2000, id.c_str());
        }
    }

    void baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }
};

MG_QTEST_GUILESS_MAIN(test_voice_leading, TestVoiceLeading)
#include "test_voice_leading.moc"
