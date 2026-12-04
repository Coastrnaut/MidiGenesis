#pragma once
// Portable history (MG-390). Contract: specs/390-mg-390-portable-history/contracts/history-manifest.md.
// A deterministic description of a workspace's whole version history, carried in the snapshot summary of every MG-347
// backup manifest and therefore in every MG-353 archive: every branch (id, name, kind, head, fork point, archived), every
// version (id, sequence, branch, ordered parents, content identities of its parts, author label), the active version
// names, the sequences removed by recorded MG-389 cleanups, every referenced content object (version parts plus the
// MG-363 candidate records and patches named by candidate.stored events that are still stored) and a SHA-256 digest of
// the canonical JSON. Verification recomputes it from the copied database and checks every listed object. It holds ids,
// content hashes, names the person typed and author labels only: no credentials, keys, account e-mail, personal paths or
// transcript content. The database stays authoritative; the description is never used to rebuild anything. Part of
// mg_core: no Qt, no network.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

inline constexpr const char* kHistoryManifestSchema = "mg.history/1";

struct HistoryBranchEntry {
    std::string id, name, kind, head, forkedFrom;  // head/forkedFrom "" when absent
    bool archived = false;
    bool operator==(const HistoryBranchEntry&) const = default;
};

struct HistoryRevisionEntry {
    std::string id;
    std::uint64_t sequence = 0;
    std::string branch;
    std::vector<std::string> parents;  // ordinal order
    std::string envelope, score, plan, constraints, locks;  // plan "" when none
    std::string author;
    std::string engine;  // engine version the revision was produced with; "" = unknown (written before schema 9) and
                         // then left out of the JSON, so descriptions made before the field existed keep their digest
    // MG-645: build provenance (revision_provenance.h); "unknown" is left out of the JSON for the same reason.
    std::string compiler = "unknown", fpMode = "unknown", buildType = "unknown";
    bool operator==(const HistoryRevisionEntry&) const = default;
};

struct HistoryNameEntry {
    std::string name, revision;
    bool operator==(const HistoryNameEntry&) const = default;
};

struct HistoryManifest {
    std::vector<HistoryBranchEntry> branches;      // by id
    std::vector<HistoryRevisionEntry> revisions;   // by sequence
    std::vector<HistoryNameEntry> names;           // by name
    std::vector<std::uint64_t> removedSequences;   // ascending
    std::vector<std::string> objects;              // sorted unique content hashes
    std::string digest;                            // SHA-256 hex of the canonical JSON without the digest
    bool operator==(const HistoryManifest&) const = default;
};

// One snapshot; reads only. Errors: ws.store.*.
Result<HistoryManifest> buildHistoryManifest(StoreReader& reader);
// Canonical JSON (sorted keys), including the digest.
Json historyManifestToJson(const HistoryManifest& m);
// Errors: ws.backup.manifest (malformed, or the digest does not match the content).
Result<HistoryManifest> historyManifestFromJson(const Json& j);
// Every listed object is stored and verifies. Errors: ws.backup.mismatch.
Status verifyHistoryObjects(StoreReader& reader, const HistoryManifest& m);

}  // namespace mg::ws
