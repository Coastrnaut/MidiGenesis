#pragma once
// MG-3676: the versioned note matcher mg.match/1. Three modes, each at version 1 defined as the behaviour that existed
// before it was named, so naming a matcher changes no pair and no verdict:
//   identity          exact event ids only (track name, onset, pitch, occurrence);
//   edit-2tick        pairEvents with tolerance 2 (exact, register, pitch, onset moved 1..2 ticks; unique only);
//   hook-legacy-ppq8  the hook survival matcher (top line, first note within +-PPQ/8 of each hook tick).
// After an event mode pairs, the notes left are grouped per track by onset (onsets within the mode's tolerance join one
// group); a group with notes on both sides is listed, `ambiguous` when a side has more than one note. Grouped notes
// stay unresolved: never paired, never counted as unchanged. Qt-free, network-free, deterministic.
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/midi/note_events.h"

namespace mg::midi {

inline constexpr const char* kMatchSchema = "mg.match/1";

enum class MatchMode { Identity, Edit2Tick, HookLegacyPpq8 };

struct Matcher {
    MatchMode mode = MatchMode::Edit2Tick;
    int version = 1;
    Tick tolerance = 2;          // event modes: onset tolerance in ticks (identity 0)
    bool toleranceOverride = false;  // edit-2tick run with a tolerance other than 2 (events pair --tolerance)
};

// "identity", "edit-2tick" or "hook-legacy-ppq8" at version 1; anything else is refused (code match.mode).
Result<Matcher> matcherOf(std::string_view mode, int version = 1);
std::string modeName(MatchMode mode);
// {"schema":"mg.match/1","mode":...,"version":1,"tolerance_ticks":N[,"tolerance_override":true]} or, for the hook
// mode, {"schema","mode","version","window":"ppq/8"}.
Json describe(const Matcher& m);

struct MatchGroup {
    std::string track;
    Tick firstOnset = 0, lastOnset = 0;
    std::vector<std::size_t> a, b;  // indices into the two event lists, in list order
    bool ambiguous = false;         // more than one note on a side
};
struct Matching {
    EventPairing pairing;            // pairs and unresolved notes (grouped notes are among the unresolved)
    std::vector<MatchGroup> groups;  // sorted by track name, then first onset
    std::size_t ambiguousA = 0, ambiguousB = 0;
};

// Event modes only (identity, edit-2tick); the hook mode has no event pairing.
Matching matchEvents(const std::vector<NoteEvent>& a, const std::vector<NoteEvent>& b, const Matcher& m);

// hook-legacy-ppq8 version 1: the review scripts' hook_survival on the final MIDI against a frozen hook map
// (id, status, lead_track, o_midi_sha256, occurrences[{ticks, keys, bar, beat}], hook_intervals, reason). Returns the
// same fields (id, status, lead_track, occurrences, exact, transposed, lost, lost_at = first five, survival, label,
// reason when not measured) plus lost_lines (every lost line) and matcher. Error code match.hook for unreadable MIDI.
Result<Json> hookSurvival(const Json& hookmap, const std::vector<std::uint8_t>& midi, std::string_view oMidiSha256);

}  // namespace mg::midi
