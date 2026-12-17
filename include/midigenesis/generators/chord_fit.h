#pragma once
// MG-3646: chord-aware generator output for splices. Qt-free, no I/O.
// A chord plan (one chord per bar) is given, built from the key's own triads, read from a chart or estimated from the
// notes of other lanes. fitNotes then moves every strong-beat note (isStrongBeat) that is not a tone of its bar's chord
// to the nearest chord pitch, and every other note that is not in the key's scale to the nearest scale pitch. Ties go
// downward; a note never lands on a pitch that already starts at the same tick; timing, length, velocity and the note
// count never change. Deterministic: no random draws.
// Contract: specs/3646-mg-3646-chord-aware-generator-splices/contracts/cli.md
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/generators.h"

namespace mg::gen {

inline constexpr const char* kFitReportSchema = "mg.fit.report/1";
inline constexpr int kFitPlanLimit = 64;

// "PLAN": comma-separated roman numerals in `key` or chord symbols. Each entry becomes one bar; the list is cycled over
// `bars` bars from `startBar`. Errors: fit.plan_empty (no entry, or an empty one), fit.plan_chord (an entry that is
// neither), fit.plan_long (more than kFitPlanLimit entries).
Result<std::vector<ChordEvent>> parseChordPlan(const std::string& plan, const KeySignature& key, const TimeMap& tm,
                                               int startBar, int bars);
// The key's triads on scale degrees 1, 6, 3 and 7 (the catalogue practice context's shape), cycled per bar.
std::vector<ChordEvent> diatonicPlan(const KeySignature& key, const TimeMap& tm, int startBar, int bars);
// One triad per bar of [firstBar, firstBar + bars) of `score`: the duration-weighted pitch classes sounding in the bar
// on pitched tracks (channel 9 and `excluded` left out), scored against the 36 major, minor and diminished triads by
// the weight of their tones. Ties: every tone in the key first, then lower root, then major, minor, diminished. A bar
// with nothing sounding repeats the previous chord (the first: the key's tonic triad). The events start at bar 0 of
// `out` (the caller's time map), not at the song's bar.
std::vector<ChordEvent> estimateBarChords(const Composition& score, int firstBar, int bars, const std::set<std::size_t>& excluded,
                                          const KeySignature& key, const TimeMap& out);
// The chords of `chords` that start inside [begin, end), moved by -begin ticks (a section's declared chords).
std::vector<ChordEvent> chordsInside(const std::vector<ChordEvent>& chords, Tick begin, Tick end);
// Repeats `plan` (in bar order, one chord per bar) over `bars` bars of `tm` from bar 0.
std::vector<ChordEvent> cyclePlan(const std::vector<ChordEvent>& plan, const TimeMap& tm, int bars);

struct FitMove {
    std::string track;
    std::size_t index = 0;  // position in the track's output, 0-based
    Tick start = 0;
    int from = 0, to = 0;
    std::string rule;       // "chord" | "key"
};
struct FitTrack {
    std::string track;
    bool fitted = true;     // false for percussion (never fitted)
    int notes = 0, strong = 0, moved = 0;
};

// Fits the notes in place (see the file comment). `ctx` gives the key, the chords and the time map.
FitTrack fitNotes(std::vector<Note>& notes, const Context& ctx, const std::string& track, std::vector<FitMove>& moves);

std::string planText(const std::vector<ChordEvent>& plan);  // "Am,Dm,Em,Am" (one symbol per bar)
std::string keyText(const KeySignature& key);              // "A:minor"
// mg.fit.report/1: key {tonic_pc, scale, source}, plan [{bar, symbol, roman, root, pitch_classes, source}], tracks,
// moves, parent (null when none).
Json fitReportJson(const KeySignature& key, const std::string& keySource, const std::vector<ChordEvent>& plan,
                   const std::string& planSource, const TimeMap& tm, const std::vector<FitTrack>& tracks,
                   const std::vector<FitMove>& moves, const Json& parent);

}  // namespace mg::gen
