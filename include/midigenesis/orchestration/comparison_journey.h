#pragma once
// Comparison journey fingerprint (MG-511). Contract: specs/511-mg-511-comparison-journey/contracts/comparison-journey.md.
// The oracle of the comparison phase gate: everything the person's comparison work leaves in a song, captured from
// stored records only, so a capture before closing a song can be compared with a capture after reopening it (also
// read-only). Covers the exact stored bytes of every candidate of a task (MG-363 record blob, patch blob, candidate
// version envelope, verified), every decision row, every branch, main's token, the person's annotations (MG-503, all
// versions), preference choices and resets (MG-504), revision requests (MG-505), rejections (MG-509), alternative
// origins (MG-507), listed view preferences (MG-404) and the session's provider attempts (must stay zero). Reads only.
// Part of mg_core: no Qt, no network.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

struct JourneyFingerprint {
    std::map<std::string, std::string> candidates;   // record hash -> "record=<sha256>|patch=<sha256>|version=<hash>|verified"
    std::vector<std::string> decisions;              // kind|base|result|actor|rationale, storage order
    std::vector<std::string> branches;               // id|name|kind|head|fork|archived
    std::string mainToken;
    std::map<std::string, std::string> annotations;  // record hash -> every version (number, note, favourite, tags, time)
    std::vector<std::string> preferences;            // active choices: first|second|choice|reason|time
    std::size_t preferenceResets = 0;
    std::vector<std::string> revisions;              // request id|state|child|payload hash
    std::map<std::string, std::string> rejections;   // candidate version -> rejected|history length
    std::vector<std::string> origins;                // branch name|candidate|candidate hash|verified
    std::map<std::string, std::string> views;        // scope/key -> value ("<none>" when unset)
    std::size_t attempts = 0;                        // provider attempts of the session (expected 0)
    bool operator==(const JourneyFingerprint&) const = default;
};

// Reads only (works read-only). `session` (optional) is used for the attempt count; `viewKeys` are (scope, key) pairs.
// Errors: ws.store.*, ws.blob.*, cand.*.
Result<JourneyFingerprint> captureJourney(ws::WorkspaceService& service, const ws::TaskId& task, const std::optional<ws::SessionId>& session,
                                          const std::vector<std::pair<std::string, std::string>>& viewKeys);

// Names of the differing entries ("candidates[<hash>]", "decisions", ...); empty when equal.
std::vector<std::string> journeyDifferences(const JourneyFingerprint& a, const JourneyFingerprint& b);

}  // namespace mg::orch
