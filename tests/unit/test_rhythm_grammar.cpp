// MG-231 acceptance: seven rhythm-grammar strategies. Fixed variants are compared with hand-written exact rational
// onset/accent fixtures in 4/4, 3/4 and 6/8; seeded variants must satisfy a grammar property read only from the
// rendered notes (layer = register half, accent = velocity band); each property must fail for the other strategies
// and for comparable existing ones. Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/generators/rhythm_grammar.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace rg = mg::gen::rgram;

namespace {

const std::vector<std::string> kIds = {"rg_additive_grouping", "rg_metric_displacement", "rg_complementary", "rg_hocket",
                                       "rg_hemiola", "rg_cross_rhythm", "rg_alternating_density"};
const std::vector<std::string> kExisting = {"additive_meter_riff", "motif_metric_displacement", "hocket", "polyrhythm_layers",
                                            "motif_metric_reinterpretation"};

// ---------------- reading notes (independent of the implementation) ----------------
struct Ev { Tick start; Tick dur; int pitch; int layer; int accent; };
int midOf(const StrategyInput& in) { return (in.low + in.high) / 2; }
std::vector<Ev> readNotes(const StrategyInput& in, const std::vector<Note>& notes) {
    std::vector<Ev> v;
    for (const auto& n : notes) v.push_back({n.start, n.duration, n.pitch, n.pitch < midOf(in) ? 0 : 1, n.velocity >= 100 ? 2 : n.velocity >= 80 ? 1 : 0});
    std::sort(v.begin(), v.end(), [](const Ev& a, const Ev& b) { return std::tie(a.start, a.layer) < std::tie(b.start, b.layer); });
    return v;
}
Tick barStart(const StrategyInput& in, int k) { return in.ctx.barTick(in.startBar + k); }
Tick barLen(const StrategyInput& in) { return barStart(in, 1) - barStart(in, 0); }
Tick beatLen(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar); }
Tick pulseLen(const StrategyInput& in) { return beatLen(in) / 2; }
int pulsesPerBar(const StrategyInput& in) { return static_cast<int>(barLen(in) / pulseLen(in)); }
int barOfT(const StrategyInput& in, Tick t) { return in.ctx.timeMap.tickToBar(t).bar - in.startBar; }

// ---------------- exact rational fixtures ----------------
// (bar, num, den, layer, accent): onset at barStart(bar) + num/den of a bar, compared without rounding.
struct Fx { int bar; int num; int den; int layer; int accent; };
std::string compareFixture(const StrategyInput& in, const std::vector<Ev>& got, std::vector<Fx> want) {
    if (got.size() != want.size()) return "event count " + std::to_string(got.size()) + " != " + std::to_string(want.size());
    std::sort(want.begin(), want.end(), [](const Fx& a, const Fx& b) {
        long long l = static_cast<long long>(a.bar) * a.den * b.den + static_cast<long long>(a.num) * b.den;
        long long r = static_cast<long long>(b.bar) * a.den * b.den + static_cast<long long>(b.num) * a.den;
        return l != r ? l < r : a.layer < b.layer;
    });
    for (std::size_t i = 0; i < got.size(); ++i) {
        const Fx& f = want[i];
        if ((got[i].start - barStart(in, f.bar)) * f.den != static_cast<Tick>(f.num) * barLen(in))
            return "onset " + std::to_string(i) + " at tick " + std::to_string(got[i].start) + " expected bar " + std::to_string(f.bar) + " + " + std::to_string(f.num) + "/" + std::to_string(f.den);
        if (got[i].layer != f.layer) return "layer at event " + std::to_string(i);
        if (got[i].accent != f.accent) return "accent at event " + std::to_string(i) + ": " + std::to_string(got[i].accent) + " expected " + std::to_string(f.accent);
    }
    return {};
}
// One-bar pattern repeated: (pulse, layer, accent) over den pulses.
std::vector<Fx> everyBar(int bars, int den, const std::vector<std::tuple<int, int, int>>& bar) {
    std::vector<Fx> v;
    for (int b = 0; b < bars; ++b) for (auto [p, l, a] : bar) v.push_back({b, p, den, l, a});
    return v;
}
std::vector<std::tuple<int, int, int>> pulses(const std::vector<int>& ps, int layer, int strongAt = -1, int mediumOthers = 1) {
    std::vector<std::tuple<int, int, int>> v;
    for (int p : ps) v.push_back({p, layer, p == strongAt ? 2 : mediumOthers});
    return v;
}
std::vector<std::tuple<int, int, int>> cat(std::vector<std::tuple<int, int, int>> a, const std::vector<std::tuple<int, int, int>>& b) { a.insert(a.end(), b.begin(), b.end()); return a; }

