// Section tension realization (MG-637, research mismatch item 14), shared by the MGL compiler and the song engine.
// Moved unchanged from src/mgl/directives.cpp so both paths use one mapping. MG-673 (R6-013) adds applyTensionShape
// (density and register), used by the MGL compiler only.
#include "midigenesis/generators/tension.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "midigenesis/generators/math.h"
#include "midigenesis/theory/theory.h"

namespace mg::gen {
namespace {

int pcOf(int p) { return ((p % 12) + 12) % 12; }

bool has(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }

bool takenAt(const std::vector<Note>& notes, const Note& self, int q) {
    return std::any_of(notes.begin(), notes.end(), [&](const Note& o) { return &o != &self && o.start == self.start && o.pitch == q; });
}

const ChordEvent* chordAt(const std::vector<ChordEvent>& chords, Tick t) {
    const ChordEvent* cur = nullptr;
    for (const auto& c : chords)
        if (c.start <= t && t < c.start + c.duration) cur = &c;  // last match, as theme_follow.cpp
    return cur;
}

}  // namespace

void applyTension(std::vector<Note>& notes, double tension, TrackRole role, const std::vector<ChordEvent>& chords, const KeySignature& key, int low, int high,
                  RandomStream rng) {
    if (notes.empty() || !(tension >= 0.0 || tension < 0.0)) return;  // empty, NaN
    const double d = std::clamp(tension, 0.0, 1.0) - kNeutralTension;
    if (d == 0.0) return;
    const double gain = 1.0 + 0.3 * d;
    for (auto& n : notes) n.velocity = static_cast<int>(std::clamp<long>(std::lround(double(n.velocity) * gain), 1, 127));
    if (role == TrackRole::Drums || role == TrackRole::Percussion) return;
    theory::Scale holder;
    const std::vector<int>* iv = nullptr;
    if (auto s = theory::findScale(key.scale); s.ok() && !s.value().intervals.empty()) {
        holder = s.value();
        iv = &holder.intervals;
    }
    const int tonic = pcOf(key.tonic);
    const int third = iv && has(*iv, 3) && !has(*iv, 4) ? 3 : 4;
    const std::vector<int> triad = {tonic, pcOf(tonic + third), pcOf(tonic + 7)};
    const auto inScale = [&](int p) { return !iv || has(*iv, pcOf(p - tonic)); };
    const auto target = [&](const Note& n, int q) {
        const int p = pcOf(q);
        const ChordEvent* c = chordAt(chords, n.start);
        const bool chord = c && !c->pitchClasses.empty();
        if (d > 0) return inScale(p) && !has(triad, p) && !(chord && has(c->pitchClasses, p));
        if (!chord) return has(triad, p);
        const bool anyStable = std::any_of(c->pitchClasses.begin(), c->pitchClasses.end(), [&](int x) { return has(triad, pcOf(x)); });
        return has(c->pitchClasses, p) && (!anyStable || has(triad, p));
    };
    std::vector<std::size_t> eligible;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        const Note& n = notes[i];
        if (target(n, n.pitch)) continue;
        if (role == TrackRole::Bass && std::any_of(chords.begin(), chords.end(), [&](const ChordEvent& c) { return c.start == n.start; })) continue;
        eligible.push_back(i);
    }
    const auto k = static_cast<std::size_t>(std::lround(0.5 * 2.0 * std::abs(d) * double(eligible.size())));
    if (k == 0) return;
    rng.shuffle(eligible);
    const int lo = std::max(0, low), hi = std::min(127, high);
    const int maxStep = d > 0 ? 2 : 5;  // a step to a tension tone; up to a fourth to a stable tone
    for (std::size_t m = 0; m < k && m < eligible.size(); ++m) {
        Note& n = notes[eligible[m]];
        const int pref = rng.chance(0.5) ? 1 : -1;
        bool done = false;
        for (int step = 1; step <= maxStep && !done; ++step)
            for (int s : {pref, -pref}) {
                const int q = n.pitch + s * step;
                if (q < lo || q > hi || !target(n, q) || takenAt(notes, n, q)) continue;
                n.pitch = q;
                done = true;
                break;
            }
    }
}

