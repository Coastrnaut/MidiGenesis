// MG-228 tonal motion (see tonal_motion.h). Original implementation.
#include "midigenesis/generators/tonal_motion.h"

#include <algorithm>
#include <cctype>
#include <functional>
#include <map>

#include "midigenesis/generators/voice_leading.h"
#include "strategy_support.h"

namespace mg::gen::tonal {

namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;
using RP = Result<TonalPlan>;
using prog::HarmonySpan;

int pcOf(int p) { return ((p % 12) + 12) % 12; }
bool contains(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }

struct Key { int tonic; bool minor; };
std::vector<int> scaleOf(Key k) {
    static const int major[] = {0, 2, 4, 5, 7, 9, 11}, minor[] = {0, 2, 3, 5, 7, 8, 10};
    std::vector<int> v;
    for (int i = 0; i < 7; ++i) v.push_back(pcOf(k.tonic + (k.minor ? minor[i] : major[i])));
    return v;
}
std::vector<int> triad(Key k, int degree) {
    auto s = scaleOf(k);
    return {s[static_cast<std::size_t>(degree % 7)], s[static_cast<std::size_t>((degree + 2) % 7)], s[static_cast<std::size_t>((degree + 4) % 7)]};
}
int quality(const std::vector<int>& t) {  // 4 major, 3 minor, 0 other (diminished / augmented)
    int third = pcOf(t[1] - t[0]), fifth = pcOf(t[2] - t[0]);
    return fifth != 7 ? 0 : third;
}
bool sameSet(std::vector<int> a, std::vector<int> b) { std::sort(a.begin(), a.end()); std::sort(b.begin(), b.end()); return a == b; }
std::vector<int> dominantSeventh(int root) { return {pcOf(root), pcOf(root + 4), pcOf(root + 7), pcOf(root + 10)}; }

const char* const kNumerals[7] = {"I", "II", "III", "IV", "V", "VI", "VII"};
std::string label(int degree, const std::vector<int>& pcs) {
    std::string n = kNumerals[degree % 7];
    int q = quality(pcs);
    if (q != 4) for (auto& ch : n) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (q == 0 && pcOf(pcs[2] - pcs[0]) == 6) n += "o";
    return n;
}
std::string keyName(Key k) {  // MG-5430: by name, as MG-5358 spells it ("Bb major")
    const std::string scale = k.minor ? "minor" : "major";
    return theory::spellPitchClass(k.tonic, theory::keyPrefersFlats(k.tonic, scale)) + " " + scale;
}
// The shared chord's place in the key that is left: " (pivot: vi in C major)".
std::string pivotSuffix(Key home, int degree) { return " (pivot: " + label(degree, triad(home, degree)) + " in " + keyName(home) + ")"; }

// Builds a plan bar by bar.
struct Builder {
    const StrategyInput& in;
    TonalPlan plan;
    Tick bar(int k) const { return in.ctx.barTick(in.startBar + k); }
    void chord(int k, std::string lab, std::vector<int> pcs) {
        HarmonySpan h;
        h.start = bar(k); h.end = bar(k + 1); h.roman = std::move(lab); h.root = pcs[0]; h.bass = pcs[0]; h.pcs = std::move(pcs);
        plan.chords.push_back(h);
    }
    void diatonic(int k, Key key, int degree, const std::string& suffix = "") { auto t = triad(key, degree); chord(k, label(degree, t) + suffix, t); }
    void dominant7(int k, Key key, const std::string& suffix = "") { chord(k, "V7" + suffix, dominantSeventh(key.tonic + 7)); }
    void segment(int from, int to, Key key, const char* kind = "key") { plan.segments.push_back({bar(from), bar(to), key.tonic, key.minor, kind}); }
    // Home opening of h bars: I, IV/vi filler, V7, I.
    void opening(int h, Key key) {
        diatonic(0, key, 0);
        for (int k = 1; k + 2 < h; ++k) diatonic(k, key, (k % 2) ? 3 : 5);
        dominant7(h - 2, key);
        diatonic(h - 1, key, 0);
    }
    TonalPlan finish() {
        for (std::size_t s = 0; s < plan.segments.size(); ++s)
            if (plan.segments[s].kind == "key") plan.cadences.push_back({plan.segments[s].end == bar(in.bars) ? bar(in.bars - 1) : prevBar(plan.segments[s].end), s});
        return plan;
    }
    Tick prevBar(Tick end) const { for (int k = in.bars - 1; k >= 0; --k) if (bar(k) < end) return bar(k); return bar(0); }
};

Result<Key> homeKey(const StrategyInput& in) {
    const auto& s = in.ctx.key.scale;
    if (s == "major" || s == "ionian") return Key{pcOf(in.ctx.key.tonic), false};
    if (s == "minor" || s == "aeolian" || s == "natural_minor") return Key{pcOf(in.ctx.key.tonic), true};
    return Result<Key>::fail("tonal.unsupported_key", "tonal plans need a major or natural-minor key, not '" + s + "'");
}

// Pivot triads shared by two keys: non-tonic in both, identical pitch classes in both natural scales.
std::vector<std::pair<int, int>> pivots(Key a, Key b) {
    std::vector<std::pair<int, int>> v;
    for (int da = 1; da < 7; ++da)
        for (int db = 1; db < 7; ++db)
            if (sameSet(triad(a, da), triad(b, db))) v.push_back({da, db});
    return v;
}

RP needBars(const StrategyInput& in, int n) {
    return RP::fail("tonal.infeasible", "the plan needs at least " + std::to_string(n) + " bars; the span has " + std::to_string(in.bars));
}

RP pivotModulation(const StrategyInput& in, RandomStream& rng, Key home) {
    if (in.bars < 8) return needBars(in, 8);
    std::vector<Key> targets;
    for (int d = 1; d < 7; ++d) {
        auto t = triad(home, d);
        int q = quality(t);
        if (q == 0) continue;
        Key k{t[0], q == 3};
        if (!pivots(home, k).empty()) targets.push_back(k);
    }
    if (targets.empty()) return RP::fail("tonal.infeasible", "no closely related key offers a pivot chord");
    Key tgt = targets[static_cast<std::size_t>(rng.below(targets.size()))];
    auto pv = pivots(home, tgt);
    auto p = pv[static_cast<std::size_t>(rng.below(pv.size()))];
    int n = in.bars, h = n - 4;
    Builder b{in, {}};
    b.opening(h, home);
    b.diatonic(h, tgt, p.second, pivotSuffix(home, p.first));
    b.diatonic(h + 1, tgt, rng.chance(0.5) ? 1 : 3);
    b.dominant7(h + 2, tgt);
    b.diatonic(h + 3, tgt, 0);
    b.segment(0, h, home);
    b.segment(h, n, tgt);
    return b.finish();
}

RP tonicMove(const StrategyInput& in, RandomStream& rng, Key home, const std::vector<int>& offsets, bool shareTone) {
    if (in.bars < 8) return needBars(in, 8);
    auto homeTonic = triad(home, 0);
    auto homeScale = scaleOf(home);
    std::vector<Key> targets;
    for (int off : offsets) {
        Key k{pcOf(home.tonic + off), home.minor};
        auto t = triad(k, 0);
        bool shares = false, outside = false;
        for (int p : t) { shares = shares || contains(homeTonic, p); outside = outside || !contains(homeScale, p); }
        if (shares == shareTone && outside) targets.push_back(k);
    }
    if (targets.empty()) return RP::fail("tonal.infeasible", "no target key satisfies the modulation rule");
    Key tgt = targets[static_cast<std::size_t>(rng.below(targets.size()))];
    int n = in.bars, h = n - 4;
    Builder b{in, {}};
    b.opening(h, home);
    b.diatonic(h, tgt, 0, shareTone ? " (common tone)" : " (direct)");
    b.diatonic(h + 1, tgt, rng.chance(0.5) ? 1 : 3);
    b.dominant7(h + 2, tgt);
    b.diatonic(h + 3, tgt, 0);
    b.segment(0, h, home);
    b.segment(h, n, tgt);
    return b.finish();
}

RP sequential(const StrategyInput& in, RandomStream& rng, Key home) {
    if (in.bars < 8) return needBars(in, 8);
    int step = static_cast<int>(in.param("step"));
    int d = rng.chance(0.5) ? step : -step;
    int n = in.bars, h = n - 4;
    Key k1{pcOf(home.tonic + d), home.minor}, k2{pcOf(home.tonic + 2 * d), home.minor};
    Builder b{in, {}};
    b.opening(h, home);
    b.dominant7(h, k1, " (sequence unit 1)");
    b.diatonic(h + 1, k1, 0);
    b.dominant7(h + 2, k2, " (sequence unit 2)");
    b.diatonic(h + 3, k2, 0);
    b.segment(0, h, home);
    b.segment(h, h + 2, k1);
    b.segment(h + 2, n, k2);
    return b.finish();
}

RP tonicization(const StrategyInput& in, RandomStream& rng, Key home) {
    if (in.bars < 6) return needBars(in, 6);
    std::vector<int> degrees;
    for (int d = 1; d < 7; ++d) if (quality(triad(home, d)) != 0) degrees.push_back(d);
    int x = degrees[static_cast<std::size_t>(rng.below(degrees.size()))];
    auto target = triad(home, x);
    int n = in.bars;
    Builder b{in, {}};
    b.diatonic(0, home, 0);
    b.chord(1, "V7/" + label(x, target), dominantSeventh(target[0] + 7));
    b.diatonic(2, home, x);
    for (int k = 3; k + 2 < n; ++k) b.diatonic(k, home, (k % 2) ? 3 : 5);
    b.dominant7(n - 2, home);
    b.diatonic(n - 1, home, 0);
    b.segment(0, n, home);
    b.segment(1, 3, Key{target[0], quality(target) == 3}, "tonicization");
    return b.finish();
}

RP returnToTonic(const StrategyInput& in, RandomStream& rng, Key home) {
    if (in.bars < 8) return needBars(in, 8);
    Key away = home.minor ? Key{pcOf(home.tonic + 3), false} : Key{pcOf(home.tonic + 7), false};
    auto pv = pivots(home, away);
    if (pv.empty()) return RP::fail("tonal.infeasible", "no pivot chord between the home and away keys");
    auto p = pv[static_cast<std::size_t>(rng.below(pv.size()))];
    int n = in.bars, h = n - 5;
    Builder b{in, {}};
    b.opening(h, home);
    b.diatonic(h, away, p.second, pivotSuffix(home, p.first));
    b.dominant7(h + 1, away);
    b.diatonic(h + 2, away, 0);
    b.dominant7(h + 3, home, " (return)");
    b.diatonic(h + 4, home, 0);
    b.segment(0, h, home);
    b.segment(h, h + 3, away);
    b.segment(h + 3, n, home);
    return b.finish();
}

using Fn = std::function<RP(const StrategyInput&, RandomStream&, Key)>;
const std::map<std::string, Fn>& planners() {
    static const std::map<std::string, Fn> m = {
        {"tm_pivot_modulation", pivotModulation},
        {"tm_common_tone_modulation", [](const StrategyInput& in, RandomStream& r, Key k) { return tonicMove(in, r, k, {3, 4, -3, -4}, true); }},
        {"tm_direct_modulation", [](const StrategyInput& in, RandomStream& r, Key k) { return tonicMove(in, r, k, {1, 2, -2}, false); }},
        {"tm_sequential_modulation", sequential},
        {"tm_tonicization", tonicization},
        {"tm_return_to_tonic", returnToTonic},
    };
    return m;
}
}  // namespace

