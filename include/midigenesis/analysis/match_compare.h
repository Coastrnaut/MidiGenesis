#pragma once
// MG-3676: two event matchers side by side on one step (mg.match.compare/1 rows). Reports, never replaces: the numbers
// a verdict reads from the event pairing under each matcher, and the names of the fields that differ. Qt-free.
#include <vector>

#include "midigenesis/analysis/must_sound.h"
#include "midigenesis/core/json.h"
#include "midigenesis/midi/match.h"
#include "midigenesis/midi/note_events.h"

namespace mg::analysis::match {

inline constexpr const char* kCompareSchema = "mg.match.compare/1";

// {pairs, unresolved_a, unresolved_b, ambiguous, changed_gross[, silent_new, unknown_new, unresolved_new]} for the
// parent (a) against the final file (b). changed_gross = pairs that are not exact or changed velocity or length, plus
// every unresolved note on both sides (the coverage receipt's gross count). With a key map, decision 140 against the
// parent and, when given, O, paired by the same matcher.
Json stepNumbers(const std::vector<midi::NoteEvent>& finalEvents, const std::vector<midi::NoteEvent>& parentEvents,
                 const std::vector<midi::NoteEvent>* originalEvents, const sound::Keymap* keymap, const midi::Matcher& m);

// {old, new, changed: [field names that differ, sorted]}.
Json compareStep(const std::vector<midi::NoteEvent>& finalEvents, const std::vector<midi::NoteEvent>& parentEvents,
                 const std::vector<midi::NoteEvent>* originalEvents, const sound::Keymap* keymap,
                 const midi::Matcher& oldMatcher, const midi::Matcher& newMatcher);

}  // namespace mg::analysis::match
