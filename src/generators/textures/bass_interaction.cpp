// MG-234 bass interaction (see bass_interaction.h). Original implementation.
#include "midigenesis/generators/bass_interaction.h"

#include <algorithm>
#include <cstdlib>
#include <map>

#include "../strategy_support.h"

namespace mg::gen::bassint {

namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using RV = Result<V>;

struct Grid {
    const StrategyInput& in;
    Tick t0 = 0, t1 = 0, beat = 0, h = 0, bar = 0;
    int nb = 0;
    Tick barStart(int b) const { return in.ctx.barTick(in.startBar + b); }
};

Result<Grid> makeGrid(const StrategyInput& in) {
    using R = Result<Grid>;
    if (in.bars < kMinBars) return R::fail("bass_interaction.infeasible", "bass interaction needs at least two bars");
    if (in.high - in.low < kMinSpan) return R::fail("bass_interaction.infeasible", "bass interaction needs a register of at least 15 semitones");
    Grid g{in};
    g.t0 = spanStart(in);
    g.t1 = spanEnd(in);
    g.beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
    g.h = g.beat / 2;
    g.bar = in.ctx.barTick(in.startBar + 1) - g.t0;
    g.nb = static_cast<int>(g.bar / g.beat);
    return g;
}

int sgn(int x) { return (x > 0) - (x < 0); }
int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
int rootPc(const StrategyInput& in, Tick t) {
    const ChordEvent* c = in.ctx.chordAt(t);
    return pc(c ? c->root : in.ctx.key.tonic);
}
// Nearest pitch with pitch class pcl in [lo, hi] (ties: lower).
int nearestPc(int target, int pcl, int lo, int hi) {
    int best = -1;
    for (int p = lo; p <= hi; ++p)
        if (pc(p) == pc(pcl) && (best < 0 || std::abs(p - target) < std::abs(best - target))) best = p;
    return best;
}
std::vector<int> chordTonesIn(const StrategyInput& in, Tick t, int lo, int hi) {
    auto pcs = chordPcs(in, t);
    std::vector<int> v;
    for (int p = std::max(0, lo); p <= std::min(127, hi); ++p) if (hasPc(pcs, p)) v.push_back(p);
    return v;
}
// A seeded chord tone within maxDist of ref (fallback: the nearest chord tone).
int chordToneNear(const StrategyInput& in, Tick t, int ref, int maxDist, RandomStream& rng) {
    auto all = chordTonesIn(in, t, in.low, in.high);
    std::vector<int> c;
    for (int p : all) if (std::abs(p - ref) <= maxDist) c.push_back(p);
    if (c.empty()) return byDistance(all, ref).front();
    return c[static_cast<std::size_t>(pick(rng, c.size()))];
}
int startTarget(const StrategyInput& in) { return in.low + (in.high - in.low) / 3; }
Note mk(Tick t, Tick d, int p, int v) { return {0, t, d, p, std::clamp(v, 1, 127)}; }

// ---------------- contrary to lead ----------------
RV contraryCore(const V& lead, const Grid& g, RandomStream& rng) {
    const auto& in = g.in;
    V L;
    for (const auto& n : lead) if (n.start >= g.t0 && n.start < g.t1) L.push_back(n);
    if (L.empty()) return RV::fail("bass_interaction.infeasible", "the lead has no onset inside the span");
    V out;
    int prev = nearestPc(in.low + 3 * (in.high - in.low) / 5, rootPc(in, L[0].start), in.low, in.high);
    for (std::size_t i = 0; i < L.size(); ++i) {
        Tick t = L[i].start;
        int p = prev;
        if (i > 0) {
            auto tones = chordTonesIn(in, t, in.low, in.high);
            int dl = sgn(L[i].pitch - L[i - 1].pitch);
            if (dl == 0) {
                if (!hasPc(chordPcs(in, t), prev)) p = byDistance(tones, prev).front();
            } else {
                std::vector<int> contrary, along;
                for (int q : tones) {
                    int d = (q - prev) * -dl;
                    if (d > 0 && d <= 12) contrary.push_back(q);
                    if ((q - prev) * dl > 0) along.push_back(q);
                }
                if (!contrary.empty()) {
                    contrary = byDistance(contrary, prev);
                    p = contrary[0];
                    if (contrary.size() > 1 && std::abs(contrary[1] - prev) <= 7 && rng.chance(0.25)) p = contrary[1];
                } else if (!along.empty()) {
                    p = byDistance(along, prev).front();
                }
            }
        }
        Tick end = i + 1 < L.size() ? L[i + 1].start : g.t1;
        bool down = (t - g.t0) % g.bar == 0;
        out.push_back(mk(t, end - t, p, down ? 96 : 84));
        prev = p;
    }
    return out;
}

// ---------------- syncopated anticipation ----------------
RV anticipation(const Grid& g, RandomStream& rng) {
    const auto& in = g.in;
    V out;
    int prev = nearestPc(startTarget(in), rootPc(in, g.t0), in.low, in.high);
    out.push_back(mk(g.t0, g.beat, prev, 100));
    for (int b = 0; b < in.bars; ++b) {
        Tick bs = g.barStart(b);
        bool last = b + 1 >= in.bars;
        Tick limit = last ? g.bar : g.bar - g.h;
        std::vector<Tick> slots;
        for (Tick k = 1; k * g.h + g.h <= limit; k += 2) if (k * g.h >= g.beat) slots.push_back(k * g.h);
        if (!slots.empty()) {
            std::size_t count = 1 + static_cast<std::size_t>(pick(rng, std::min<std::size_t>(3, slots.size())));
            rng.shuffle(slots);
            slots.resize(count);
            std::sort(slots.begin(), slots.end());
            for (Tick s : slots) {
                int p = chordToneNear(in, bs + s, prev, 7, rng);
                out.push_back(mk(bs + s, g.h, p, 78 + pick(rng, 8)));
                prev = p;
            }
        }
        if (!last) {
            Tick nb = g.barStart(b + 1);
            int p = nearestPc(prev, rootPc(in, nb), in.low, in.high);
            out.push_back(mk(nb - g.h, g.h + g.beat, p, 105));
            prev = p;
        }
    }
    std::sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    return out;
}

// ---------------- chromatic approach walk ----------------
RV chromaticWalk(const Grid& g, RandomStream& rng) {
    const auto& in = g.in;
    int lo = in.low + 2, hi = in.high - 2;
    std::vector<int> roots;
    for (int b = 0; b < in.bars; ++b)
        roots.push_back(nearestPc(b == 0 ? startTarget(in) : roots.back(), rootPc(in, g.barStart(b)), lo, hi));
    V out;
    for (int b = 0; b < in.bars; ++b) {
        Tick bs = g.barStart(b);
        int T = b + 1 < in.bars ? roots[static_cast<std::size_t>(b + 1)] : roots[static_cast<std::size_t>(b)];
        int s = rng.chance(0.5) ? 1 : -1;
        int prev = roots[static_cast<std::size_t>(b)];
        out.push_back(mk(bs, g.beat, prev, 100));
        for (int k = 1; k < g.nb; ++k) {
            int p;
            if (g.nb >= 3 && k == g.nb - 2) p = T + 2 * s;
            else if (k == g.nb - 1) p = T + s;
            else p = chordToneNear(in, bs + k * g.beat, prev, 7, rng);
            out.push_back(mk(bs + k * g.beat, g.beat, p, 84 + pick(rng, 6)));
            prev = p;
        }
    }
    return out;
}

// ---------------- delayed root ----------------
RV delayedRoot(const Grid& g, RandomStream& rng) {
    const auto& in = g.in;
    V out;
    int prevRoot = startTarget(in);
    for (int b = 0; b < in.bars; ++b) {
        Tick bs = g.barStart(b);
        int rpc = rootPc(in, bs);
        int root = nearestPc(prevRoot, rpc, in.low, in.high);
        std::vector<int> others;
        for (int p : chordTonesIn(in, bs, in.low, in.high)) if (pc(p) != rpc && std::abs(p - root) <= 9) others.push_back(p);
        int tone = others.empty() ? std::clamp(root + 7, in.low, in.high) : others[static_cast<std::size_t>(pick(rng, others.size()))];
        int k = 1 + pick(rng, static_cast<std::size_t>(std::max(1, g.nb / 2)));
        out.push_back(mk(bs, k * g.beat, tone, 92));
        out.push_back(mk(bs + k * g.beat, g.bar - k * g.beat, root, 102));
        prevRoot = root;
    }
    return out;
}

// ---------------- pedal to walking ----------------
RV pedalToWalking(const Grid& g, RandomStream& rng) {
    const auto& in = g.in;
    int P = in.bars / 2;
    Tick u = rng.chance(0.5) ? g.h : g.beat;
    int pedal = nearestPc(startTarget(in), in.ctx.key.tonic, in.low, in.high);
    V out;
    for (Tick t = g.t0; t < g.barStart(P); t += u) out.push_back(mk(t, u, pedal, (t - g.t0) % g.beat == 0 ? 96 : 80));
    std::vector<int> roots;
    for (int b = P; b < in.bars; ++b) roots.push_back(nearestPc(roots.empty() ? pedal : roots.back(), rootPc(in, g.barStart(b)), in.low, in.high));
    auto diatonic = scalePitches(in);
    for (int b = P; b < in.bars; ++b) {
        Tick bs = g.barStart(b);
        std::size_t idx = static_cast<std::size_t>(b - P);
        int prev = roots[idx];
        bool hasNext = idx + 1 < roots.size();
        out.push_back(mk(bs, g.beat, prev, 100));
        for (int k = 1; k < g.nb; ++k) {
            std::vector<int> c;
            for (int q : diatonic) {
                if (q == prev || std::abs(q - prev) > 7) continue;
                if (hasNext && std::abs(q - roots[idx + 1]) > 7 * (g.nb - k)) continue;  // the next root stays reachable
                if (k == g.nb - 1 && hasNext && q == roots[idx + 1]) continue;
                c.push_back(q);
            }
            int p = c.empty() ? prev : c[static_cast<std::size_t>(pick(rng, c.size()))];
            out.push_back(mk(bs + k * g.beat, g.beat, p, 84 + pick(rng, 6)));
            prev = p;
        }
    }
    return out;
}

// ---------------- call and response ----------------
RV callResponse(const Grid& g, RandomStream& rng) {
    const auto& in = g.in;
    std::vector<Tick> pos;
    for (Tick k = g.beat / g.h; k * g.h < g.bar; ++k) pos.push_back(k * g.h);
    std::size_t count = std::min<std::size_t>(pos.size(), 3 + static_cast<std::size_t>(pick(rng, 3)));
    rng.shuffle(pos);
    pos.resize(count);
    std::sort(pos.begin(), pos.end());
    V out;
    int prev = startTarget(in);
    for (int b = 0; b < in.bars; ++b) {
        Tick bs = g.barStart(b);
        if (b % 2 == 0) {
            prev = nearestPc(prev, rootPc(in, bs), in.low, in.high);
            out.push_back(mk(bs, g.bar, prev, 100));
            continue;
        }
        for (std::size_t i = 0; i < pos.size(); ++i) {
            Tick t = bs + pos[i], end = i + 1 < pos.size() ? bs + pos[i + 1] : bs + g.bar;
            int p = chordToneNear(in, t, prev, 7, rng);
            out.push_back(mk(t, end - t, p, i == 0 ? 96 : 84));
            prev = p;
        }
    }
    return out;
}

using Fn = RV (*)(const Grid&, RandomStream&);
const std::map<std::string, Fn>& builders() {
    static const std::map<std::string, Fn> m = {
        {"bi_syncopated_anticipation", anticipation}, {"bi_chromatic_walk", chromaticWalk},
        {"bi_delayed_root", delayedRoot},             {"bi_pedal_to_walking", pedalToWalking},
        {"bi_call_response", callResponse},
    };
    return m;
}
}  // namespace

