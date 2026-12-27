#pragma once
// MG-3380: why a note is not a tone of its chord. Each part of a note that MG-3375 judges as no chord tone gets one of the
// common-practice classes, by how the note is approached and left in its own track, or "unexplained". Descriptive: only an
// unexplained part is flagged, and nothing here changes a share or a verdict. In a track that plays chords "previous" and
// "next" are single notes of a chord, so the classes say little there. Rules: FR-002 of
// specs/3380-mg-3380-full-review-group-draft-10b/spec.md. Qt-free.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/chord_fit_span.h"

namespace mg::analysis {

enum class NonChordClass { Suspension, Passing, Neighbour, Appoggiatura, Unexplained };

inline constexpr NonChordClass kNonChordClasses[] = {NonChordClass::Suspension, NonChordClass::Passing, NonChordClass::Neighbour,
                                                     NonChordClass::Appoggiatura, NonChordClass::Unexplained};

const char* nonChordClassName(NonChordClass c);  // suspension | passing | neighbour | appoggiatura | unexplained

struct NonChordPart {
    NonChordClass kind = NonChordClass::Unexplained;
    std::string reason;                     // one plain sentence
    std::optional<std::size_t> resolvesTo;  // index in the track's stored notes; suspension and appoggiatura only
};

// One entry per segment of `t` (made by spanChordFitSegments from the same score and settings): a class for a part under a
// chord that is no chord tone, nothing for a chord tone or a part without a chord.
std::vector<std::optional<NonChordPart>> classifyNonChordParts(const Composition& c, const TrackSegments& t, const HarmonicSettings& s);

}  // namespace mg::analysis
