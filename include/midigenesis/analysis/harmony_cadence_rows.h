#pragma once
// MG-2362 (extends MG-188): the cadence rows that `harmony.apply` returns for a revision of one plan harmony. For each
// plan section whose harmony is the revised one (song order, at most kMaxHarmonyCadenceRows): the planned cadence (the
// roman numerals of the last two chord events starting in the section, MG-188's classifyCadence), the cadence the
// ensemble plays (the MG-1985 section-cadence reading of all pitched parts), whether they agree, the section harmony's
// declared CADENCE goal (the last one) and whether the plan meets it, before and after. Descriptive, not a quality
// judgement; the frozen MG-753 checkers are not used. Contract:
// specs/2362-mg-2362-extends-mg-188-harmony-tools/contracts/harmony-apply-cadence.md. Qt-free, offline, deterministic.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/transaction.h"

namespace mg::analysis {

inline constexpr std::size_t kMaxHarmonyCadenceRows = 64;
inline constexpr const char* kHarmonyCadenceNote =
    "cadence readings are descriptive (planned: chord numerals; ensemble: all pitched parts together), not a quality judgement";
inline constexpr const char* kNotesUnchangedNote = "notes unchanged: regenerate to hear the revision";

struct HarmonyCadenceSide {
    std::string planned = "none";   // authentic | half | plagal | deceptive | none
    std::string ensemble = "unknown";  // PAC | IAC | HC | DC | PC | none | unknown
    std::string reason;             // no_change | silent | unlabelled | no_key | "" (JSON null)
    bool agrees = false;
    std::optional<bool> goalMet;    // null without a goal
};

struct HarmonyCadenceRow {
    std::string section;
    int lastBar = 1;  // 1-based
    HarmonyCadenceSide before, after;
    std::optional<std::string> goal;  // the last CADENCE goal of the harmony
    bool notesChanged = false;
    std::optional<std::string> note;  // kNotesUnchangedNote when the notes did not change
};

struct HarmonyCadenceRows {
    std::vector<HarmonyCadenceRow> rows;
    bool truncated = false;
};

HarmonyCadenceRows harmonyCadenceRows(const mgl::Project& before, const mgl::Project& after, const std::string& harmony);
// JSON array of the rows (data-model.md field names).
Json harmonyCadenceRowsJson(const HarmonyCadenceRows& r);
// True when the ensemble subtype names the planned cadence: PAC/IAC authentic, HC half, PC plagal, DC deceptive,
// none none; unknown never agrees.
bool ensembleAgrees(const std::string& planned, const std::string& ensemble);

}  // namespace mg::analysis