StrategyInput mkInput(Context c, int low, int high, int bars) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Lead; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
StrategyInput in44(int bars = 4) { return mkInput(catalogFixtureContext(), 60, 91, bars); }
StrategyInput in34(int bars = 4) { return mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}), 60, 88, bars); }
StrategyInput in68(int bars = 4) { return mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}), 60, 88, bars); }

std::vector<Note> runVariant(const std::string& id, StrategyInput in, int variant, std::uint64_t seed = 7) {
    return run(id, std::move(in), seed, {{"variant", double(variant)}});
}

// Hand-written fixtures (SC-001). Pulses: eighths in 4/4 and 3/4, sixteenths in 6/8 (12 per bar).
struct FixtureCase { std::string id; int variant; std::string metre; std::vector<Fx> want; };
std::vector<FixtureCase> fixtures() {
    std::vector<FixtureCase> f;
    // additive: threes first (v1) / reversed (v2); 3/4 uses twelve sixteenths
    f.push_back({"rg_additive_grouping", 1, "4/4", everyBar(4, 8, pulses({0, 3, 6}, 0, 0))});
    f.push_back({"rg_additive_grouping", 1, "3/4", everyBar(4, 12, pulses({0, 3, 6, 8, 10}, 0, 0))});
    f.push_back({"rg_additive_grouping", 1, "6/8", everyBar(4, 12, pulses({0, 3, 6, 8, 10}, 0, 0))});
    f.push_back({"rg_additive_grouping", 2, "4/4", everyBar(4, 8, pulses({0, 2, 5}, 0, 0))});
    f.push_back({"rg_additive_grouping", 2, "3/4", everyBar(4, 12, pulses({0, 2, 4, 6, 9}, 0, 0))});
    f.push_back({"rg_additive_grouping", 2, "6/8", everyBar(4, 12, pulses({0, 2, 4, 6, 9}, 0, 0))});
    // displacement: figure {0, 2, N/2+1} in bars 0-1, rotated by k = 1 (v1) or 3 (v2) in bars 2-3
    auto disp = [](int den, const std::vector<int>& plain, int plainStrong, const std::vector<int>& moved, int movedStrong) {
        std::vector<Fx> v;
        for (int b = 0; b < 4; ++b)
            for (int p : (b < 2 ? plain : moved)) v.push_back({b, p, den, 0, p == (b < 2 ? plainStrong : movedStrong) ? 2 : 1});
        return v;
    };
    f.push_back({"rg_metric_displacement", 1, "4/4", disp(8, {0, 2, 5}, 0, {1, 3, 6}, 1)});
    f.push_back({"rg_metric_displacement", 1, "3/4", disp(6, {0, 2, 4}, 0, {1, 3, 5}, 1)});
    f.push_back({"rg_metric_displacement", 1, "6/8", disp(12, {0, 2, 7}, 0, {1, 3, 8}, 1)});
    f.push_back({"rg_metric_displacement", 2, "4/4", disp(8, {0, 2, 5}, 0, {0, 3, 5}, 3)});
    f.push_back({"rg_metric_displacement", 2, "3/4", disp(6, {0, 2, 4}, 0, {1, 3, 5}, 3)});
    f.push_back({"rg_metric_displacement", 2, "6/8", disp(12, {0, 2, 7}, 0, {3, 5, 10}, 3)});
    // complementary: layer 0 = A (strong at 0, else none), layer 1 = complement (medium on its first pulse, else none)
    auto comp = [](int den, const std::vector<int>& a, const std::vector<int>& b) {
        return everyBar(4, den, cat(pulses(a, 0, 0, 0), pulses(b, 1, -1, 0)));
    };
    auto fixFirst = [](std::vector<Fx> v, int den, int firstB) {
        for (auto& x : v) if (x.layer == 1 && x.num == firstB && x.den == den) x.accent = 1;
        return v;
    };
    f.push_back({"rg_complementary", 1, "4/4", fixFirst(comp(8, {0, 2, 3, 6}, {1, 4, 5, 7}), 8, 1)});
    f.push_back({"rg_complementary", 1, "3/4", fixFirst(comp(6, {0, 2, 3, 4}, {1, 5}), 6, 1)});
    f.push_back({"rg_complementary", 1, "6/8", fixFirst(comp(12, {0, 2, 3, 10}, {1, 4, 5, 6, 7, 8, 9, 11}), 12, 1)});
    f.push_back({"rg_complementary", 2, "4/4", fixFirst(comp(8, {0, 3, 4, 7}, {1, 2, 5, 6}), 8, 1)});
    f.push_back({"rg_complementary", 2, "3/4", fixFirst(comp(6, {0, 3, 4, 5}, {1, 2}), 6, 1)});
    f.push_back({"rg_complementary", 2, "6/8", fixFirst(comp(12, {0, 3, 4, 11}, {1, 2, 5, 6, 7, 8, 9, 10}), 12, 1)});
    // hocket: period-12 layer tables written out; strong on downbeats, medium on other run starts
    auto hock = [](int den, const std::vector<int>& layers, const std::set<int>& runStarts) {
        std::vector<Fx> v;
        for (int p = 0; p < 4 * den; ++p) {
            int acc = p % den == 0 ? 2 : runStarts.count(p % 12) ? 1 : 0;
            v.push_back({p / den, p % den, den, layers[static_cast<std::size_t>(p % 12)], acc});
        }
        return v;
    };
    const std::vector<int> h1 = {0, 1, 1, 0, 0, 0, 1, 0, 0, 1, 1, 1}, h2 = {0, 0, 0, 1, 1, 0, 1, 1, 1, 0, 0, 1};
    const std::set<int> s1 = {0, 1, 3, 6, 7, 9}, s2 = {0, 3, 5, 6, 9, 11};
    for (auto [m, den] : {std::pair<std::string, int>{"4/4", 8}, {"3/4", 6}, {"6/8", 12}}) {
        f.push_back({"rg_hocket", 1, m, hock(den, h1, s1)});
        f.push_back({"rg_hocket", 2, m, hock(den, h2, s2)});
    }
    // hemiola: metric unit = one onset per beat (strong on downbeats); hemiola unit = 0, 2/3, 4/3 bar, all strong
    auto hemi = [](int beats, bool metricFirst) {
        std::vector<Fx> v;
        for (int unit = 0; unit < 2; ++unit) {
            bool metric = (unit == 0) == metricFirst;
            int b0 = 2 * unit;
            if (metric) { for (int b = b0; b < b0 + 2; ++b) for (int k = 0; k < beats; ++k) v.push_back({b, k, beats, 0, k == 0 ? 2 : 0}); }
            else { v.push_back({b0, 0, 3, 0, 2}); v.push_back({b0, 2, 3, 0, 2}); v.push_back({b0 + 1, 1, 3, 0, 2}); }
        }
        return v;
    };
    f.push_back({"rg_hemiola", 1, "4/4", hemi(4, true)});
    f.push_back({"rg_hemiola", 1, "3/4", hemi(3, true)});
    f.push_back({"rg_hemiola", 1, "6/8", hemi(6, true)});
    f.push_back({"rg_hemiola", 2, "4/4", hemi(4, false)});
    f.push_back({"rg_hemiola", 2, "3/4", hemi(3, false)});
    f.push_back({"rg_hemiola", 2, "6/8", hemi(6, false)});
    // cross-rhythm: beats in layer 0; layer 1 every s pulses from the start across bar lines
    auto cross = [](int den, int beatsPerBar, const std::vector<int>& onsets) {
        std::vector<Fx> v;
        for (int b = 0; b < 4; ++b) for (int k = 0; k < beatsPerBar; ++k) v.push_back({b, k * (den / beatsPerBar), den, 0, k == 0 ? 2 : 1});
        for (int p : onsets) v.push_back({p / den, p % den, den, 1, p % den == 0 ? 2 : 1});
        return v;
    };
    f.push_back({"rg_cross_rhythm", 1, "4/4", cross(8, 4, {0, 3, 6, 9, 12, 15, 18, 21, 24, 27, 30})});
    f.push_back({"rg_cross_rhythm", 1, "3/4", cross(6, 3, {0, 5, 10, 15, 20})});
    f.push_back({"rg_cross_rhythm", 1, "6/8", cross(12, 6, {0, 5, 10, 15, 20, 25, 30, 35, 40, 45})});
    f.push_back({"rg_cross_rhythm", 2, "4/4", cross(8, 4, {0, 5, 10, 15, 20, 25, 30})});
    f.push_back({"rg_cross_rhythm", 2, "3/4", cross(6, 3, {0, 7, 14, 21})});
    f.push_back({"rg_cross_rhythm", 2, "6/8", cross(12, 6, {0, 7, 14, 21, 28, 35, 42})});
    // alternating density: sparse {0 strong, 1/2 medium}; dense every pulse, strong 0, medium on beats
    auto dens = [](int den, int pulsesPerBeat, bool sparseFirst) {
        std::vector<Fx> v;
        for (int b = 0; b < 4; ++b) {
            if ((b % 2 == 0) == sparseFirst) { v.push_back({b, 0, 2, 0, 2}); v.push_back({b, 1, 2, 0, 1}); }
            else for (int p = 0; p < den; ++p) v.push_back({b, p, den, 0, p == 0 ? 2 : p % pulsesPerBeat == 0 ? 1 : 0});
        }
        return v;
    };
    f.push_back({"rg_alternating_density", 1, "4/4", dens(8, 2, true)});
    f.push_back({"rg_alternating_density", 1, "3/4", dens(6, 2, true)});
    f.push_back({"rg_alternating_density", 1, "6/8", dens(12, 2, true)});
    f.push_back({"rg_alternating_density", 2, "4/4", dens(8, 2, false)});
    f.push_back({"rg_alternating_density", 2, "3/4", dens(6, 2, false)});
    f.push_back({"rg_alternating_density", 2, "6/8", dens(12, 2, false)});
    return f;
}
StrategyInput inputFor(const std::string& metre) { return metre == "4/4" ? in44() : metre == "3/4" ? in34() : in68(); }