int nearestPitchOfClass(int target, int pcl, int lo, int hi) { return nearestPc(target, pcl, lo, hi); }
int chordRootClass(const StrategyInput& in, Tick t) { return rootPc(in, t); }
int seededChordToneNear(const StrategyInput& in, Tick t, int ref, int maxDist, RandomStream& rng) { return chordToneNear(in, t, ref, maxDist, rng); }

std::vector<Note> guideLead(const StrategyInput& in) {
    V v;
    Tick beat = in.ctx.timeMap.ticksPerBeat(in.startBar);
    int prev = 0, j = 0;
    for (Tick t = spanStart(in); t < spanEnd(in); t += beat, ++j) {
        auto c = chordTonesIn(in, t, 67, 84);
        int p = -1;
        auto above = [&] { for (int x : c) if (x > prev) return x; return -1; };
        auto below = [&] { int r = -1; for (int x : c) if (x < prev) r = x; return r; };
        if (j == 0) {
            for (int x : c) if (x >= 72) { p = x; break; }
        } else {
            bool up = (j / 3) % 2 == 0;
            p = up ? above() : below();
            if (p < 0) p = up ? below() : above();
        }
        v.push_back(mk(t, beat, p, 90));
        prev = p;
    }
    return v;
}

RV contraryBass(const std::vector<Note>& lead, const StrategyInput& in, RandomStream& rng) {
    auto g = makeGrid(in);
    if (!g) return g.error();
    if (lead.empty()) return RV::fail("bass_interaction.infeasible", "the lead is empty");
    for (std::size_t i = 1; i < lead.size(); ++i)
        if (lead[i].start <= lead[i - 1].start || lead[i].start < lead[i - 1].end())
            return RV::fail("bass_interaction.infeasible", "the lead must be sorted and non-overlapping");
    return contraryCore(lead, g.value(), rng);
}

