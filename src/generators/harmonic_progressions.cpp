// MG-227 harmonic progressions (see harmonic_progressions.h). Original implementation.
#include "midigenesis/generators/harmonic_progressions.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/generators/voice_leading.h"
#include "strategy_support.h"

namespace mg::gen::prog {

namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;
using RM = Result<std::vector<HarmonySpan>>;

int pcOf(int p) { return ((p % 12) + 12) % 12; }
bool contains(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }

// Seven pitch classes of the key's scale, or empty when the scale is not heptatonic.
std::vector<int> homeScale(const StrategyInput& in) {
    std::vector<int> v;
    for (int iv : in.ctx.scale().intervals) v.push_back(pcOf(in.ctx.key.tonic + iv));
    return v.size() == 7 ? v : std::vector<int>{};
}
// Parallel mode: major borrows from natural minor; modes with a minor third borrow from major.
std::vector<int> parallelScale(const StrategyInput& in, const std::vector<int>& home) {
    static const int major[] = {0, 2, 4, 5, 7, 9, 11}, minor[] = {0, 2, 3, 5, 7, 8, 10};
    bool minorThird = pcOf(home[2] - in.ctx.key.tonic) == 3;
    std::vector<int> v;
    for (int i = 0; i < 7; ++i) v.push_back(pcOf(in.ctx.key.tonic + (minorThird ? major[i] : minor[i])));
    return v;
}

const char* const kNumerals[7] = {"I", "II", "III", "IV", "V", "VI", "VII"};

// Roman label from the chord's intervals: case from the third, o / + for diminished / augmented, seventh suffix.
std::string label(int degree, const std::vector<int>& pcs, const std::string& prefix = "") {
    int root = pcs[0], third = pcOf(pcs[1] - root), fifth = pcOf(pcs[2] - root);
    std::string n = kNumerals[degree];
    if (third == 3) for (auto& ch : n) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    std::string s = prefix + n;
    if (pcs.size() >= 4) {
        int sev = pcOf(pcs[3] - root);
        if (fifth == 6 && sev == 10) return s + "\xC3\xB8" "7";
        if (fifth == 6) return s + "o7";
        if (third == 4 && sev == 11) return s + "maj7";
        return s + "7";
    }
    if (fifth == 6) return s + "o";
    if (fifth == 8) return s + "+";
    return s;
}

// Diatonic chord on a degree of a seven-note scale (stacked thirds; size 3 or 4).
std::vector<int> stack(const std::vector<int>& sc, int degree, int size) {
    std::vector<int> v;
    for (int k = 0; k < size; ++k) v.push_back(sc[static_cast<std::size_t>((degree + 2 * k) % 7)]);
    return v;
}

HarmonySpan span(Tick s, Tick e, std::string roman, std::vector<int> pcs) {
    HarmonySpan h;
    h.start = s; h.end = e; h.roman = std::move(roman); h.root = pcs[0]; h.bass = pcs[0]; h.pcs = std::move(pcs);
    return h;
}

Tick barStart(const StrategyInput& in, int k) { return in.ctx.barTick(in.startBar + k); }

struct CtxChord { Tick start; Tick end; std::string roman; int root; std::vector<int> pcs; };
std::vector<CtxChord> contextChords(const StrategyInput& in) {
    Tick t0 = spanStart(in), t1 = spanEnd(in);
    std::vector<CtxChord> v;
    for (const auto& c : in.ctx.chords) {  // read only; locked chords are never edited
        Tick s = std::max(t0, c.start), e = std::min(t1, c.start + c.duration);
        if (e <= s || c.pitchClasses.empty()) continue;
        std::vector<int> pcs;
        pcs.push_back(pcOf(c.root));
        for (int p : c.pitchClasses) if (!contains(pcs, pcOf(p))) pcs.push_back(pcOf(p));
        v.push_back({s, e, c.roman.empty() ? c.symbol : c.roman, pcOf(c.root), pcs});
    }
    return v;
}

// ---- generators (key only) ----
RM rootMotion(const StrategyInput& in, RandomStream& rng, int step) {
    auto sc = homeScale(in);
    if (sc.empty()) return RM::fail("harmony.infeasible", "root-motion patterns need a seven-note scale");
    int n = in.bars;
    double p7 = in.param("sevenths");
    std::vector<HarmonySpan> m;
    for (int k = 0; k < n; ++k) {
        int degree = (((step * (n - 1 - k)) % 7) + 7) % 7;  // backwards from the tonic in the last bar
        bool seventh = k + 1 < n && rng.chance(p7);
        auto pcs = stack(sc, degree, seventh ? 4 : 3);
        m.push_back(span(barStart(in, k), barStart(in, k + 1), label(degree, pcs), pcs));
    }
    return m;
}

RM secondaryChain(const StrategyInput& in, RandomStream&) {
    auto sc = homeScale(in);
    if (sc.empty()) return RM::fail("harmony.infeasible", "the chain resolves to a seven-note scale's tonic");
    int L = static_cast<int>(in.param("length")), n = in.bars;
    if (n < L + 1) return RM::fail("harmony.infeasible", "the span is shorter than the dominant chain plus its tonic");
    auto tonic = stack(sc, 0, 3);
    std::vector<HarmonySpan> m;
    for (int k = 0; k < n; ++k) {
        int j = k - (n - 1 - L);  // 0..L-1 inside the chain
        if (j < 0 || k == n - 1) { m.push_back(span(barStart(in, k), barStart(in, k + 1), label(0, tonic), tonic)); continue; }
        int depth = L - j;  // fifths above the tonic
        int r = pcOf(sc[0] + 7 * depth);
        std::string lab = depth == 1 ? "V7" : depth == 2 ? "V7/V" : "V7 (applied, " + std::to_string(depth) + " fifths above I)";
        m.push_back(span(barStart(in, k), barStart(in, k + 1), lab, {r, pcOf(r + 4), pcOf(r + 7), pcOf(r + 10)}));
    }
    return m;
}

RM deceptive(const StrategyInput& in, RandomStream& rng) {
    auto sc = homeScale(in);
    if (sc.empty()) return RM::fail("harmony.infeasible", "cadence phrases need a seven-note scale");
    int n = in.bars;
    if (n < 4) return RM::fail("harmony.infeasible", "a cadence phrase needs four bars");
    int phrases = n / 4, rem = n % 4;
    auto tonic = stack(sc, 0, 3);
    std::vector<HarmonySpan> m;
    auto add = [&](int k, std::string lab, std::vector<int> pcs) { m.push_back(span(barStart(in, k), barStart(in, k + 1), std::move(lab), std::move(pcs))); };
    for (int k = 0; k < rem; ++k) add(k, label(0, tonic), tonic);
    for (int p = 0; p < phrases; ++p) {
        int b = rem + 4 * p;
        bool last = p + 1 == phrases;
        add(b, label(0, tonic), tonic);
        int pd = rng.chance(0.5) ? 1 : 3;  // ii or IV
        auto pdc = stack(sc, pd, 3);
        add(b + 1, label(pd, pdc), pdc);
        int d = sc[4];
        std::vector<int> dom = {d, pcOf(d + 4), pcOf(d + 7)};  // major dominant (raised leading tone in minor)
        if (rng.chance(0.5)) dom.push_back(pcOf(d + 10));
        add(b + 2, dom.size() == 4 ? "V7" : "V", dom);
        if (last) add(b + 3, label(0, tonic), tonic);
        else { auto sub = stack(sc, 5, 3); add(b + 3, label(5, sub), sub); }
    }
    return m;
}

// ---- reharmonizations (context chords) ----
RM pedalPoint(const StrategyInput& in, RandomStream&) {
    auto cc = contextChords(in);
    if (cc.empty()) return RM::fail("harmony.no_harmony", "pedal-point reharmonization needs context chords");
    int pedal = pcOf(in.ctx.key.tonic + (in.param("pedal") >= 0.5 ? 7 : 0));
    std::vector<HarmonySpan> m;
    bool clash = false;
    for (const auto& c : cc) {
        HarmonySpan h = span(c.start, c.end, c.roman + " (pedal)", c.pcs);
        h.bass = pedal;
        clash = clash || !contains(c.pcs, pedal);
        m.push_back(h);
    }
    if (!clash) return RM::fail("harmony.infeasible", "every context chord contains the pedal; nothing moves against it");
    return m;
}

RM modalInterchange(const StrategyInput& in, RandomStream& rng) {
    auto cc = contextChords(in);
    if (cc.empty()) return RM::fail("harmony.no_harmony", "modal interchange needs context chords");
    auto home = homeScale(in);
    if (home.empty()) return RM::fail("harmony.infeasible", "modal interchange needs a seven-note scale");
    auto par = parallelScale(in, home);
    std::vector<HarmonySpan> m;
    std::vector<std::size_t> eligible;
    std::vector<std::vector<int>> borrowedPcs(cc.size());
    std::vector<int> degreeOf(cc.size(), -1);
    for (std::size_t k = 0; k < cc.size(); ++k) {
        m.push_back(span(cc[k].start, cc[k].end, cc[k].roman, cc[k].pcs));
        auto it = std::find(home.begin(), home.end(), cc[k].root);
        int size = static_cast<int>(cc[k].pcs.size());
        if (it == home.end() || size < 3 || size > 4) continue;  // chromatic roots and other chord sizes are not eligible
        int deg = static_cast<int>(it - home.begin());
        auto b = stack(par, deg, size);
        bool outside = false;
        for (int p : b) outside = outside || !contains(home, p);
        if (!outside) continue;
        degreeOf[k] = deg;
        borrowedPcs[k] = b;
        eligible.push_back(k);
    }
    if (eligible.empty()) return RM::fail("harmony.infeasible", "no context chord has a different parallel-mode chord on its degree");
    double rate = in.param("rate");
    std::vector<std::size_t> chosen;
    for (std::size_t k : eligible) if (rng.chance(rate)) chosen.push_back(k);
    if (chosen.empty()) chosen.push_back(eligible[static_cast<std::size_t>(rng.below(eligible.size()))]);
    for (std::size_t k : chosen) {
        int deg = degreeOf[k];
        std::string prefix = par[static_cast<std::size_t>(deg)] == home[static_cast<std::size_t>(deg)] ? "" : (pcOf(par[static_cast<std::size_t>(deg)] - home[static_cast<std::size_t>(deg)]) == 11 ? "b" : "#");
        m[k] = span(cc[k].start, cc[k].end, label(deg, borrowedPcs[k], prefix), borrowedPcs[k]);
        m[k].borrowed = true;
    }
    return m;
}

RM chromaticApproach(const StrategyInput& in, RandomStream& rng) {
    auto cc = contextChords(in);
    if (cc.empty()) return RM::fail("harmony.no_harmony", "chromatic approach needs context chords");
    std::vector<HarmonySpan> m;
    for (std::size_t k = 0; k < cc.size(); ++k) {
        if (k + 1 == cc.size()) { m.push_back(span(cc[k].start, cc[k].end, cc[k].roman, cc[k].pcs)); break; }
        Tick mid = cc[k].start + (cc[k].end - cc[k].start) / 2;
        if (mid <= cc[k].start) return RM::fail("harmony.infeasible", "a chord span is too short to hold an approach chord");
        m.push_back(span(cc[k].start, mid, cc[k].roman, cc[k].pcs));
        int dir = rng.chance(0.5) ? 1 : -1;
        std::vector<int> pcs;
        for (int p : cc[k + 1].pcs) pcs.push_back(pcOf(p + dir));
        m.push_back(span(mid, cc[k].end, std::string(dir > 0 ? "approach+1 to " : "approach-1 to ") + cc[k + 1].roman, pcs));
    }
    return m;
}

using Builder = std::function<RM(const StrategyInput&, RandomStream&)>;
const std::map<std::string, Builder>& builders() {
    static const std::map<std::string, Builder> b = {
        {"hp_circle_of_fifths", [](const StrategyInput& in, RandomStream& r) { return rootMotion(in, r, 4); }},
        {"hp_descending_thirds", [](const StrategyInput& in, RandomStream& r) { return rootMotion(in, r, 2); }},
        {"hp_ascending_fifths", [](const StrategyInput& in, RandomStream& r) { return rootMotion(in, r, -4); }},
        {"hp_pedal_point", pedalPoint},
        {"hp_modal_interchange", modalInterchange},
        {"hp_secondary_dominant_chain", secondaryChain},
        {"hp_deceptive_cadence", deceptive},
        {"hp_chromatic_approach", chromaticApproach},
    };
    return b;
}

// ---- rendering ----
double meanOf(const voicelead::Voicing& v) { double s = 0; for (int p : v) s += p; return s / double(v.size()); }

Result<std::vector<voicelead::Voicing>> voiceMap(const std::vector<HarmonySpan>& m, int voices, int lo, int hi, bool rootInBass, RandomStream& rng, const voicelead::Objective& obj) {
    using R = Result<std::vector<voicelead::Voicing>>;
    std::vector<std::vector<voicelead::Voicing>> cands;
    for (const auto& s : m) {
        auto c = voicelead::enumerateVoicings(s.pcs, s.root, voices, lo, hi, rootInBass);
        if (!c || c.value().empty()) return R::fail("harmony.infeasible", "the register cannot voice " + s.roman);
        cands.push_back(std::move(c.value()));
    }
    double centre = (lo + hi) / 2.0;
    std::vector<std::pair<double, voicelead::Voicing>> ranked;
    for (const auto& v : cands[0]) ranked.emplace_back(std::abs(meanOf(v) - centre), v);
    std::sort(ranked.begin(), ranked.end());
    std::size_t pool = std::min<std::size_t>(static_cast<std::size_t>(voicelead::kFirstPool), ranked.size());
    auto first = ranked[static_cast<std::size_t>(rng.below(pool))].second;
    auto r = voicelead::optimise(cands, obj, first);
    if (!r) return R::fail("harmony.infeasible", r.error().message);
    return r;
}

}  // namespace