// ---------------- grammar properties on rendered notes (SC-002, SC-003) ----------------
using Prop = std::function<bool(const StrategyInput&, const std::vector<Ev>&)>;
std::vector<Ev> layerOf(const std::vector<Ev>& v, int l) { std::vector<Ev> r; for (const auto& e : v) if (e.layer == l) r.push_back(e); return r; }
std::vector<Ev> inBar(const StrategyInput& in, const std::vector<Ev>& v, int b) { std::vector<Ev> r; for (const auto& e : v) if (barOfT(in, e.start) == b) r.push_back(e); return r; }
bool onGrid(Tick t, Tick from, Tick u) { return (t - from) % u == 0; }
std::vector<int> scalePitchesOf(const StrategyInput& in) { std::vector<int> v; for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p); return v; }

std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["rg_additive_grouping"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        if (v.empty() || !layerOf(v, 1).empty()) return false;
        Tick u = pulsesPerBar(in) == 6 ? pulseLen(in) / 2 : pulseLen(in);
        std::set<std::vector<Tick>> shapes;
        for (int b = 0; b < in.bars; ++b) {
            auto e = inBar(in, v, b);
            Tick s = barStart(in, b);
            if (e.empty() || e.front().start != s || e.front().accent != 2) return false;
            std::vector<Tick> gaps;
            bool two = false, three = false;
            for (std::size_t i = 0; i < e.size(); ++i) {
                Tick next = i + 1 < e.size() ? e[i + 1].start : barStart(in, b + 1), g = next - e[i].start;
                if (g != 2 * u && g != 3 * u) return false;
                if (e[i].dur != g || (i > 0 && e[i].accent != 1)) return false;
                two = two || g == 2 * u; three = three || g == 3 * u;
                gaps.push_back(g);
            }
            if (!two || !three) return false;
            shapes.insert(gaps);
        }
        return shapes.size() >= 2;
    };
    m["rg_metric_displacement"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        if (v.empty() || !layerOf(v, 1).empty()) return false;
        int N = pulsesPerBar(in), h = (in.bars + 1) / 2;
        Tick u = pulseLen(in);
        auto shape = [&](int b) {
            std::vector<std::pair<int, int>> s;
            for (const auto& e : inBar(in, v, b)) { if (!onGrid(e.start, barStart(in, b), u)) return std::vector<std::pair<int, int>>{{-1, -1}}; s.push_back({static_cast<int>((e.start - barStart(in, b)) / u), e.accent}); }
            std::sort(s.begin(), s.end());
            return s;
        };
        auto plain = shape(0), moved = shape(h);
        if (plain.size() < 3 || plain.front() != std::make_pair(0, 2)) return false;
        for (int b = 1; b < in.bars; ++b) if (shape(b) != (b < h ? plain : moved)) return false;
        for (int k = 1; k < N; k += 2) {
            std::vector<std::pair<int, int>> r;
            for (auto [p, a] : plain) r.push_back({(p + k) % N, a});
            std::sort(r.begin(), r.end());
            if (r == moved) return true;
        }
        return false;
    };
    m["rg_complementary"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        int N = pulsesPerBar(in);
        Tick u = pulseLen(in);
        std::vector<int> first;
        for (int b = 0; b < in.bars; ++b) {
            std::vector<int> owner(static_cast<std::size_t>(N), -1);
            for (const auto& e : inBar(in, v, b)) {
                if (!onGrid(e.start, barStart(in, b), u) || e.dur != u) return false;
                auto p = static_cast<std::size_t>((e.start - barStart(in, b)) / u);
                if (owner[p] != -1) return false;
                owner[p] = e.layer;
            }
            if (std::find(owner.begin(), owner.end(), -1) != owner.end()) return false;
            if (b == 0) first = owner; else if (owner != first) return false;
        }
        int sizeA = static_cast<int>(std::count(first.begin(), first.end(), 0));
        if (8 * sizeA < 3 * N || 8 * sizeA > 5 * N) return false;  // FR-005: 3N/8 <= |A| <= 5N/8
        bool adj0 = false, adj1 = false;
        for (int p = 0; p + 1 < N; ++p) if (first[static_cast<std::size_t>(p)] == first[static_cast<std::size_t>(p + 1)]) (first[static_cast<std::size_t>(p)] == 0 ? adj0 : adj1) = true;
        return adj0 && adj1;
    };
    m["rg_hocket"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        Tick u = pulseLen(in), t0 = barStart(in, 0);
        if (static_cast<Tick>(v.size()) * u != barStart(in, in.bars) - t0) return false;
        std::set<int> runs;
        int run = 1;
        for (std::size_t i = 0; i < v.size(); ++i) {
            if (v[i].start != t0 + static_cast<Tick>(i) * u || v[i].dur != u) return false;
            if (i == 0) continue;
            int a = v[i - 1].pitch - 12 * v[i - 1].layer, b = v[i].pitch - 12 * v[i].layer;
            auto sp = scalePitchesOf(in);
            auto ia = std::find(sp.begin(), sp.end(), a), ib = std::find(sp.begin(), sp.end(), b);
            if (ia == sp.end() || ib == sp.end() || std::abs(ia - ib) != 1) return false;
            if (v[i].layer == v[i - 1].layer) ++run; else { runs.insert(run); run = 1; }
        }
        runs.insert(run);
        return runs.size() >= 2 && *runs.rbegin() <= 3 && layerOf(v, 0).size() > 0 && layerOf(v, 1).size() > 0;
    };
    m["rg_hemiola"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        if (v.empty() || !layerOf(v, 1).empty() || in.bars < 4) return false;
        int beats = in.ctx.timeMap.meterAtBar(in.startBar).numerator;
        std::vector<int> kinds;
        for (int unit = 0; 2 * unit + 1 < in.bars; ++unit) {
            Tick s = barStart(in, 2 * unit), len = barStart(in, 2 * unit + 2) - s;
            std::vector<Ev> e;
            for (const auto& x : v) if (x.start >= s && x.start < s + len) e.push_back(x);
            bool hem = e.size() == 3;
            for (std::size_t i = 0; hem && i < 3; ++i) hem = e[i].start == s + static_cast<Tick>(i) * len / 3 && e[i].accent == 2 && e[i].dur == len / 3 && len % 3 == 0;
            bool met = static_cast<int>(e.size()) == 2 * beats;
            for (std::size_t i = 0; met && i < e.size(); ++i) met = e[i].start == s + static_cast<Tick>(i) * beatLen(in) && e[i].accent == (static_cast<int>(i) % beats == 0 ? 2 : 0);
            if (!hem && !met) return false;
            kinds.push_back(hem ? 1 : 0);
        }
        for (std::size_t i = 1; i < kinds.size(); ++i) if (kinds[i] == kinds[i - 1]) return false;
        return kinds.size() >= 2;
    };
    m["rg_cross_rhythm"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        auto l0 = layerOf(v, 0), l1 = layerOf(v, 1);
        Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars), u = pulseLen(in), beat = beatLen(in);
        if (static_cast<Tick>(l0.size()) * beat != t1 - t0) return false;
        for (std::size_t i = 0; i < l0.size(); ++i) if (l0[i].start != t0 + static_cast<Tick>(i) * beat) return false;
        if (l1.size() < 3) return false;
        Tick step = l1[1].start - l1[0].start;
        int N = pulsesPerBar(in);
        if (l1[0].start != t0 || step % u) return false;
        int s = static_cast<int>(step / u);
        if ((s != 3 && s != 5 && s != 7) || N % s == 0) return false;
        for (std::size_t i = 0; i < l1.size(); ++i) if (l1[i].start != t0 + static_cast<Tick>(i) * step) return false;
        return l1.back().start + step >= t1;
    };
    m["rg_alternating_density"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        if (v.empty() || !layerOf(v, 1).empty()) return false;
        int N = pulsesPerBar(in), prev = -1;
        for (int b = 0; b < in.bars; ++b) {
            auto e = inBar(in, v, b);
            int kind;
            if (e.size() == 2 && e[0].start == barStart(in, b) && e[1].start == barStart(in, b) + barLen(in) / 2) kind = 0;
            else if (static_cast<int>(e.size()) >= N - 1 && e.front().start == barStart(in, b)) kind = 1;
            else return false;
            if (kind == prev) return false;
            prev = kind;
        }
        return true;
    };
    return m;
}

