// MG-3380: classes of non-chord tones. See include/midigenesis/analysis/non_chord_class.h.
#include "midigenesis/analysis/non_chord_class.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <set>

#include "chord_fit_rules.h"
#include "metric_families.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

bool isStep(int interval) { return std::abs(interval) == 1 || std::abs(interval) == 2; }
bool isLeap(int interval) { return std::abs(interval) > 2; }

std::set<int> pitchClassesOf(const ChordEvent& ch) {
    std::set<int> out;
    for (const int p : ch.pitchClasses) out.insert(theory::pc(p));
    return out;
}

// One track's notes with what stands before and after each of them.
class Line {
public:
    Line(const Composition& c, const Track& t, const HarmonicSettings& s)
        : song_(c), notes_(t.notes), tensions_(s.tensions), chords_(detail::chordsByStart(c)) {
        for (std::size_t i = 0; i < notes_.size(); ++i)
            if (notes_[i].duration > 0) order_.push_back(i);
        std::stable_sort(order_.begin(), order_.end(), [&](std::size_t a, std::size_t b) {
            return notes_[a].start != notes_[b].start ? notes_[a].start < notes_[b].start : notes_[a].pitch < notes_[b].pitch;
        });
    }

    // The last note that starts before `n` does, the first that starts after it; of several at once the lowest.
    const Note* before(const Note& n) const {
        auto it = std::partition_point(order_.begin(), order_.end(), [&](std::size_t i) { return notes_[i].start < n.start; });
        if (it == order_.begin()) return nullptr;
        const Tick start = notes_[*std::prev(it)].start;
        return &notes_[*std::partition_point(order_.begin(), it, [&](std::size_t i) { return notes_[i].start < start; })];
    }
    const Note* after(const Note& n) const {
        const auto it = std::partition_point(order_.begin(), order_.end(), [&](std::size_t i) { return notes_[i].start <= n.start; });
        return it == order_.end() ? nullptr : &notes_[*it];
    }

    // Whether a note is a tone of the chord that sounds where the note starts.
    bool fitsAtOnset(const Note& n) const {
        const ChordEvent* ch = detail::chordAtTick(chords_, n.start);
        return ch && detail::isChordTone(*ch, tensions_, n.pitch);
    }
    bool strong(const Note& n) const { return detail::onStrongBeat(song_.timeMap, n.start); }
    std::size_t indexOf(const Note* n) const { return static_cast<std::size_t>(n - notes_.data()); }

private:
    const Composition& song_;
    const std::vector<Note>& notes_;
    const std::vector<int>& tensions_;
    std::vector<const ChordEvent*> chords_;
    std::vector<std::size_t> order_;  // sounding notes by start, then pitch
};

NonChordPart unexplained() {
    return {NonChordClass::Unexplained, "not a chord tone and not approached or left as a passing, neighbour, suspended or leaning note", {}};
}

// A part that begins at a chord change inside its note.
NonChordPart classifyHeld(const Line& line, const Note& n, const ChordFitSegment& seg, const ChordFitSegment& earlier) {
    const Note* next = line.after(n);
    const bool prepared = earlier.end == seg.start && earlier.chord && earlier.chordTone;
    if (!prepared || !next || next->start < seg.start || !isStep(next->pitch - n.pitch) || !line.fitsAtOnset(*next)) return unexplained();
    return {NonChordClass::Suspension,
            std::string("held from the previous chord, where it was a chord tone, and resolves by step ") + (next->pitch < n.pitch ? "down" : "up"),
            line.indexOf(next)};
}

// A part that begins with its note.
NonChordPart classifyStruck(const Line& line, const Note& n) {
    const Note* previous = line.before(n);
    const Note* next = line.after(n);
    if (!previous || !next) return unexplained();
    const int in = n.pitch - previous->pitch, out = next->pitch - n.pitch;
    const bool strong = line.strong(n);
    if (isStep(in) && isStep(out) && line.fitsAtOnset(*previous) && line.fitsAtOnset(*next)) {
        const std::string accent = strong ? "accented, " : "";
        if ((in > 0) == (out > 0)) return {NonChordClass::Passing, accent + "approached and left by step in one direction between chord tones", {}};
        if (previous->pitch == next->pitch) return {NonChordClass::Neighbour, accent + "steps away and back to the same chord tone", {}};
    }
    if (strong && isLeap(in) && isStep(out) && (in > 0) != (out > 0) && line.fitsAtOnset(*next))
        return {NonChordClass::Appoggiatura, "approached by leap on a strong beat and resolved by step the other way", line.indexOf(next)};
    return unexplained();
}

}  // namespace

const char* nonChordClassName(NonChordClass c) {
    switch (c) {
        case NonChordClass::Suspension: return "suspension";
        case NonChordClass::Passing: return "passing";
        case NonChordClass::Neighbour: return "neighbour";
        case NonChordClass::Appoggiatura: return "appoggiatura";
        case NonChordClass::Unexplained: break;
    }
    return "unexplained";
}

std::vector<std::optional<NonChordPart>> classifyNonChordParts(const Composition& c, const TrackSegments& t, const HarmonicSettings& s) {
    const Track& track = c.tracks[t.trackIndex];
    const Line line(c, track, s);
    std::vector<std::optional<NonChordPart>> out(t.segments.size());
    for (std::size_t i = 0; i < t.segments.size(); ++i) {
        const ChordFitSegment& seg = t.segments[i];
        if (!seg.chord || seg.chordTone) continue;
        const Note& n = track.notes[seg.note];
        const bool held = i > 0 && t.segments[i - 1].note == seg.note;
        if (!held) {
            out[i] = classifyStruck(line, n);
            continue;
        }
        const ChordFitSegment& earlier = t.segments[i - 1];
        // The same chord written again is no change of harmony: the part stays what it was.
        const bool sameHarmony = earlier.chord && pitchClassesOf(c.chords[*earlier.chord]) == pitchClassesOf(c.chords[*seg.chord]);
        out[i] = sameHarmony && out[i - 1] ? out[i - 1] : classifyHeld(line, n, seg, earlier);
    }
    return out;
}

}  // namespace mg::analysis
