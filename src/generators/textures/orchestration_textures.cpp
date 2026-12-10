// MG-246 orchestration texture strategies (see orchestration_textures.h). Original implementation of general
// orchestration practice; roles are declared encodings (band, rhythm, velocity), not perceptual claims.
#include "midigenesis/generators/orchestration_textures.h"

#include <algorithm>
#include <cstdint>

#include "../strategy_support.h"

namespace mg::gen::ot {

int bandLow(int band, int positions, int bands) { return (band * positions) / bands; }
int bandHigh(int band, int positions, int bands) { return ((band + 1) * positions) / bands - 1; }
int bandOf(int rank, int positions, int bands) {
    for (int i = 0; i < bands; ++i)
        if (rank >= bandLow(i, positions, bands) && rank <= bandHigh(i, positions, bands)) return i;
    return -1;
}

namespace {

using RV = Result<std::vector<Note>>;

int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }

struct Bar { Tick start; Tick length; Tick beat; Tick half; int beats; int halves; };

struct Setup {
    std::vector<int> sp;  // scale pitches of the register (ranks)
    std::vector<Bar> bars;
};

// Seeded uniform pick of a rank in [lo, hi]: chord tones at t first, else any rank of the range.
int pickRank(const StrategyInput& in, const std::vector<int>& sp, int lo, int hi, Tick t, RandomStream& rng, int exclude = -1) {
    auto pcs = detail::chordPcs(in, t);
    std::vector<int> ct, all;
    for (int r = lo; r <= hi; ++r) {
        if (r == exclude) continue;
        all.push_back(r);
        if (detail::hasPc(pcs, sp[static_cast<std::size_t>(r)])) ct.push_back(r);
    }
    const auto& c = ct.empty() ? all : ct;
    return c[static_cast<std::size_t>(pick(rng, c.size()))];
}

// Seeded step in [-w, w] reflected at [lo, hi].
int walk(int r, int lo, int hi, int w, RandomStream& rng) {
    int n = r + pick(rng, static_cast<std::size_t>(2 * w + 1)) - w;
    if (n < lo) n = lo + (lo - n);
    if (n > hi) n = hi - (n - hi);
    return std::clamp(n, lo, hi);
}

Note mk(Tick start, Tick duration, int pitch, int velocity) { return {0, start, duration, pitch, velocity}; }

std::vector<Note> sorted(std::vector<Note> v) {
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}

// Layered texture: layer k in band k of B; rate 0 = bar notes, 1 = beat notes, 2 = half-beat walk.
std::vector<Note> layers(const StrategyInput& in, const Setup& s, int B, const std::vector<int>& rate, const std::vector<int>& vel,
                         int activeUpTo(int b, int K), RandomStream& rng) {
    int P = static_cast<int>(s.sp.size()), K = static_cast<int>(s.bars.size());
    std::vector<int> cur(static_cast<std::size_t>(B), -1);
    std::vector<Note> out;
    for (int b = 0; b < K; ++b) {
        const Bar& bar = s.bars[static_cast<std::size_t>(b)];
        int top = activeUpTo(b, K);
        for (int k = 0; k < B && k <= top; ++k) {
            int lo = bandLow(k, P, B), hi = bandHigh(k, P, B), v = vel[static_cast<std::size_t>(k)];
            int r = rate[static_cast<std::size_t>(k)];
            if (r == 0) {
                out.push_back(mk(bar.start, bar.length, s.sp[static_cast<std::size_t>(pickRank(in, s.sp, lo, hi, bar.start, rng))], v));
            } else if (r == 1) {
                for (int j = 0; j < bar.beats; ++j) {
                    Tick t = bar.start + j * bar.beat;
                    out.push_back(mk(t, bar.beat, s.sp[static_cast<std::size_t>(pickRank(in, s.sp, lo, hi, t, rng))], v));
                }
            } else {
                int& c = cur[static_cast<std::size_t>(k)];
                for (int j = 0; j < bar.halves; ++j) {
                    Tick t = bar.start + j * bar.half;
                    c = c < 0 ? pickRank(in, s.sp, lo, hi, t, rng) : walk(c, lo, hi, 1, rng);
                    out.push_back(mk(t, bar.half, s.sp[static_cast<std::size_t>(c)], v));
                }
            }
        }
    }
    return out;
}

int allLayers(int, int) { return 1000; }
int sections(int b, int K) { return (4 * b) / K; }

RV registerPartition(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    return sorted(layers(in, s, 3, {0, 1, 2}, {72, 80, 92}, allLayers, rng));
}

RV sparseToDense(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    if (in.bars < kSparseMinBars) return RV::fail("orch.infeasible", "ot_sparse_to_dense needs at least four bars (four sections)");
    return sorted(layers(in, s, 4, {0, 1, 2, 2}, {70, 78, 86, 94}, sections, rng));
}

RV octaveDoubling(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    std::vector<int> upper;
    for (int p : s.sp) if (p - 12 >= in.low) upper.push_back(p);
    if (upper.empty()) return RV::fail("orch.infeasible", "ot_octave_doubling needs a scale pitch p with p - 12 inside the register");
    int hi = static_cast<int>(upper.size()) - 1, c = pick(rng, upper.size());
    std::vector<Note> out;
    auto emit = [&](Tick t, Tick d) {
        c = walk(c, 0, hi, 1, rng);
        int p = upper[static_cast<std::size_t>(c)];
        out.push_back(mk(t, d, p - 12, 80));
        out.push_back(mk(t, d, p, 96));
    };
    for (const Bar& bar : s.bars)
        for (int j = 0; j < bar.beats; ++j) {
            Tick t = bar.start + j * bar.beat;
            if (pick(rng, 2) == 0) emit(t, bar.beat);
            else { emit(t, bar.half); emit(t + bar.half, bar.half); }
        }
    return sorted(out);
}

RV timbralHandoff(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    int P = static_cast<int>(s.sp.size()), c = pickRank(in, s.sp, 0, P - 1, s.bars.front().start, rng);
    std::vector<Note> out;
    for (std::size_t b = 0; b < s.bars.size(); ++b) {
        const Bar& bar = s.bars[b];
        bool even = b % 2 == 0;
        for (int j = 0; j < bar.halves; ++j) {
            if (j > 0) c = walk(c, 0, P - 1, 2, rng);  // j == 0 of bar b > 0 keeps the handoff note
            out.push_back(mk(bar.start + j * bar.half, even ? bar.half : bar.half / 2, s.sp[static_cast<std::size_t>(c)], even ? 96 : 64));
        }
    }
    return out;
}

RV antiphonal(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    int P = static_cast<int>(s.sp.size()), half = P / 2, g = 1 + pick(rng, 2);
    std::vector<Note> out;
    for (std::size_t b = 0; b < s.bars.size(); ++b) {
        const Bar& bar = s.bars[b];
        bool upper = (static_cast<int>(b) / g) % 2 == 0;
        int lo = upper ? half : 0, hi = upper ? P - 1 : half - 1, vel = upper ? 92 : 76;
        for (int j = 0; j < bar.beats; ++j) {
            Tick t = bar.start + j * bar.beat;
            int r1 = pickRank(in, s.sp, lo, hi, t, rng);
            int r2 = pickRank(in, s.sp, lo, hi, t, rng, r1);
            out.push_back(mk(t, bar.beat, s.sp[static_cast<std::size_t>(r1)], vel));
            out.push_back(mk(t, bar.beat, s.sp[static_cast<std::size_t>(r2)], vel));
        }
    }
    return sorted(out);
}

RV melodyForeground(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    int P = static_cast<int>(s.sp.size()), s0 = s.sp.front(), m0 = 0;
    while (m0 < P && s.sp[static_cast<std::size_t>(m0)] < s0 + 5) ++m0;
    Tick t0 = s.bars.front().start, t1 = s.bars.back().start + s.bars.back().length;
    std::vector<Note> fg, out;
    int c = pickRank(in, s.sp, m0, P - 1, t0, rng);
    std::size_t bi = 0;
    for (Tick t = t0; t < t1;) {
        while (t >= s.bars[bi].start + s.bars[bi].length) ++bi;
        Tick h = s.bars[bi].half, d = pick(rng, 2) == 0 ? h : 2 * h;
        if (t + d > t1) d = h;
        if (t > t0) c = walk(c, m0, P - 1, 1, rng);
        fg.push_back(mk(t, d, s.sp[static_cast<std::size_t>(c)], 100));
        t += d;  // a two-half-beat note may tie over the bar line
    }
    out = fg;
    for (const Bar& bar : s.bars)
        for (int j = 0; j < bar.beats; ++j) {
            Tick bs = bar.start + j * bar.beat, be = bs + bar.beat;
            int m = 128;
            for (const auto& f : fg) if (f.start < be && bs < f.end()) m = std::min(m, f.pitch);
            auto pcs = detail::chordPcs(in, bs);
            int best = -1, bestCt = -1;
            for (int p : s.sp)
                if (p <= m - 3) { best = p; if (detail::hasPc(pcs, p)) bestCt = p; }
            out.push_back(mk(bs, bar.beat, bestCt >= 0 ? bestCt : best, 60));
        }
    return sorted(out);
}

}  // namespace