std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext(), 60, 91, 8)},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}), 60, 88, 8)},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}), 60, 88, 8)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}), 55, 84, 8)}};
}
std::string err(const std::string& id, const StrategyInput& in, std::map<std::string, double> params = {}) {
    StrategyInput x = in;
    x.params = std::move(params);
    auto r = GeneratorRegistry::builtin().run(id, x, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestRhythmGrammar : public QObject {
    Q_OBJECT
private slots:
    void registryContracts();
    void rationalFixturesForFixedVariants();
    void figureMatchesRenderedNotes();
    void grammarPropertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void hemiolaVariantTwoIsHemiolaFirst();
    void baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }
};

void TestRhythmGrammar::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("rhythm"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().provenance.find("original") != std::string::npos);
        QCOMPARE(info.value().params.size(), std::size_t(1));
        QCOMPARE(info.value().params[0].name, std::string("variant"));
        QCOMPARE(info.value().params[0].min, 0.0);
        QCOMPARE(info.value().params[0].max, 2.0);
        QCOMPARE(info.value().params[0].def, 0.0);
    }
}

void TestRhythmGrammar::rationalFixturesForFixedVariants() {
    for (const auto& fc : fixtures()) {
        auto in = inputFor(fc.metre);
        for (std::uint64_t seed : {1u, 9u}) {  // fixed variants do not depend on the seed for onsets and accents
            auto notes = runVariant(fc.id, in, fc.variant, seed);
            auto bad = compareFixture(in, readNotes(in, notes), fc.want);
            QVERIFY2(bad.empty(), (fc.id + " v" + std::to_string(fc.variant) + " " + fc.metre + ": " + bad).c_str());
        }
    }
}