// MG-673 (R6-013): density and register part of the section tension curve (see tension.h).
void applyTensionShape(std::vector<Note>& notes, double tension, TrackRole role, const Context& ctx, int low, int high, RandomStream rng) {
    if (notes.empty() || !(tension >= 0.0 || tension < 0.0)) return;  // empty, NaN
    if (role == TrackRole::Drums || role == TrackRole::Percussion) return;
    const double d = std::clamp(tension, 0.0, 1.0) - kNeutralTension;
    if (d == 0.0) return;
    const double s = std::abs(d);
    const auto byStart = [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; };
    std::stable_sort(notes.begin(), notes.end(), byStart);
    std::vector<Tick> onsets;
    for (const auto& n : notes)
        if (onsets.empty() || onsets.back() != n.start) onsets.push_back(n.start);
    const auto taken = [&](Tick t, int p, const Note* self) {
        return std::any_of(notes.begin(), notes.end(), [&](const Note& o) { return &o != self && o.start == t && o.pitch == p; });
    };
    // density
    std::vector<Tick> eligible;
    if (d < 0) {
        int prevBar = -1;
        for (Tick t : onsets) {
            const int bar = ctx.timeMap.tickToBar(t).bar;
            const bool firstOfBar = bar != prevBar;
            prevBar = bar;
            if (!firstOfBar && !isStrongBeat(ctx, t)) eligible.push_back(t);
        }
    } else {
        for (Tick t : onsets) {
            Tick shortest = -1;
            for (const auto& n : notes)
                if (n.start == t && (shortest < 0 || n.duration < shortest)) shortest = n.duration;
            const Tick halfBeat = ctx.timeMap.ticksPerBeat(ctx.timeMap.tickToBar(t).bar) / 2;
            if (halfBeat > 0 && shortest >= halfBeat) eligible.push_back(t);
        }
    }
    const auto k = static_cast<std::size_t>(std::lround(s * double(eligible.size())));
    if (k > 0) {
        rng.shuffle(eligible);
        eligible.resize(std::min(k, eligible.size()));
        std::sort(eligible.begin(), eligible.end());
        const auto chosen = [&](Tick t) { return std::binary_search(eligible.begin(), eligible.end(), t); };
        if (d < 0) {
            std::erase_if(notes, [&](const Note& n) { return chosen(n.start); });
        } else {
            std::vector<Note> added;
            for (auto& n : notes) {
                if (!chosen(n.start) || n.duration < 2) continue;
                const Tick half = n.duration / 2;
                Note second = n;
                second.start = n.start + half;
                second.duration = n.duration - half;
                n.duration = half;
                if (!taken(second.start, second.pitch, nullptr) &&
                    std::none_of(added.begin(), added.end(), [&](const Note& o) { return o.start == second.start && o.pitch == second.pitch; }))
                    added.push_back(second);
            }
            notes.insert(notes.end(), added.begin(), added.end());
            std::stable_sort(notes.begin(), notes.end(), byStart);
        }
    }
    // register
    const int lo = std::max(0, low), hi = std::min(127, high), oct = d > 0 ? 12 : -12;
    std::vector<std::size_t> movable;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        const int q = notes[i].pitch + oct;
        if (q >= lo && q <= hi) movable.push_back(i);
    }
    const auto m = static_cast<std::size_t>(std::lround(s * double(notes.size())));
    rng.shuffle(movable);
    std::size_t moved = 0;
    for (std::size_t i : movable) {
        if (moved >= m) break;
        Note& n = notes[i];
        const int q = n.pitch + oct;
        if (taken(n.start, q, &n)) continue;
        n.pitch = q;
        ++moved;
    }
    std::stable_sort(notes.begin(), notes.end(), byStart);
}

}  // namespace mg::gen