Result<std::vector<Note>> orchestrationTextureStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    static const char* ids[] = {"ot_register_partition", "ot_timbral_handoff", "ot_octave_doubling", "ot_antiphonal", "ot_sparse_to_dense", "ot_melody_foreground"};
    if (std::find_if(std::begin(ids), std::end(ids), [&](const char* x) { return id == x; }) == std::end(ids))
        return RV::fail("orch.unknown_strategy", "no orchestration texture strategy '" + id + "'");
    if (in.bars < 1) return RV::fail("orch.infeasible", "orchestration textures need at least one bar");
    if (in.high - in.low < kMinSpan) return RV::fail("orch.infeasible", "orchestration textures need a register of at least 12 semitones");
    Setup s;
    Tick steps = 0;
    for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
        Tick start = in.ctx.barTick(b), len = in.ctx.barTick(b + 1) - start, beat = in.ctx.timeMap.ticksPerBeat(b);
        if (beat < 2 || len / beat < 2) return RV::fail("orch.infeasible", "orchestration textures need at least two beats per bar");
        steps += len / (beat / 2);
        if (steps > kMaxSteps) return RV::fail("orch.budget", "orchestration textures render at most 8192 half-beat steps");
        s.bars.push_back({start, len, beat, beat / 2, static_cast<int>(len / beat), static_cast<int>(len / (beat / 2))});
    }
    s.sp = detail::scalePitches(in);
    if (id == "ot_register_partition") return registerPartition(in, s, rng);
    if (id == "ot_timbral_handoff") return timbralHandoff(in, s, rng);
    if (id == "ot_octave_doubling") return octaveDoubling(in, s, rng);
    if (id == "ot_antiphonal") return antiphonal(in, s, rng);
    if (id == "ot_sparse_to_dense") return sparseToDense(in, s, rng);
    return melodyForeground(in, s, rng);
}