RV bassInteraction(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    if (id == "bi_contrary_to_lead") return contraryBass(guideLead(in), in, rng);
    auto it = builders().find(id);
    if (it == builders().end()) return RV::fail("bass_interaction.unknown_strategy", "no bass interaction strategy '" + id + "'");
    auto g = makeGrid(in);
    if (!g) return g.error();
    return it->second(g.value(), rng);
}

// MG-1543: independent bass line over a root line's rhythm.
RV independentBassLine(const std::vector<Note>& rootLine, const StrategyInput& in) {
    if (in.low > in.high) return RV::fail("bass_interaction.infeasible", "the bass register is empty");
    V line = rootLine;
    std::stable_sort(line.begin(), line.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    V out = line;
    if (line.empty()) return out;
    // The chord a note belongs to: the first chord starting while it sounds (an anticipation), else the chord at its start.
    auto chordOf = [&](const Note& n) -> const ChordEvent* {
        const ChordEvent* next = nullptr;
        for (const auto& ch : in.ctx.chords)
            if (ch.start > n.start && ch.start < n.end() && (!next || ch.start < next->start)) next = &ch;
        return next ? next : in.ctx.chordAt(n.start);
    };
    auto tonesOf = [&](const ChordEvent& ch, bool root) {
        std::vector<int> v;
        for (int p = std::max(0, in.low); p <= std::min(127, in.high); ++p)
            if (hasPc(ch.pitchClasses, p) && (pc(p) == pc(ch.root)) == root) v.push_back(p);
        return v;
    };
    std::vector<const ChordEvent*> chords(line.size(), nullptr);
    std::vector<bool> firstUnder(line.size(), false);
    int prev = -1;
    const ChordEvent* prevChord = nullptr;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const ChordEvent* ch = chordOf(line[i]);
        chords[i] = ch;
        if (!ch || ch->pitchClasses.empty()) {
            prev = out[i].pitch;
            prevChord = ch;
            continue;
        }
        firstUnder[i] = ch != prevChord;
        const int ref = prev < 0 ? line[i].pitch : prev;
        const auto roots = tonesOf(*ch, true), others = tonesOf(*ch, false);
        std::vector<int> cands = firstUnder[i] ? roots : (others.empty() ? roots : others);
        if (cands.empty()) cands = others;
        if (!cands.empty()) {
            cands = byDistance(cands, ref);
            int p = cands.front();
            if (!firstUnder[i] && p == prev && cands.size() > 1) p = cands[1];
            out[i].pitch = p;
        }
        prev = out[i].pitch;
        prevChord = ch;
    }
    bool same = true;
    for (std::size_t i = 0; i < line.size() && same; ++i) same = out[i].pitch == line[i].pitch;
    if (same) {
        // One note takes a non-root chord tone: the first note that is not first under its chord, else any.
        for (int pass = 0; pass < 2 && same; ++pass)
            for (std::size_t i = 0; i < line.size() && same; ++i) {
                if (!chords[i] || (pass == 0 && firstUnder[i])) continue;
                const auto others = tonesOf(*chords[i], false);
                if (others.empty()) continue;
                out[i].pitch = byDistance(others, line[i].pitch).front();
                same = out[i].pitch == line[i].pitch;
            }
    }
    return out;
}

