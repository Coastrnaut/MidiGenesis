#pragma once
// MG-3027: the melody phrases exactly as the phrase-length metric splits them, with start, end, real duration and the
// rest before each, and the section ends where a cadence closes a phrase with or without a rest.
// Contract: specs/3027-mg-3027-cap-evaluation-metrics-phrase-boundary-screen-eng/contracts/phrase-report.md.
// Read-only; no metric changes. Part of mg_core: no Qt, no I/O.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

struct PhraseRow {
    int index = 0;  // 1-based
    Tick start = 0, end = 0;
    std::string startText, endText;  // "bar:beat", 1-based
    double quarters = 0;
    std::optional<double> restBefore;  // quarters; none for the first
    int notes = 0;
};

struct PhraseBoundaryRow {
    std::string section;
    int bar = 1;  // 1-based boundary bar
    std::string kind, label, reason;
    bool cadence = false;  // PAC, IAC, HC, PC or DC
    std::string join;      // rest, no_rest, song_end or none (no melody)
    int phrase = 0;        // the phrase holding the boundary when join is no_rest
};

struct PhraseBoundaryReport {
    std::string source;  // lead, theme, fallback or none
    std::string note;    // "no melody" when there are no phrases
    std::vector<PhraseRow> phrases;
    std::vector<PhraseBoundaryRow> boundaries;
};

PhraseBoundaryReport phraseBoundaryReport(const Composition& song);
Json phraseBoundaryJson(const PhraseBoundaryReport& report);  // schema mg.phrase_boundaries/1

}  // namespace mg::analysis
