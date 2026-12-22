#pragma once
// MG-1966 (contract specs/1966-mg-1966-mgl-plan-and-diagnostics-system-guard-part-1-of-2/contracts/phrase-ends.md): the
// phrase-end report of a compiled plan. A report only: never a pass rule, a score or a metric. Part of mg_core: no Qt.
//
// Planned phrase ends: on each track whose section material is a PHRASE (the section override's THEME first, then the
// track's own THEME over its sections), the phrase repeats from the section start and each repetition end inside the
// section is a phrase end; a section that no track plays a PHRASE in contributes its own end, on each track.
// long_note: the last note on the track starting before the boundary lasts at least 1.25 beats (beat = the metre's
// denominator note) and the next note, starting at or after the boundary, is shorter, or there is none.
// arrival: the chord sounding at the boundary has the key's tonic as root, or the chord before it has the dominant root
// and the chord at it the tonic root (V-I).
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"

namespace mg::mgl {

inline constexpr const char* kPhraseEndsSchema = "mg.phrase_ends/1";
inline constexpr double kPhraseLongNoteBeats = 1.25;  // the ledger's value; no corpus fit is claimed

struct PhraseFlag {
    bool value = false;
    std::string reason;
};

struct PhraseEnd {
    std::string section;
    int bar = 1;           // from 1
    std::string beat;      // from 1, a fraction as text when the boundary is inside a beat ("5/2")
    std::string track;
    std::string phrase;    // empty for a section end
    PhraseFlag longNote, arrival;
    Tick tick = 0;         // the boundary
};

// Ordered by tick, then track name.
std::vector<PhraseEnd> phraseEnds(const Document& doc, const Composition& song);
// One line per end: "<section> bar <b> beat <x> <track>: long_note yes|no (<reason>); arrival yes|no (<reason>)".
std::string phraseEndsText(const std::vector<PhraseEnd>& ends);
// {"schema":"mg.phrase_ends/1","ends":[...],"sources":[...]}
Json phraseEndsJson(const std::vector<PhraseEnd>& ends);

}  // namespace mg::mgl