void registerOrchestrationTextureStrategies(GeneratorRegistry& r) {
    using namespace mg::gen::detail;
    struct Def { const char* id; const char* name; const char* desc; };
    const Def defs[] = {
        {"ot_register_partition", "Register partition",
         "Three register bands with separate rates: bar-long foundation, beat-level chord tones and a half-beat moving line on top."},
        {"ot_timbral_handoff", "Timbral handoff",
         "A half-beat line alternates two declared colours bar by bar (full and detached), passing its last note to the next colour."},
        {"ot_octave_doubling", "Octave doubling",
         "Every melody note is doubled exactly one octave below with the same rhythm, the doubling softer than the line."},
        {"ot_antiphonal", "Antiphonal choirs",
         "Upper and lower choirs alternate in blocks of one or two bars, each sounding two-note chords on every beat."},
        {"ot_sparse_to_dense", "Sparse-to-dense layering",
         "Four register layers enter one per section, from a bar-long foundation to two half-beat lines."},
        {"ot_melody_foreground", "Melody foregrounding",
         "A loud melody always on top, with a soft beat accompaniment kept at least a minor third below it."},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "orchestration", {TrackRole::Strings}, d.desc,
                                "general orchestration practice: stratification, doubling, antiphony, layering (cf. McAdams, Goodchild and Soden 2022; Huron 1989); original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> { return orchestrationTextureStrategy(id, in, rng); });
    }
}

}  // namespace mg::gen::ot