void TestRhythmGrammar::figureMatchesRenderedNotes() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (int variant = 0; variant <= 2; ++variant) {
                StrategyInput in = ni.in;
                in.params = {{"variant", double(variant)}};
                RandomStream rng = RandomStream(3).substream(id);
                auto fig = rg::rhythmFigure(id, in, rng);
                QVERIFY2(fig.ok(), id.c_str());
                auto got = readNotes(in, runVariant(id, ni.in, variant, 3));
                QCOMPARE(got.size(), fig.value().events.size());
                QCOMPARE(fig.value().pulse, pulseLen(in));
                for (std::size_t i = 0; i < got.size(); ++i) {
                    const auto& e = fig.value().events[i];
                    QVERIFY(e.duration > 0);
                    QCOMPARE(got[i].start, e.start);
                    QCOMPARE(got[i].dur, e.duration);
                    QCOMPARE(got[i].layer, e.layer);
                    QCOMPARE(got[i].accent, e.accent);
                }
                for (const auto& n : runVariant(id, ni.in, variant, 3))  // FR-001: exact accent velocities
                    QVERIFY2(n.velocity == 68 || n.velocity == 92 || n.velocity == 112, id.c_str());
                for (const auto& x : got) {  // shared: diatonic, register, layer windows
                    QVERIFY(inScale(in, x.pitch));
                    int mid = midOf(in);
                    QVERIFY2(x.layer == 0 ? (x.pitch >= mid - 12 && x.pitch < mid) : (x.pitch >= mid && x.pitch <= mid + 11), id.c_str());
                }
                for (int l : {0, 1}) {  // no overlap within a layer
                    auto lv = layerOf(got, l);
                    for (std::size_t i = 1; i < lv.size(); ++i) QVERIFY2(lv[i].start >= lv[i - 1].start + lv[i - 1].dur, id.c_str());
                }
            }
}

