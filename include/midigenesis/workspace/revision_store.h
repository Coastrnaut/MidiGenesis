#pragma once
// MG-3632 (F23): the immutable revision store, the private selection pointer and its recovery. Part of mg_core:
// Qt-free. The rebuildable SQLite index over these records is in mg_workspace_qt (revision_index.h).
// Spec: specs/3632-mg-3632-mgchart-revision-store-sqlite-index/spec.md (FR-1..FR-8, SC-1..SC-5).
//
// Layout under the store root (immutable JSON is the authority):
//   artifacts/<sha256>                content-addressed source and credited MIDI bytes
//   revisions/<id>.json               mg.revision/1, written once; id = SHA-256 of the record without its id
//   trusted/<title>.json              the trusted original O (set once, from an original revision); never moved here
//   pointers/<title>.json             the private selection pointer: revision, pair, generation, prior, txn, verified
//   journal/<title>.jsonl             append-only: prepared, switched, verified, aborted, rolled_back, unavailable
//   leases/<title>.json               the title lease shared with the experiment controller (one writer per title)
//   corrections/<title>.jsonl         append-only: a restored historical result (MG-3628 FR-4; amendment 001)
//
// A selection takes these durable steps, each a crash boundary: receipts re-verified, journal prepared, pointer
// swapped (atomic replace), pair read back, journal verified. Recovery restores the last verified pair or reports an
// explicit error with the pointer unavailable; it never picks a sibling by time.
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/experiment_controller.h"

namespace mg::rev {

struct Revision {
    std::string id;
    std::string title;
    std::string kind;     // original, step, final, sibling
    std::string parent;   // revision id; empty for an original
    exper::DigestPair pair;
    std::vector<std::string> receipts;  // receipt digests that justify the revision
    std::string alias;    // optional display alias (never identity)
    std::string status = "verified";    // verified, partial, quarantined, unverifiable
    std::string failure;  // reason for a non-verified status
};
Json revisionJson(const Revision& r);  // without the id
Revision revisionFrom(const Json& j);

struct Pointer {
    std::string title, revision, prior, txn;
    exper::DigestPair pair;
    std::int64_t generation = 0;
    bool verified = false;
    bool available = true;
    std::string error;
};

// One scanned record: a verified revision, or a failure (unreadable, digest mismatch, missing artifact, not verified).
struct Scanned {
    std::string file;
    bool verified = false;
    Revision revision;  // as read (id from the file name when unreadable)
    std::string reason;
};

struct StoreOptions {
    // Crash injection: called at each durable boundary ("receipts", "journal", "swap", "readback", "verified";
    // when going back: "rollback_swap"); true
    // stops the operation there as if the process died (revision.crash_injected), leaving the files as they are.
    std::function<bool(const std::string& boundary)> crashAt;
    double leaseTtlSeconds = 3600;
    // MG-4916: the last moment to wait for another program that holds the journal; none: each entry waits as long as the shared step does.
    std::optional<std::chrono::steady_clock::time_point> journalUntil;
};

class RevisionStore {
public:
    explicit RevisionStore(std::filesystem::path root, StoreOptions options = {});
    const std::filesystem::path& root() const { return root_; }

    Result<std::string> putArtifact(const std::string& bytes);  // returns the SHA-256
    // Writes the revision once and returns it with its id. A verified revision needs both artifacts present with the
    // named digests and, unless it is an original, an existing verified parent (revision.unverifiable otherwise).
    Result<Revision> addRevision(Revision r);
    Result<Revision> revision(const std::string& id) const;  // revision.missing, revision.digest
    std::vector<Scanned> scan() const;

    Status setTrusted(const std::string& title, const std::string& originalId);
    Result<std::optional<Pointer>> trusted(const std::string& title) const;
    Result<std::optional<Pointer>> pointer(const std::string& title) const;

    struct Promotion {
        std::string title, candidate, expectedParent, holder;
        std::int64_t expectedGeneration = 0;
    };
    // Changes the private pointer to `candidate`. Checks: the caller holds the live title lease
    // (revision.lease), the current generation (revision.stale_generation), the current base revision (pointer, or
    // the trusted original at the first selection) equals expectedParent (revision.stale_parent), the candidate is
    // verified and descends from the base (revision.lineage), both artifact files still hash to the candidate's pair
    // (revision.evidence_changed). A retry of an already verified transaction returns {"already": true}.
    Result<Json> promote(const Promotion& p);
    // Returns the pointer to its prior revision under the lease and generation check; the prior pair is read back.
    Result<Json> rollback(const std::string& title, std::int64_t expectedGeneration, const std::string& holder);
    // Replays the journal after a crash (see the file comment). Returns {"state": kept|aborted|rolled_back|
    // revalidated_restored|unavailable|none, ...}.
    Result<Json> recover(const std::string& title);

    Result<std::vector<Json>> journal(const std::string& title) const;

    // MG-3628 FR-4 (MG-3632 amendment 001): restoring a missed historical result is recorded as a correction, never
    // as a rewrite. One correction per title: the same title, revision and verdict again returns the existing line
    // with {"already": true} and appends nothing; another revision or verdict for that title is refused
    // (revision.correction_held, naming the held line). The revision must be a verified revision of the title with
    // its pair on disk (revision.correction_unverified); the verdict digest is 64 lowercase hex and the reason is
    // non-empty (revision.correction_invalid). The pointer, the trusted original and the journal are never touched.
    struct Correction {
        std::string title, revision, verdictSha256, reason;
    };
    Result<Json> recordCorrection(const Correction& c);
    Result<std::vector<Json>> corrections(const std::string& title) const;

private:
    std::filesystem::path root_;
    StoreOptions opt_;
    bool crash(const std::string& b) const { return opt_.crashAt && opt_.crashAt(b); }
    Status checkLease(const std::string& title, const std::string& holder) const;
    Status appendJournal(const std::string& title, const Json& entry);
    Status writePointer(const Pointer& p);
    bool pairOnDisk(const exper::DigestPair& pair) const;
};

}  // namespace mg::rev
