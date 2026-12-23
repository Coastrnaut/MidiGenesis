// MG-223 motivic transformation library (see motif_transforms.h). Original implementation.
#include "midigenesis/generators/motif_transforms.h"

#include <tuple>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <set>

#include "strategy_support.h"

namespace mg::gen::motif {

namespace {
using RF = Result<Figure>;
RF badParam(const std::string& m) { return RF::fail("motif.bad_param", m); }

// A locked note of any input must reappear identically in the output.
Status lockGuard(const std::vector<const Figure*>& inputs, const Figure& out) {
    for (const Figure* in : inputs)
        for (const auto& n : in->notes)
            if (n.locked && std::find(out.notes.begin(), out.notes.end(), n) == out.notes.end())
                return Status::fail("motif.locked", "transform would alter a locked note at onset " + std::to_string(n.onset));
    return okStatus();
}
RF guarded(const std::vector<const Figure*>& inputs, Figure out) {
    if (auto st = lockGuard(inputs, out); !st) return st.error();
    return out;
}
int sgn(int x) { return (x > 0) - (x < 0); }
// Gaps between onsets; the last gap runs to the span end.
std::vector<Tick> gapsOf(const Figure& f) {
    std::vector<Tick> g;
    for (std::size_t i = 0; i + 1 < f.notes.size(); ++i) g.push_back(f.notes[i + 1].onset - f.notes[i].onset);
    g.push_back(f.span - f.notes.back().onset);
    return g;
}
}  // namespace

Status validate(const Figure& f) {
    if (f.notes.empty() || f.span <= 0) return Status::fail("motif.invalid", "figure needs at least one note and a positive span");
    Tick prevEnd = 0;
    for (std::size_t i = 0; i < f.notes.size(); ++i) {
        const auto& n = f.notes[i];
        if (n.duration < 1 || n.onset < 0 || n.onset + n.duration > f.span) return Status::fail("motif.invalid", "note outside the figure span");
        if (i > 0 && n.onset < prevEnd) return Status::fail("motif.invalid", "notes overlap or are unsorted");
        if (n.velocity < 1 || n.velocity > 127) return Status::fail("motif.invalid", "velocity outside 1..127");
        prevEnd = n.onset + n.duration;
    }
    return okStatus();
}

Figure fromMotif(const Motif& m) {
    Figure f;
    Tick t = 0;
    for (std::size_t i = 0; i < m.degrees.size() && i < m.durations.size(); ++i) {
        f.notes.push_back({m.degrees[i], t, m.durations[i], i < m.velocities.size() ? std::clamp(m.velocities[i], 1, 127) : 90, false});
        t += m.durations[i];
    }
    f.span = t;
    return f;
}

std::vector<Note> place(const Figure& f, Tick start, const Context& ctx, int tonicPitch) {
    int tonic = tonicPitch - theory::pc(tonicPitch - ctx.key.tonic);
    auto s = ctx.scale();
    std::vector<Note> out;
    for (const auto& n : f.notes) out.push_back({0, start + n.onset, n.duration, std::clamp(theory::degreeToPitch(n.degree, tonic, s), 0, 127), n.velocity});
    return out;
}

// ---------------- pitch transforms ----------------
namespace {
RF scaleIntervals(const Figure& f, const std::function<int(int)>& scale) {
    if (auto st = validate(f); !st) return st.error();
    Figure out = f;
    for (std::size_t i = 1; i < f.notes.size(); ++i) {
        if (f.notes[i].locked) continue;
        out.notes[i].degree = out.notes[i - 1].degree + scale(f.notes[i].degree - f.notes[i - 1].degree);
    }
    return out;
}
}  // namespace

RF expandIntervals(const Figure& f, double factor) {
    if (!(factor >= 1.0 && factor <= 4.0)) return badParam("expansion factor outside [1, 4]");
    return scaleIntervals(f, [factor](int iv) { return static_cast<int>(std::lround(factor * iv)); });
}

RF contractIntervals(const Figure& f, double factor) {
    if (!(factor >= 0.25 && factor <= 1.0)) return badParam("contraction factor outside [0.25, 1]");
    return scaleIntervals(f, [factor](int iv) { return iv == 0 ? 0 : sgn(iv) * std::max(1, static_cast<int>(std::lround(factor * std::abs(iv)))); });
}

RF rotatePitches(const Figure& f, int k) {
    if (auto st = validate(f); !st) return st.error();
    std::vector<std::size_t> pos;
    for (std::size_t i = 0; i < f.notes.size(); ++i) if (!f.notes[i].locked) pos.push_back(i);
    Figure out = f;
    if (pos.empty()) return out;
    int m = static_cast<int>(pos.size()), s = ((k % m) + m) % m;
    for (int i = 0; i < m; ++i) out.notes[pos[static_cast<std::size_t>(i)]].degree = f.notes[pos[static_cast<std::size_t>((i + s) % m)]].degree;
    return out;
}

// ---------------- time and structure transforms ----------------
RF rotateRhythm(const Figure& f, int k) {
    if (auto st = validate(f); !st) return st.error();
    int n = static_cast<int>(f.notes.size()), s = ((k % n) + n) % n;
    if (s == 0) return f;
    auto g = gapsOf(f);
    Tick lead = f.notes.front().onset;
    g.back() += lead;  // cyclic: the tail gap wraps to the first onset
    Figure out = f;
    Tick t = lead;
    for (int i = 0; i < n; ++i) {
        std::size_t src = static_cast<std::size_t>((i + s) % n);
        out.notes[static_cast<std::size_t>(i)].onset = t;
        out.notes[static_cast<std::size_t>(i)].duration = std::min(f.notes[src].duration, f.span - t);
        t += g[src];
    }
    return guarded({&f}, out);
}

RF fragment(const Figure& f, std::size_t first, std::size_t count) {
    if (auto st = validate(f); !st) return st.error();
    if (count < 1 || first + count > f.notes.size()) return badParam("fragment outside the figure");
    Tick base = f.notes[first].onset, end = first + count < f.notes.size() ? f.notes[first + count].onset : f.span;
    Figure out;
    out.span = end - base;
    for (std::size_t i = first; i < first + count; ++i) { auto n = f.notes[i]; n.onset -= base; out.notes.push_back(n); }
    return guarded({&f}, out);
}

RF recombine(const Figure& a, const Figure& b, std::size_t splitA, std::size_t splitB) {
    if (auto st = validate(a); !st) return st.error();
    if (auto st = validate(b); !st) return st.error();
    if (splitA < 1 || splitA > a.notes.size() || splitB < 1 || splitB >= b.notes.size()) return badParam("recombination split outside the figures");
    Figure out;
    for (std::size_t i = 0; i < splitA; ++i) out.notes.push_back(a.notes[i]);
    Tick t = splitA < a.notes.size() ? a.notes[splitA].onset : a.span, base = b.notes[splitB].onset;
    int junction = b.notes[splitB].degree - b.notes[splitB - 1].degree;
    int shift = a.notes[splitA - 1].degree + junction - b.notes[splitB].degree;
    for (std::size_t j = splitB; j < b.notes.size(); ++j) {
        auto n = b.notes[j];
        n.onset = t + (n.onset - base);
        n.degree += shift;
        out.notes.push_back(n);
    }
    out.span = t + (b.span - base);
    return guarded({&a, &b}, out);
}

RF interpolate(const Figure& f, int maxFill) {
    if (auto st = validate(f); !st) return st.error();
    if (maxFill < 1 || maxFill > 6) return badParam("maxFill outside [1, 6]");
    Figure out;
    out.span = f.span;
    for (std::size_t i = 0; i < f.notes.size(); ++i) {
        auto x = f.notes[i];
        int delta = i + 1 < f.notes.size() ? f.notes[i + 1].degree - x.degree : 0;
        int fills = std::abs(delta) - 1;
        Tick piece = i + 1 < f.notes.size() && fills >= 1 ? (f.notes[i + 1].onset - x.onset) / (fills + 1) : 0;
        if (x.locked || fills < 1 || fills > maxFill || piece < kMinFigureNote) { out.notes.push_back(x); continue; }
        auto shortened = x;
        shortened.duration = std::min(x.duration, piece);
        out.notes.push_back(shortened);
        for (int j = 1; j <= fills; ++j)
            out.notes.push_back({x.degree + sgn(delta) * j, x.onset + j * piece, piece, std::max(1, x.velocity - 10), false});
    }
    return guarded({&f}, out);
}

RF displace(const Figure& f, Tick offset) {
    if (auto st = validate(f); !st) return st.error();
    if (offset < 0 || offset > f.span) return badParam("displacement outside [0, span]");
    if (offset == 0 || offset == f.span) return f;
    Figure out = f;
    for (auto& n : out.notes) {
        n.onset = (n.onset + offset) % f.span;
        n.duration = std::min(n.duration, f.span - n.onset);
    }
    std::stable_sort(out.notes.begin(), out.notes.end(), [](const FigureNote& a, const FigureNote& b) { return a.onset < b.onset; });
    return guarded({&f}, out);
}

namespace {
RF scaleTime(const Figure& f, int p, int q) {
    Figure out = f;
    auto sc = [&](Tick v, Tick& r) { if ((v * p) % q != 0) return false; r = v * p / q; return true; };
    if (!sc(f.span, out.span)) return RF::fail("motif.inexact", "ratio does not give whole ticks");
    for (std::size_t i = 0; i < f.notes.size(); ++i) {
        if (!sc(f.notes[i].onset, out.notes[i].onset) || !sc(f.notes[i].duration, out.notes[i].duration)) return RF::fail("motif.inexact", "ratio does not give whole ticks");
        if (out.notes[i].duration < std::min(kMinFigureNote, f.notes[i].duration)) return RF::fail("motif.too_short", "a note would be shorter than 30 ticks");
    }
    return guarded({&f}, out);
}
}  // namespace

RF augmentRational(const Figure& f, int p, int q) {
    if (auto st = validate(f); !st) return st.error();
    if (q < 1 || q > 8 || p < q || p > 8 * q) return badParam("augmentation ratio must satisfy 1 <= q <= p <= 8q, q <= 8");
    return scaleTime(f, p, q);
}

RF diminishRational(const Figure& f, int p, int q) {
    if (auto st = validate(f); !st) return st.error();
    if (q < 1 || q > 8 || p < 1 || p > q) return badParam("diminution ratio must satisfy 1 <= p <= q <= 8");
    return scaleTime(f, p, q);
}

RF dottedPairs(const Figure& f) {
    if (auto st = validate(f); !st) return st.error();
    Figure out = f;
    int pairs = 0;
    for (std::size_t i = 0; i + 1 < out.notes.size();) {
        auto& x = out.notes[i];
        auto& y = out.notes[i + 1];
        if (x.duration == y.duration && y.onset == x.onset + x.duration && (2 * x.duration) % 4 == 0) {
            const Tick sum = 2 * x.duration;
            if (sum / 4 < kMinFigureNote) return RF::fail("motif.invalid", "a dotted pair would give a note shorter than 30 ticks");
            x.duration = sum * 3 / 4;
            y.onset = x.onset + x.duration;
            y.duration = sum / 4;
            ++pairs;
            i += 2;
        } else {
            ++i;
        }
    }
    if (pairs == 0) return RF::fail("motif.invalid", "no equal pair");
    return guarded({&f}, out);
}

RF progressiveRhythm(const Figure& f, double endFactor) {
    if (auto st = validate(f); !st) return st.error();
    if (!(endFactor >= 0.5 && endFactor <= 2.0)) return badParam("end factor outside [0.5, 2]");
    std::size_t n = f.notes.size();
    if (n == 1 || endFactor == 1.0) return f;
    auto g = gapsOf(f);
    Figure out = f;
    Tick t = f.notes.front().onset;
    for (std::size_t i = 0; i < n; ++i) {
        double s = 1.0 + (endFactor - 1.0) * double(i) / double(n - 1);
        Tick gi = static_cast<Tick>(std::llround(double(g[i]) * s));
        Tick di = std::min(gi, static_cast<Tick>(std::llround(double(f.notes[i].duration) * s)));
        if (di < std::min(kMinFigureNote, f.notes[i].duration)) return RF::fail("motif.too_short", "a note would be shorter than 30 ticks");
        out.notes[i].onset = t;
        out.notes[i].duration = di;
        t += gi;
    }
    out.span = t;
    return guarded({&f}, out);
}

// ---------------- dynamics ----------------
RF reinterpretMeter(const Figure& f, const std::vector<int>& groups, Tick unit) {
    if (auto st = validate(f); !st) return st.error();
    if (groups.empty() || unit < kMinFigureNote) return badParam("grouping needs at least one group and a unit of >= 30 ticks");
    for (int g : groups) if (g < 1 || g > 8) return badParam("group sizes must be 1..8 units");
    std::set<Tick> starts;
    Tick t = 0;
    for (std::size_t k = 0; t < f.span && k < 100000; ++k) { starts.insert(t); t += groups[k % groups.size()] * unit; }
    Figure out = f;
    for (auto& n : out.notes) if (!n.locked) n.velocity = starts.count(n.onset) ? 105 : 75;
    return out;
}

// ---------------- MG-2384: masking, inversion, retrograde ----------------
RF maskFigure(const Figure& f, const std::vector<bool>& keep) {
    if (auto st = validate(f); !st) return st.error();
    if (keep.size() != f.notes.size()) return badParam("mask needs one flag per note");
    Figure out;
    out.span = f.span;
    for (std::size_t i = 0; i < f.notes.size(); ++i)
        if (keep[i]) out.notes.push_back(f.notes[i]);
    if (out.notes.empty()) return RF::fail("motif.invalid", "the mask drops every note");
    return guarded({&f}, out);
}

RF invertFigure(const Figure& f, int axisDegree) {
    if (auto st = validate(f); !st) return st.error();
    if (axisDegree < -64 || axisDegree > 64) return badParam("inversion axis outside -64..64");
    Figure out = f;
    for (auto& n : out.notes)
        if (!n.locked) n.degree = 2 * axisDegree - n.degree;
    return out;
}

RF retrogradeFigure(const Figure& f) {
    if (auto st = validate(f); !st) return st.error();
    Figure out = f;
    for (auto& n : out.notes) n.onset = f.span - n.onset - n.duration;
    // A valid figure has no two notes at one onset (validate: non-overlapping), so the onset alone decides; the rest of
    // the note breaks a tie anyway, and the sort is stable, so the order never depends on the library.
    std::stable_sort(out.notes.begin(), out.notes.end(), [](const FigureNote& a, const FigureNote& b) {
        return std::tie(a.onset, a.degree, a.duration, a.velocity, a.locked) < std::tie(b.onset, b.degree, b.duration, b.velocity, b.locked);
    });
    return guarded({&f}, out);
}

const std::vector<TransformInfo>& transformCatalog() {
    static const std::vector<TransformInfo> c = {
        {"interval_expansion", "Interval expansion", "pitch", "factor 1 is the identity; interval directions are preserved"},
        {"interval_contraction", "Interval contraction", "pitch", "factor 1 is the identity; directions preserved; no new repetitions"},
        {"pitch_rotation", "Pitch rotation", "pitch", "rotation by the note count is the identity; degree multiset and timing preserved"},
        {"rhythm_rotation", "Rhythmic rotation", "time", "rotation by the note count is the identity; pitch order and span preserved"},
        {"fragmentation", "Fragmentation", "structure", "fragment(0, n) is the identity; fragments are contiguous"},
        {"recombination", "Recombination", "structure", "recombine(m, m, k, k) = m"},
        {"interpolation", "Interpolation", "structure", "stepwise motifs are unchanged; original onsets and span preserved"},
        {"metric_displacement", "Metric displacement", "time", "offset 0 or span is the identity"},
        {"rational_augmentation", "Rational augmentation", "time", "p/q = 1 is the identity; inverted exactly by q/p diminution"},
        {"rational_diminution", "Rational diminution", "time", "p/q = 1 is the identity; inverted exactly by q/p augmentation"},
        {"progressive_rhythm", "Progressive rhythm (written-out ritardando/accelerando)", "time", "end factor 1 is the identity"},
        {"metric_reinterpretation", "Metric reinterpretation", "dynamics", "idempotent; pitches and timing unchanged"},
    };
    return c;
}

// ======================= catalog strategies =======================
namespace {
using namespace mg::gen::detail;
using V = std::vector<Note>;
using R = Result<V>;
using Develop = std::function<RF(const Figure& seed, const Figure& other, int k, Tick beat)>;

R developStrategy(const StrategyInput& in, RandomStream& rng, bool needsOther, const Develop& dev) {
    Tick beat = in.ctx.beatTicks(in.startBar);
    int length = static_cast<int>(in.param("length"));
    Figure seed = fromMotif(makeMotif(rng, length, beat));
    Figure other = needsOther ? fromMotif(makeMotif(rng, length, beat)) : seed;
    int mid = (in.low + in.high) / 2;
    int tonic = mid - theory::pc(mid - in.ctx.key.tonic);
    V out;
    int bar = in.startBar, end = in.startBar + in.bars;
    for (int r = 0; bar < end && r < 256; ++r) {
        Figure f = seed;
        if (r % 2 == 1) {
            auto t = dev(seed, other, r / 2, beat);
            if (!t) return t.error();
            f = t.value();
        }
        Tick start = in.ctx.barTick(bar);
        for (const auto& n : place(f, start, in.ctx, tonic)) if (n.start < spanEnd(in)) out.push_back(n);
        int used = 1;
        while (bar + used < end && in.ctx.barTick(bar + used) - start < f.span) ++used;
        if (in.ctx.barTick(bar + used) - start < f.span) used = end - bar;  // last statement clipped at the span end
        bar += used;
    }
    return out;
}

void addMotifStrategy(GeneratorRegistry& r, const char* id, const char* name, const char* desc, const char* prov, bool needsOther, Develop dev) {
    addStrategy(r, makeInfo(id, name, "motif", {TrackRole::Lead}, desc, prov, {{"length", 4, 6, 5, "seed motif length in notes", true}, chordSnapParam()}),
                withChordSnap([needsOther, dev](const StrategyInput& in, RandomStream& rng) -> R { return developStrategy(in, rng, needsOther, dev); }));
}
}  // namespace

void registerMotifTransformStrategies(GeneratorRegistry& r) {
    const char* schoenberg = "Motive variation (Schoenberg, Fundamentals of Musical Composition); original implementation";
    addMotifStrategy(r, "motif_interval_expansion", "Motif: interval expansion",
                     "States a seed motif on a bar line and answers it with versions whose scale-degree intervals are widened by 1.5x, 2x and 2.5x, keeping the contour.",
                     schoenberg, false, [](const Figure& s, const Figure&, int k, Tick) { const double f[] = {1.5, 2.0, 2.5}; return expandIntervals(s, f[k % 3]); });
    addMotifStrategy(r, "motif_interval_contraction", "Motif: interval contraction",
                     "Answers a seed motif with versions whose intervals are narrowed (0.5x, 0.34x) without turning any step into a repetition.",
                     schoenberg, false, [](const Figure& s, const Figure&, int k, Tick) { return contractIntervals(s, k % 2 ? 0.34 : 0.5); });
    addMotifStrategy(r, "motif_pitch_rotation", "Motif: pitch rotation",
                     "Keeps the seed rhythm and cyclically rotates the order of its pitches, one more position for each answer.",
                     "Cyclic pitch rotation (serial practice, Krenek); original implementation", false,
                     [](const Figure& s, const Figure&, int k, Tick) { int n = static_cast<int>(s.notes.size()); return rotatePitches(s, 1 + k % std::max(1, n - 1)); });
    addMotifStrategy(r, "motif_rhythm_rotation", "Motif: rhythmic rotation",
                     "Keeps the seed pitch order and cyclically rotates its rhythm (onset gaps with their durations), preserving the motif length.",
                     "Talea rotation (isorhythmic practice, concept); original implementation", false,
                     [](const Figure& s, const Figure&, int k, Tick) { int n = static_cast<int>(s.notes.size()); return rotateRhythm(s, 1 + k % std::max(1, n - 1)); });
    addMotifStrategy(r, "motif_fragmentation", "Motif: fragmentation (liquidation)",
                     "Answers the seed with ever shorter head fragments (n-1, n-2, ... notes, at least two), a classical liquidation process.",
                     "Fragmentation and liquidation (Schoenberg; Caplin, Classical Form); original implementation", false,
                     [](const Figure& s, const Figure&, int k, Tick) {
                         std::size_t n = s.notes.size();
                         std::size_t c = std::max<std::size_t>(2, n > 1 + static_cast<std::size_t>(k) ? n - 1 - static_cast<std::size_t>(k) : 2);
                         return fragment(s, 0, std::min(c, n));
                     });
    addMotifStrategy(r, "motif_recombination", "Motif: recombination",
                     "Joins the head of the seed motif to the tail of a second seeded motif (and vice versa), keeping the second motif's junction interval.",
                     "Motive combination (Schoenberg); original implementation", true,
                     [](const Figure& s, const Figure& o, int k, Tick) {
                         return k % 2 == 0 ? recombine(s, o, s.notes.size() / 2, o.notes.size() / 2) : recombine(o, s, o.notes.size() / 2, s.notes.size() / 2);
                     });
    addMotifStrategy(r, "motif_interpolation", "Motif: interpolation",
                     "Answers the seed with a version whose leaps are filled with stepwise passing degrees inside the earlier note's time, keeping every original onset.",
                     "Passing-tone diminution (Aldwell & Schachter, Harmony and Voice Leading); original implementation", false,
                     [](const Figure& s, const Figure&, int, Tick) { return interpolate(s, 3); });
    addMotifStrategy(r, "motif_metric_displacement", "Motif: metric displacement",
                     "Shifts the seed cyclically within its own length by a half, one and one-and-a-half beats so its accents fall on new metric positions.",
                     "Metric displacement (Krebs, Fantasy Pieces, 1999); original implementation", false,
                     [](const Figure& s, const Figure&, int k, Tick beat) { return displace(s, (beat / 2 * (1 + k % 3)) % s.span); });
    addMotifStrategy(r, "motif_rational_augmentation", "Motif: rational augmentation (3:2)",
                     "Answers the seed with an exact 3:2 augmentation of onsets, durations and length (a non-doubling proportional augmentation).",
                     "Proportional augmentation (mensural practice, concept); original implementation", false,
                     [](const Figure& s, const Figure&, int, Tick) { return augmentRational(s, 3, 2); });
    addMotifStrategy(r, "motif_rational_diminution", "Motif: rational diminution (3:4)",
                     "Answers the seed with an exact 3:4 diminution of onsets, durations and length, refusing inexact ticks or notes under 30 ticks.",
                     "Proportional diminution (mensural practice, concept); original implementation", false,
                     [](const Figure& s, const Figure&, int, Tick) { return diminishRational(s, 3, 4); });
    addMotifStrategy(r, "motif_progressive_rhythm", "Motif: progressive rhythm",
                     "Answers the seed with written-out ritardando (gaps growing linearly to 2x) and accelerando (shrinking to 0.5x) versions.",
                     "Written-out tempo modification (rhythmic notation practice); original implementation", false,
                     [](const Figure& s, const Figure&, int k, Tick) { return progressiveRhythm(s, k % 2 ? 0.5 : 2.0); });
    addMotifStrategy(r, "motif_metric_reinterpretation", "Motif: metric reinterpretation",
                     "Keeps pitches and timing of the seed and re-accents it in additive groupings (3+3+2, 3+2+3 eighths), a hemiola-like regrouping.",
                     "Metric regrouping and hemiola (Krebs; additive aksak rhythm, concept); original implementation", false,
                     [](const Figure& s, const Figure&, int k, Tick beat) { return reinterpretMeter(s, k % 2 ? std::vector<int>{3, 2, 3} : std::vector<int>{3, 3, 2}, beat / 2); });
}

}  // namespace mg::gen::motif