Result<std::vector<Note>> renderHarmonicMap(const StrategyInput& in, RandomStream& rng, const std::vector<HarmonySpan>& m, bool pedal, const voicelead::Objective& extra) {
    using RV = Result<std::vector<Note>>;
    using V = std::vector<Note>;
    if (m.empty()) return RV::fail("harmony.infeasible", "an empty harmonic map cannot be rendered");
    int lo = in.low, hi = in.high;
    if (hi - lo < 12) return RV::fail("harmony.infeasible", "the register is narrower than an octave");
    if (hi - lo > voicelead::kMaxRegister) { lo += (hi - lo - voicelead::kMaxRegister) / 2; hi = lo + voicelead::kMaxRegister; }
    V out;
    if (pedal) {
        int pp = lo + pcOf(m.front().bass - lo);
        auto vs = voiceMap(m, 3, pp + 1, hi, false, rng, extra);
        if (!vs) return vs.error();
        out.push_back({0, m.front().start, m.back().end - m.front().start, pp, 80});
        for (std::size_t k = 0; k < m.size(); ++k)
            for (int p : vs.value()[k]) out.push_back({0, m[k].start, m[k].end - m[k].start, p, 80});
    } else {
        std::size_t voices = 4;
        for (const auto& s : m) voices = std::max(voices, s.pcs.size());
        if (voices > 5) return RV::fail("harmony.infeasible", "chords with more than five pitch classes are not voiced");
        auto vs = voiceMap(m, static_cast<int>(voices), lo, hi, true, rng, extra);
        if (!vs) return vs.error();
        for (std::size_t k = 0; k < m.size(); ++k)
            for (int p : vs.value()[k]) out.push_back({0, m[k].start, m[k].end - m[k].start, p, 80});
    }
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return out;
}

