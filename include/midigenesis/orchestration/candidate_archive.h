// MG-2012 (CAP-0437 AC-1): a diverse archive of stored candidates. From a list of stored candidate records (usually one
// task's candidates in storage order) keep, in the given order, each candidate that opens as a draft with its record's
// content and whose note-line similarity (MG-687 fingerprints, Jaccard) to every kept member is below the threshold.
// Reads only; deterministic. Similarity is a measure of shared note lines, not a judgement of quality.
#pragma once

#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

struct DiverseArchiveOptions {
    double threshold = 0.8;  // 0..1; a pair at or above it is too alike
    int unitSteps = 4;       // fingerprint unit length (MG-687 default)
};

struct ArchiveMember {
    std::string recordHash;
    std::string branch;       // the candidate's own draft branch
    std::string revision;     // its head revision, equal to the record's candidate revision
    std::string contentHash;  // equal to the record's candidate hash
};

struct ArchiveLeftOut {
    std::string recordHash;
    std::string reason;      // "similar" | "not_draft" | "content"
    std::string like;        // similar: the kept member's record hash
    double similarity = 0.0; // similar: the similarity to that member
};

struct DiverseArchive {
    double threshold = 0.8;
    std::vector<ArchiveMember> members;
    std::vector<ArchiveLeftOut> leftOut;
    // similarity[i][j] between members i and j: Jaccard of the fingerprints; 1 when neither has a fingerprint, 0 when
    // only one has none.
    std::vector<std::vector<double>> similarity;
};

// Errors: archive.options (threshold outside 0..1 or not a number, unitSteps < 1), every loadCandidate error
// (cand.integrity, cand.record, ws.blob.*, ...), ws.service.* from opening a branch.
Result<DiverseArchive> chooseDiverseArchive(ws::WorkspaceService& service, const std::vector<std::string>& recordHashes,
                                            const DiverseArchiveOptions& options = {});

}  // namespace mg::orch
