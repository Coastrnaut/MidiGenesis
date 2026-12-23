#pragma once
// MG-2710 (extends MG-753): the two-mode cadence audition. One row per phrase end of either mode (a finding or a
// tick-level not-applicable entry), sorted by tick: the realised and chord-map subtypes, whether they agree, the source
// of a disagreement, the labeller coverage of the realised spans and whether each cadence closes. Computed from the two
// mode reports only; it reads no note. Pure, Qt-free, no I/O. Contract:
// specs/2710-mg-2710-extends-mg-753-located-harmony-and-cadence-checkers/data-model.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/theory/checkers_harmony.h"

namespace mg::theory {

inline constexpr const char* kCadenceAuditionSchema = "mg.theory.cadence_audition/1";

struct CadenceAuditionRow {
    Tick tick = 0;
    int bar = 1;        // 1-based
    double beat = 1.0;  // 1-based
    std::optional<std::string> realised, chordMap;  // subtype, none when the mode has no finding there
    bool agree = false;                             // both modes have a finding with the same subtype
    // none | realised_unlabelled | realised_low_coverage | realised_unknown | key_differs | no_chord_map |
    // not_applicable | classification, checked in that order
    std::string ambiguitySource = "none";
    std::optional<double> coveragePenultimate, coverageFinal;  // of the realised finding's spans
    std::optional<std::string> closureRealised, closureChordMap;  // closed | open | none
    std::optional<std::string> notApplicableReason;  // the other mode's reason when only one mode has a finding
};

struct CadenceAudition {
    double coverageFloor = 0.0;  // the realised report's
    std::vector<CadenceAuditionRow> rows;
};

// closed for PAC, IAC and PC; open for HC and DC; none for none.
std::string cadenceClosure(const std::string& subtype);
// `c` places a row that only a not-applicable entry names (bar and beat of its tick).
CadenceAudition auditionCadences(const CadenceResult& r, const Composition& c);
Json toJson(const CadenceAudition& a);  // schema kCadenceAuditionSchema; coverage rounded to 6 decimals

}  // namespace mg::theory
