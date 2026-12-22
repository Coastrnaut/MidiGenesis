// MG-2012 (CAP-0437 AC-1): a diverse archive of stored candidates. From a list of stored candidate records (usually one
// task's candidates in storage order) keep, in the given order, each candidate that opens as a draft with its record's
// content and whose note-line similarity (MG-687 fingerprints, Jaccard) to every kept member is below the threshold.
// Reads only; deterministic. Similarity is a measure of shared note lines, not a judgement of quality.
#pragma once

#include <optional>
#include <string>
#include <string_view>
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

// MG-3853: the studio view's rows of a chosen archive, in words. One row per input record hash, in input order. A
// member's place counts members from 1 and its highest similarity is the largest similarity to another member (absent
// when it is the only member). A left-out row carries the library's reason; a similar one names the place of the kept
// member it is like. Reads nothing; deterministic.
struct ArchiveViewRow {
    std::string recordHash;
    bool kept = false;
    int place = 0;              // members: 1-based; left-out: 0
    std::string branch;         // members: the draft branch
    std::string revision;       // members: its head revision
    std::optional<double> highest;
    std::string reason;         // left-out: "similar" | "not_draft" | "content"
    int likePlace = 0;          // similar: the place of the kept member it is like
    double similarity = 0.0;    // similar: the similarity to that member
    std::string text;           // the whole row in words
};
std::vector<ArchiveViewRow> describeDiverseArchive(const DiverseArchive& archive, const std::vector<std::string>& recordHashes);

// MG-3853: re-reads a member's draft branch before it is opened. Errors: archive.member (not a member of the archive),
// archive.moved (the branch head is no longer the member's revision and content), ws.service.* from opening it. Reads
// only.
Result<ws::Snapshot> openArchiveMember(ws::WorkspaceService& service, const DiverseArchive& archive, std::string_view recordHash);

}  // namespace mg::orch
