// MG-1473 restyle selected bars keeping motif relations (see restyle.h). Original implementation.
#include "midigenesis/generators/restyle.h"

#include <algorithm>
#include <optional>

#include "midigenesis/theory/theory.h"

namespace mg::gen {

namespace {
using V = std::vector<Note>;

V barNotes(const V& notes, const TimeMap& tm, int b) {
    const Tick a = tm.barToTick(b), z = tm.barToTick(b + 1);
    V v;
    for (const auto& n : notes)
        if (n.start >= a && n.start < z) v.push_back(n);
    std::stable_sort(v.begin(), v.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; });
    return v;
}

// Absolute scale degree of a pitch (degree 0 = the tonic pitch class in octave 0), or nullopt out of the scale.
std::optional<int> absDegree(int pitch, int tonic, const theory::Scale& s) {
    const int idx = theory::degreeOf(pitch, tonic, s);
    if (idx < 0) return std::nullopt;
    const int rel = pitch - tonic;
    const int oct = rel >= 0 ? rel / 12 : -((-rel + 11) / 12);
    return oct * static_cast<int>(s.intervals.size()) + idx;
}

// `n` moved by `steps` scale steps; a pitch out of the scale moves by the semitones its nearest scale pitch moves.
int moveBySteps(int pitch, int steps, int tonic, const theory::Scale& s) {
    const int snapped = theory::snapToScale(pitch, tonic, s);
    const auto d = absDegree(snapped, tonic, s);
    if (!d) return pitch;
    const int to = theory::degreeToPitch(*d + steps, tonic, s);
    return std::clamp(pitch + (to - snapped), 0, 127);
}
}  // namespace

std::optional<int> barRelation(const std::vector<Note>& notes, const Context& ctx, int b) {
    if (b < 1) return std::nullopt;
    const TimeMap& tm = ctx.timeMap;
    if (tm.ticksPerBar(b) != tm.ticksPerBar(b - 1)) return std::nullopt;
    const V x = barNotes(notes, tm, b - 1), y = barNotes(notes, tm, b);
    if (x.empty() || x.size() != y.size()) return std::nullopt;
    const theory::Scale s = ctx.scale();
    const Tick ax = tm.barToTick(b - 1), ay = tm.barToTick(b);
    std::optional<int> steps;
    for (std::size_t i = 0; i < x.size(); ++i) {
        if (x[i].start - ax != y[i].start - ay || x[i].duration != y[i].duration) return std::nullopt;
        const auto dx = absDegree(x[i].pitch, ctx.key.tonic, s), dy = absDegree(y[i].pitch, ctx.key.tonic, s);
        if (!dx || !dy) return std::nullopt;
        if (steps && *steps != *dy - *dx) return std::nullopt;
        steps = *dy - *dx;
    }
    return steps;
}

Result<std::vector<Note>> restyleBars(const std::vector<Note>& notes, const Context& ctx, int firstBar, int lastBar, const VariationOptions& options,
                                      RandomStream& rng, RestyleReport* report) {
    using R = Result<V>;
    if (firstBar < 0 || lastBar < firstBar || lastBar - firstBar > 4096) return R::fail("restyle.bad_bars", "the selection needs 0 <= first bar <= last bar");
    const TimeMap& tm = ctx.timeMap;
    const Tick a = tm.barToTick(firstBar), z = tm.barToTick(lastBar + 1);
    RestyleReport rep;
    V out;
    for (const auto& n : notes) {
        if (n.start >= a && n.start < z) {
            if (n.locked) return R::fail("restyle.locked", "a locked note lies in the selected bars");
            ++rep.notesIn;
        } else {
            out.push_back(n);
            ++rep.outsideKept;
        }
    }
    const theory::Scale s = ctx.scale();
    V prevBar;  // the restyled bar before, for chains
    for (int b = firstBar; b <= lastBar; ++b) {
        const Tick ba = tm.barToTick(b), bz = tm.barToTick(b + 1);
        const auto rel = b > firstBar ? barRelation(notes, ctx, b) : std::nullopt;
        V made;
        if (rel) {
            rep.relations.push_back({b, *rel});
            for (Note n : prevBar) {
                n.start += ba - tm.barToTick(b - 1);
                n.pitch = moveBySteps(n.pitch, *rel, ctx.key.tonic, s);
                n.id = 0;  // new notes: the caller gives ids
                made.push_back(n);
            }
        } else {
            const V src = barNotes(notes, tm, b);
            if (!src.empty()) rep.chainHeads.push_back(b);
            for (Note n : src.empty() ? V{} : vary(src, ctx, options, rng)) {
                if (n.start < ba || n.start >= bz) continue;  // vary keeps the bar; anything it moved out is dropped
                n.duration = std::max<Tick>(1, std::min(n.duration, bz - n.start));
                n.locked = false;
                n.id = 0;
                made.push_back(n);
            }
        }
        out.insert(out.end(), made.begin(), made.end());
        rep.notesOut += static_cast<int>(made.size());
        prevBar = std::move(made);
    }
    std::stable_sort(out.begin(), out.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; });
    if (report) *report = rep;
    return out;
}

}  // namespace mg::gen
