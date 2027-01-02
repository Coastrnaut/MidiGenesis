#pragma once
// MG-2269: the brief's chord progression compared, bar by bar from bar 1, with the chords the plan places (advisory notes
// only; `midigenesis mgl validate PLAN --brief BRIEF`). Qt-free; the plan's declarations and harmony only, no notes generated.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

// The triad class used for the comparison: "major", "minor", "diminished", "augmented", "suspended", "power" (a root and
// fifth only, which matches major or minor) or "" when the intervals are none of these.
std::string triadClass(const std::vector<int>& intervals);

// progression: the roman numerals of the brief, bar 1 onwards (empty = the brief states none). key: the brief's key. No progression, or a progression without a key: one note mgl.sem.brief_no_progression saying which is
// "not stated"; a plan without chords gets one note of that code too. Otherwise one note mgl.sem.brief_progression_bar per bar whose chord differs in root pitch class or triad
// class (bass notes and added tones ignored; the first chord of the bar counts) or that has no chord, at most 32 then one
// count note; a numeral that does not read gets a note, and so do, together, the bars past the end of the plan. Every diagnostic is a note, so the exit code never changes.
std::vector<Diagnostic> checkProgressionAgainstBrief(const Document& doc, const std::optional<KeySpec>& key,
                                                     const std::vector<std::string>& progression);

}  // namespace mg::mgl