void registerBassInteractionStrategies(GeneratorRegistry& r) {
    struct Def { const char* id; const char* name; const char* desc; };
    const Def defs[] = {
        {"bi_contrary_to_lead", "Bass: contrary to lead",
         "One chord tone at each guide-lead onset, moving against the lead's direction except at the register edge."},
        {"bi_syncopated_anticipation", "Bass: syncopated anticipations",
         "Each new chord root anticipated half a beat before the barline and tied over it, with off-beat chord-tone fills."},
        {"bi_chromatic_walk", "Bass: chromatic approach walk",
         "Walking line, one note per beat, chord root on each downbeat, entered by a two-note chromatic approach."},
        {"bi_delayed_root", "Bass: delayed root",
         "A non-root chord tone on each downbeat, the root arriving on a later beat within the first half bar."},
        {"bi_pedal_to_walking", "Bass: pedal to walking",
         "Tonic pedal in a constant rhythm for the first half of the span, then a diatonic walking line on chord roots."},
        {"bi_call_response", "Bass: call and response",
         "Held roots in call bars leave space for the lead; response bars answer with one recurring off-downbeat rhythm."},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "bass", {TrackRole::Bass}, d.desc,
                                "Bass-line practice (general concepts); voice independence (Huron 2001, S002); original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> RV { return bassInteraction(id, in, rng); });
    }
}

}  // namespace mg::gen::bassint