RP tonalPlan(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = planners().find(id);
    if (it == planners().end()) return RP::fail("tonal.unknown_strategy", "no tonal-motion strategy '" + id + "'");
    auto home = homeKey(in);
    if (!home) return home.error();
    return it->second(in, rng, home.value());
}

void registerTonalMotionStrategies(GeneratorRegistry& r) {
    const std::vector<TrackRole> roles = {TrackRole::Piano, TrackRole::Chords, TrackRole::Pad, TrackRole::Strings};
    struct Def { const char* id; const char* name; const char* desc; const char* prov; std::vector<ParamSpec> params; };
    const Def defs[] = {
        {"tm_pivot_modulation", "Tonal motion: pivot modulation",
         "Home opening with a cadence, then a chord shared by both keys leads to a closely related key that closes with V7-I; explicit key segments.",
         "Pivot (common-chord) modulation (Aldwell & Schachter; Kostka & Payne); original implementation", {}},
        {"tm_common_tone_modulation", "Tonal motion: common-tone modulation",
         "Home opening with a cadence, then a held common tone links the home tonic to a chromatic-mediant key that closes with V7-I.",
         "Common-tone modulation and chromatic mediants (Kostka & Payne; Kopp 2002); original implementation", {}},
        {"tm_direct_modulation", "Tonal motion: direct modulation",
         "Home opening with a cadence, then the new key (a step away) starts abruptly on its tonic with no shared tone and closes with V7-I.",
         "Direct (phrase) modulation (Kostka & Payne); original implementation", {}},
        {"tm_sequential_modulation", "Tonal motion: sequential modulation",
         "Home opening with a cadence, then a V7-I unit sequenced twice by a constant step, each unit its own key segment.",
         "Sequential modulation (Aldwell & Schachter; Caplin 1998); original implementation", {{"step", 1, 5, 2, "transposition step in semitones (direction seeded)", true}}},
        {"tm_tonicization", "Tonal motion: tonicization",
         "One home key throughout with a two-bar tonicization: an applied dominant seventh resolving to a diatonic chord, then a home cadence.",
         "Tonicization by applied dominants (Aldwell & Schachter); original implementation", {}},
        {"tm_return_to_tonic", "Tonal motion: return-to-tonic plan",
         "Home, away (dominant or relative major, entered by a pivot) and home again, each key segment closing with an authentic cadence.",
         "Home-away-home tonal plans (common-practice pedagogy; Caplin 1998); original implementation", {}},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        bool common = id == "tm_common_tone_modulation";
        addStrategy(r, makeInfo(d.id, d.name, "tonal", roles, d.desc, d.prov, d.params),
                    [id, common](const StrategyInput& in, RandomStream& rng) -> RV {
                        auto plan = tonalPlan(id, in, rng);
                        if (!plan) return plan.error();
                        voicelead::Objective extra;
                        if (common) {
                            std::size_t boundary = static_cast<std::size_t>(in.bars - 4);
                            auto chords = plan.value().chords;
                            extra.edgeOk = [boundary, chords](std::size_t k, const voicelead::Voicing& a, const voicelead::Voicing& b) {
                                if (k != boundary) return true;
                                for (std::size_t i = 0; i < a.size(); ++i)
                                    if (a[i] == b[i] && contains(chords[k].pcs, pcOf(a[i]))) return true;  // the common tone is held
                                return false;
                            };
                        }
                        auto out = prog::renderHarmonicMap(in, rng, plan.value().chords, false, extra);
                        if (!out) return RV::fail("tonal.infeasible", out.error().message);
                        return out;
                    });
    }
}

}  // namespace mg::gen::tonal