void TestRhythmGrammar::grammarPropertiesHoldAcrossSeedsAndContexts() {
    auto props = properties();
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto notes = run(id, ni.in, seed);
                QVERIFY2(!notes.empty(), id.c_str());
                QVERIFY2(props.at(id)(ni.in, readNotes(ni.in, notes)), (id + " property fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                QCOMPARE(run(id, ni.in, seed), notes);
                fps.insert(catalogFingerprint(notes));
            }
            QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
}

void TestRhythmGrammar::propertyMatrixSeparatesStrategies() {
    auto props = properties();
    std::vector<std::string> others = kIds;
    others.insert(others.end(), kExisting.begin(), kExisting.end());
    std::map<std::pair<std::string, std::string>, std::vector<Ev>> cache;
    for (const auto& id : kIds)
        for (const auto& o : others) {
            if (o == id) continue;
            int holds = 0, total = 0;
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) {
                    auto key = std::make_pair(o, ni.name + std::to_string(seed));
                    if (!cache.count(key)) cache[key] = readNotes(ni.in, run(o, ni.in, seed));
                    holds += props.at(id)(ni.in, cache[key]) ? 1 : 0;
                }
            QVERIFY2(holds < total, (id + " property also holds for " + o).c_str());
        }
}

void TestRhythmGrammar::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, in44(1)), std::string("rhythm.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 80, 4)), std::string("rhythm.infeasible"));
        QCOMPARE(err(id, in44(2)), std::string("ok"));
        QVERIFY(err(id, in44(), {{"variant", 3.0}}) != "ok");
    }
    RandomStream rng(1);
    auto u = rg::rhythmFigure("rg_unknown", in44(), rng);
    QVERIFY(!u.ok() && u.error().code == "rhythm.unknown_strategy");
}

