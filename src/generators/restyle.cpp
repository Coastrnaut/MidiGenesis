// MG-1473 restyle selected bars keeping motif relations (see restyle.h). Original implementation.
#include "midigenesis/generators/restyle.h"

#include <algorithm>
#include <optional>
#include <set>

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
    // Lead 2026-12-13: with every amount 0 nothing is restyled, so the notes come back exactly (held notes uncut).
    if (options.ornament <= 0 && options.passing <= 0 && options.neighbor <= 0 && options.syncopation <= 0 && options.octave <= 0) {
        rep.notesOut = rep.notesIn;
        if (report) *report = rep;
        return notes;
    }
    const theory::Scale s = ctx.scale();
    V prevBar;  // the restyled bar before, for chains
    for (int b = firstBar; b <= lastBar; ++b) {
        const Tick ba = tm.barToTick(b), bz = tm.barToTick(b + 1);
        // The relation to the bar before as a plain flag and step count (0 when there is none), so no optional is copied
        // into the report (GCC 13 -Wmaybe-uninitialized on that copy); the behaviour is the same.
        const std::optional<int> found = b > firstBar ? barRelation(notes, ctx, b) : std::nullopt;
        const bool related = found.has_value();
        const int relSteps = found.value_or(0);
        const V src = barNotes(notes, tm, b);
        V made;
        if (related) {
            rep.relations.push_back({b, relSteps});
            // Lead 2026-12-13: the copy keeps this bar's own velocities (the original note sounding at that offset).
            auto ownVelocity = [&](Tick offset, int fallback) {
                int v = src.empty() ? fallback : src.front().velocity;
                for (const auto& o : src)
                    if (o.start - ba <= offset) v = o.velocity;
                return v;
            };
            for (Note n : prevBar) {
                n.start += ba - tm.barToTick(b - 1);
                n.pitch = moveBySteps(n.pitch, relSteps, ctx.key.tonic, s);
                n.velocity = ownVelocity(n.start - ba, n.velocity);
                n.id = 0;  // new notes: the caller gives ids
                made.push_back(n);
            }
        } else {
            if (!src.empty()) rep.chainHeads.push_back(b);
            V varied = src.empty() ? V{} : vary(src, ctx, options, rng);
            // Lead 2026-12-13 01:38: vary may split a note into pieces that share its id. If any piece of an original
            // note lands outside the bar (an anticipation pushed onto the bar line, a held note's second half), every
            // piece of it is dropped and the original note is kept as it was (kept_original). Matched by id, so this
            // needs ids (project notes have them; id-0 notes are not tracked).
            std::set<StableId> escaped;
            for (const auto& m : varied)
                if (m.id != 0 && (m.start < ba || m.start >= bz)) escaped.insert(m.id);
            std::set<StableId> seen;
            for (Note n : varied) {
                if (n.start < ba || n.start >= bz) continue;
                if (n.id != 0 && escaped.count(n.id)) continue;
                n.locked = false;
                // The first piece carrying an original id keeps it; added pieces (grace, passing, neighbour) get new ids.
                if (n.id != 0 && !seen.insert(n.id).second) n.id = 0;
                made.push_back(n);
            }
            for (const auto& o : src)
                if (o.id != 0 && escaped.count(o.id)) {
                    made.push_back(o);
                    ++rep.keptOriginal;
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
