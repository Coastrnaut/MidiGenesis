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

// Schema 2 (red-team fixes, deviation 1 of seam-metrics.frozen.json): cadence counts PAC, IAC and HC only; the report
// states the cadence theory version and the scored notes (per-track note identity and note-list sha256, M4).
inline constexpr const char* kSeamReportSchema = "mg.seam_report/2";
// The cadence theory the realised-notes checker implements (MG-753 on the MG-725 frozen theory definitions, v1).
inline constexpr const char* kSeamCadenceTheory = "v1";

// True for the subtypes that count 1 in seam.cadence_at_boundary: PAC, IAC and HC (authentic or half cadence, the
// E17 text). PC, DC and none count 0.
bool seamCadenceCounts(const std::string& subtype);

// The six ids in registry order.
const std::vector<std::string>& seamMetricIds();

struct SeamBoundary {
    int index = 0;
    Tick tick = 0;
    int bar = 1;  // 1-based
    std::string sectionBefore, sectionAfter;
    std::map<std::string, double> values;        // defined metrics only
    std::map<std::string, std::string> unknown;  // every other id -> reason
    std::string cadenceSubtype;                  // PAC, IAC, HC, PC, DC, none; "" when unknown (E17 reads this)
};

struct SeamSongValue {
    double raw = 0.0;
    double value = 0.0;  // normalised 0..1
    int defined = 0;
    bool unknown = true;
    std::string reason;  // no_boundary | no_defined_boundary | ""
};

// The notes one track contributed to the report, in onset order (stable): identity = sha256 of the pitch sequence
// (ignores onset, duration and velocity, so a humanised and an unhumanised realisation of the same plan agree);
// notes = sha256 of the "start:duration:pitch:velocity" lines (the exact scored note list).
struct SeamScoredTrack {
    int index = 0;
    std::string name;
    int notes = 0;
    std::string identitySha256;
    std::string notesSha256;
};

struct SeamReport {
    std::vector<SeamBoundary> boundaries;
    std::map<std::string, SeamSongValue> song;  // all six ids
    std::optional<KeySignature> key;            // MG-736 notes_only key used by the cadence checker
    std::string cadenceScope;
    std::vector<std::string> cadenceScopeFlags;
    std::vector<SeamScoredTrack> scoredTracks;
    std::string scoredIdentitySha256;  // sha256 of the per-track identity hashes, in track order
    std::string scoredNotesSha256;     // sha256 of the per-track note-list hashes, in track order
};

SeamReport seamReport(const Composition& c);
// Canonical JSON (sorted keys), schema mg.seam_report/2.
Json seamReportToJson(const SeamReport& r);

}  // namespace mg::analysis
