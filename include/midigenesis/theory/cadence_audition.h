#pragma once
// MG-2710 (extends MG-753): the two cadence readings of a song lined up. One row per phrase end of either mode (a finding or a
// not-applicable entry with a tick), sorted by tick: both subtypes, whether they agree, why they do not, the labeller coverage of
// the realised spans and whether each cadence ends on the tonic. Read from the two mode reports; of the song it uses only the
// declared key and the bars. Pure, Qt-free, no I/O. Contract:
// specs/2710-mg-2710-extends-mg-753-located-harmony-and-cadence-checkers/data-model.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/theory/checkers_harmony.h"

namespace mg::theory {

inline constexpr const char* kCadenceAuditionSchema = "mg.theory.cadence_audition/1";
// What `closure` means here: the harmony ends on the tonic. The section-end panel uses "closing" for something else.
inline constexpr const char* kCadenceClosureRule = "tonic/1";

struct CadenceAuditionRow {
    Tick tick = 0;
    int bar = 1;                                    // 1-based
    double beat = 1.0;                              // 1-based
    std::optional<std::string> realised, chordMap;  // subtype; none when the mode has no finding there
    std::optional<bool> agree;                      // none unless both modes have a finding
    // none (they agree), else the first that holds: realised_unlabelled | realised_low_coverage | realised_unknown |
    // key_differs | no_chord_map | not_applicable | classification
    std::string ambiguitySource = "none";
    std::optional<double> coveragePenultimate, coverageFinal;     // of the realised finding's spans
    std::optional<std::string> closureRealised, closureChordMap;  // closed | open | none
    std::optional<std::string> notApplicableReason;               // of the mode without a finding, the realised one first
};

struct CadenceAudition {
    double coverageFloor = 0.0;  // the realised report's
    std::vector<CadenceAuditionRow> rows;
};

// closed for PAC, IAC and PC (the harmony ends on the tonic); open for HC and DC; none for none.
std::string cadenceClosure(const std::string& subtype);
CadenceAudition auditionCadences(const CadenceResult& r, const Composition& c);
Json toJson(const CadenceAudition& a);

}  // namespace mg::theory
