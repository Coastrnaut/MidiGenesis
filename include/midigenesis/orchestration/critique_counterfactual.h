#pragma once
// MG-748 (R6-161): counterfactual planted-fault critique harness. Plants each requested critique fault class and size
// (analysis/critique_faults.h), runs the arms on the faulted and the original song, and scores per pair whether the
// fault was mentioned at its place, whether the mention persisted after the fix (the original song), the exact
// random-locator baseline and whether the arm pointed away. The fault-to-metric mapping table is frozen by sha256
// (tests/r6/critique/counterfactual/mapping.json, embedded byte-identically); any other table is refused before any arm
// runs. Construct: support and sensitivity of located findings to planted faults; not musical judgement. Offline,
// 0 USD; the mock arm is a pipeline check labelled `mock`, never a model result. Qt-free.
// Design: specs/748-mg-748-counterfactual-planted-fault-critique-harness/plan.md D3-D7.
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::orch {

inline constexpr const char* kCounterfactualSchema = "mg.critique.counterfactual/1";

// The frozen mapping table text (exact bytes of tests/r6/critique/counterfactual/mapping.json) and its sha256.
const std::string& frozenCritiqueMappingText();
const char* frozenCritiqueMappingSha256();

struct GuardBand {
    std::string fact;
    bool hasMin = false, hasMax = false;
    double min = 0.0, max = 0.0;
};

struct CritiqueMapping {
    std::string sha256;
    std::map<std::string, std::vector<std::string>> metrics;     // class -> expected metric ids
    std::map<std::string, std::vector<std::string>> guardFacts;  // class -> guard-fact names
    std::vector<GuardBand> bands;
};

// Checks the hash first (counterfactual.mapping_changed), then the shape and that every metric id is registered
// (counterfactual.mapping_invalid).
Result<CritiqueMapping> loadCritiqueMapping(const std::string& text);

// One located finding: metric (or guard fact), first bar (1-based), bars, track index (-1 = all tracks).
struct CfFinding {
    std::string metric;
    int bar = 1;
    int bars = 1;
    int trackIndex = -1;
};

struct CfPlace {
    int trackIndex = -1;
    int bar = 1, barLast = 1;  // 1-based inclusive
};

struct CfScore {
    bool mentioned = false;
    bool persisted = false;
    double baseline = 0.0;  // rounded to 6 decimals
    int findingsCounted = 0;
    bool pointsAway = false;
};

// Pure scorer (plan D6).
CfScore scorePair(int songBars, const CfPlace& place, const std::vector<std::string>& family, const std::vector<CfFinding>& faulted,
                  const std::vector<CfFinding>& original);

// critic@0.10, critic@0.15, critic@0.25, guard, diagnose, mock.
const std::vector<std::string>& counterfactualArms();

// Findings of one arm on one song (exposed for tests). Unknown arm: empty.
std::vector<CfFinding> armFindings(const std::string& arm, const Composition& song, const CritiqueMapping& mapping,
                                   const std::string& faultClass);

struct CounterfactualOptions {
    std::string songId = "song";
    std::uint64_t seed = 0;
    std::vector<std::string> classes;  // empty = all, frozen order
    std::vector<int> sizes;            // empty = all
    std::vector<std::string> arms;     // empty = all
};

// Errors: counterfactual.mapping_changed, counterfactual.mapping_invalid, counterfactual.unknown_class,
// counterfactual.unknown_size, counterfactual.unknown_arm.
Result<Json> runCounterfactual(const Composition& song, const std::string& mappingText, const CounterfactualOptions& options);

}  // namespace mg::orch