void TestRhythmGrammar::contextChordsAreOnlyRead() {
    auto in = in44();
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(rg::rhythmFigure(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

// Music P14: rg_hemiola's variant 2 is a real variant (hemiola first), not a no-op. The seeded default plays exactly the
// figure of 1 or of 2, so 2 equals the default only on seeds that pick hemiola first; on the others it differs.
void TestRhythmGrammar::hemiolaVariantTwoIsHemiolaFirst() {
    int asOne = 0, asTwo = 0;
    for (std::uint64_t seed = 1; seed <= 40; ++seed) {
        const auto v0 = runVariant("rg_hemiola", in44(), 0, seed), v1 = runVariant("rg_hemiola", in44(), 1, seed),
                   v2 = runVariant("rg_hemiola", in44(), 2, seed);
        QVERIFY2(v1 != v2, ("variant 1 and 2 differ, seed " + std::to_string(seed)).c_str());
        QVERIFY2(v0 == v1 || v0 == v2, ("the default plays the figure of 1 or 2, seed " + std::to_string(seed)).c_str());
        asOne += v0 == v1;
        asTwo += v0 == v2;
    }
    QVERIFY2(asOne > 0 && asTwo > 0, "the seed picks both orders, so 2 differs from the default on some seeds");
    StrategyInput in = in44();
    in.params["variant"] = 2.0;
    RandomStream r2(1), r1(1);
    auto two = rg::rhythmFigure("rg_hemiola", in, r2);
    in.params["variant"] = 1.0;
    auto one = rg::rhythmFigure("rg_hemiola", in, r1);
    QVERIFY(two.ok() && one.ok() && !two.value().events.empty() && !one.value().events.empty());
    // hemiola first: three equal notes across the first two bars, so the first note is longer than variant 1's beat
    QVERIFY(two.value().events.front().duration > one.value().events.front().duration);
    auto info = GeneratorRegistry::builtin().info("rg_hemiola");
    QVERIFY(info.ok() && info.value().params[0].max == 2.0 && info.value().params[0].description.find("2 = hemiola first") != std::string::npos);
}

MG_QTEST_GUILESS_MAIN(test_rhythm_grammar, TestRhythmGrammar)
#include "test_rhythm_grammar.moc"