RM harmonicMap(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    auto it = builders().find(id);
    if (it == builders().end()) return RM::fail("harmony.unknown_strategy", "no harmonic progression strategy '" + id + "'");
    return it->second(in, rng);
}

void registerHarmonicProgressionStrategies(GeneratorRegistry& r) {
    const std::vector<TrackRole> roles = {TrackRole::Piano, TrackRole::Chords, TrackRole::Pad, TrackRole::Strings};
    const ParamSpec sevenths{"sevenths", 0.0, 1.0, 0.35, "probability of a diatonic seventh on each non-final chord"};
    struct Def { const char* id; const char* name; const char* desc; const char* prov; std::vector<ParamSpec> params; };
    const Def defs[] = {
        {"hp_circle_of_fifths", "Progression: circle of fifths",
         "Diatonic chords, one per bar, whose roots each fall a diatonic fifth, ending on the tonic; voiced smoothly in root position.",
         "Falling-fifth root motion (common-practice pedagogy; Meeus 2000 root-motion classes); original implementation", {sevenths}},
        {"hp_descending_thirds", "Progression: descending thirds",
         "Diatonic chords, one per bar, whose roots each fall a diatonic third, ending on the tonic; voiced smoothly in root position.",
         "Falling-third root motion (common-practice pedagogy; Meeus 2000); original implementation", {sevenths}},
        {"hp_ascending_fifths", "Progression: ascending fifths",
         "Diatonic chords, one per bar, whose roots each rise a diatonic fifth, ending on the tonic; voiced smoothly in root position.",
         "Rising-fifth (retrogressive) root motion (common-practice pedagogy; Meeus 2000); original implementation", {sevenths}},
        {"hp_pedal_point", "Reharmonization: pedal point",
         "One sustained tonic or dominant bass note under the context chords, voiced above it, with at least one chord moving against the pedal.",
         "Pedal point (common-practice pedagogy); original implementation", {{"pedal", 0.0, 1.0, 0.0, "below 0.5: tonic pedal; from 0.5: dominant pedal"}}},
        {"hp_modal_interchange", "Reharmonization: modal interchange",
         "Context progression with chords borrowed from the parallel mode on the same scale degree (at least one), the rest unchanged.",
         "Modal mixture (Aldwell & Schachter; Kostka & Payne); original implementation", {{"rate", 0.2, 1.0, 0.4, "probability of borrowing each eligible chord"}}},
        {"hp_secondary_dominant_chain", "Progression: secondary-dominant chain",
         "Tonic, then a chain of dominant-seventh chords each resolving down a perfect fifth into the tonic in the last bar.",
         "Applied (secondary) dominants (common-practice pedagogy); original implementation", {{"length", 2, 5, 3, "dominant sevenths in the chain", true}}},
        {"hp_deceptive_cadence", "Progression: deceptive cadence",
         "Four-bar phrases (tonic, ii or IV, V or V7, cadence): every phrase but the last ends deceptively on vi, the last authentically on I.",
         "Deceptive and authentic cadences (common-practice pedagogy); original implementation", {}},
        {"hp_chromatic_approach", "Reharmonization: chromatic approach",
         "Context chords with the second half of each span filled by the next chord transposed a semitone up or down (chromatic approach chord).",
         "Chromatic approach chords (arranging practice); original implementation", {}},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        bool pedal = id == "hp_pedal_point";
        addStrategy(r, makeInfo(d.id, d.name, "progression", roles, d.desc, d.prov, d.params),
                    [id, pedal](const StrategyInput& in, RandomStream& rng) -> RV {
                        auto m = harmonicMap(id, in, rng);
                        if (!m) return m.error();
                        return renderHarmonicMap(in, rng, m.value(), pedal);
                    });
    }
}

}  // namespace mg::gen::prog
