#pragma once
// MG-756 (R6-014): seam metrics. Six descriptors measured at every section boundary of a song on the realised notes:
// pitch jump, density step, harmonic continuity, cadence at boundary (MG-753 realised-notes cadence checker in the
// MG-736 notes_only key), closing long note and closing tonic. Definitions are frozen in
// docs/lab/engineering/rounds/round6/contracts/seam-metrics.md (freeze record seam-metrics.frozen.json); the
// boundary-aware engines (MG-760, MG-766) never call these functions (governance.r6_seam_contract_frozen).
// Registry family `seam` (descriptors, cards unchecked). Qt-free, no I/O, deterministic.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kSeamReportSchema = "mg.seam_report/1";

// The six ids in registry order.
const std::vector<std::string>& seamMetricIds();

struct SeamBoundary {
    int index = 0;
    Tick tick = 0;
    int bar = 1;  // 1-based
    std::string sectionBefore, sectionAfter;
    std::map<std::string, double> values;        // defined metrics only
    std::map<std::string, std::string> unknown;  // every other id -> reason
    std::string cadenceSubtype;                  // PAC, IAC, HC, PC, DC, none; "" when unknown
};

struct SeamSongValue {
    double raw = 0.0;
    double value = 0.0;  // normalised 0..1
    int defined = 0;
    bool unknown = true;
    std::string reason;  // no_boundary | no_defined_boundary | ""
};

struct SeamReport {
    std::vector<SeamBoundary> boundaries;
    std::map<std::string, SeamSongValue> song;  // all six ids
    std::optional<KeySignature> key;            // MG-736 notes_only key used by the cadence checker
    std::string cadenceScope;
    std::vector<std::string> cadenceScopeFlags;
};

SeamReport seamReport(const Composition& c);
// Canonical JSON (sorted keys), schema mg.seam_report/1.
Json seamReportToJson(const SeamReport& r);

}  // namespace mg::analysis
