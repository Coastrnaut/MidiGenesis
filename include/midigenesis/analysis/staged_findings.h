#pragma once
// MG-3316 (DRAFT-03b, amends MG-1054 by addition): key, tempo and metre findings staged as parse or realisation.
// The brief, the plan header and the realised song are compared separately: brief against plan gives parse-stage
// findings (at the plan header); MG-1054's actual-event checks, run with the plan header as the request, give the
// realisation-stage findings. An unstated value whose plan default matches the song is a "coincidental default",
// never "honoured". MG-1054's findings and output are unchanged. Read-only, offline, Qt-free.
// Contract: specs/3316-mg-3316-full-review-group-draft-03b/contracts/staged-findings.md.
#include <string>
#include <vector>

#include "midigenesis/analysis/findings.h"

namespace mg::analysis {

enum class FindingStage { Parse, Realisation };

struct StagedFinding {
    std::string property;  // key | tempo | metre
    FindingStage stage = FindingStage::Parse;
    std::string expected;  // parse: the value asked; realisation: the value planned
    std::string actual;    // parse: the value planned; realisation: the value realised
    std::string location;  // "plan header" or MG-1054's location text
    std::string evidence;  // brief | notes | event_map | default
};

struct PropertyVerdict {
    std::string property;                 // key | tempo | metre
    std::string label;                    // honoured | coincidental default | unknown | mismatched | not estimable
    std::string asked, planned, realised; // value texts; empty when not known
    std::vector<StagedFinding> findings;  // parse before realisation
    std::string text() const;             // one line, see the contract
};

// The brief's request and the plan header (only key, tempo and metre are read from either), against the song.
std::vector<PropertyVerdict> stagedFindings(const FindingRequest& brief, const FindingRequest& planHeader, const Composition& c);

}  // namespace mg::analysis
